param(
    [switch]$SkipTests
)

# Incremental build for LightSuite (invoked by scripts\build.bat / build.ps1).
# Compiles each TU once into build\obj\ (.d dependency files from -MMD),
# recompiles only changed sources/tracked headers, and relinks only when an
# object, resource or library input is newer than its exe. Missing objects
# compile in parallel. Delete build\obj to force a cold compile.
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root
$Build = Join-Path $Root 'build'
if (-not (Test-Path $Build)) { New-Item -ItemType Directory -Force -Path $Build | Out-Null }
$objDir = Join-Path $Build 'obj'
New-Item -ItemType Directory -Force -Path $objDir | Out-Null

$cxxflags = @('-std=c++17','-O2','-Wall','-Wextra','-DUNICODE','-D_UNICODE',
    '-D_WIN32_WINNT=0x0A00','-DWINVER=0x0A00','-Isrc')
$libs = @('-lgdiplus','-ldwrite','-lgdi32','-luser32','-lshell32','-lshlwapi',
    '-lole32','-loleaut32','-luuid','-ladvapi32','-ldwmapi','-lcomctl32',
    '-lwinhttp','-lbcrypt','-lversion')
$linkCommon = @('-std=c++17','-O2','-municode','-mwindows',
    '-specs=scripts\no-default-manifest.specs','-static')

function Assert-StaticRuntime([string]$exe) {
    $imports = & objdump -p $exe | Select-String -Pattern 'DLL Name:'
    if ($LASTEXITCODE -ne 0) { throw "objdump failed for $exe" }
    $bad = @($imports | Where-Object { $_.Line -match '(libwinpthread|libgcc|libstdc\+\+)' })
    if ($bad.Count -gt 0) {
        throw "non-static runtime import in $exe`: $($bad[0].Line.Trim())"
    }
}

function Assert-ManifestVersion([string]$root) {
    $header = Get-Content (Join-Path $root 'src\app_version.h') -Raw
    if ($header -notmatch 'LIGHTSUITE_VERSION_MAJOR\s+(\d+)\s+#define\s+LIGHTSUITE_VERSION_MINOR\s+(\d+)\s+#define\s+LIGHTSUITE_VERSION_PATCH\s+(\d+)') {
        throw 'Could not parse version macros from src\app_version.h'
    }
    $want = "$($Matches[1]).$($Matches[2]).$($Matches[3]).0"
    foreach ($manifest in @('resources\app.manifest', 'src\setup\setup.manifest')) {
        $text = Get-Content (Join-Path $root $manifest) -Raw
        if ($text -notmatch 'assemblyIdentity[^>]*\bversion="([^"]+)"' -or $Matches[1] -ne $want) {
            throw "$manifest version does not match app_version.h ($want)"
        }
    }
}

Assert-ManifestVersion $Root

function Get-ObjPath([string]$src) {
    $rel = $src.Replace($Root + '\', '')
    $name = ($rel -replace '[\\/:\.]', '_')
    return Join-Path $objDir ($name + '.o')
}

function Test-NeedsRebuild([string]$src, [string]$obj) {
    if (-not (Test-Path $obj)) { return $true }
    $objTime = (Get-Item $obj).LastWriteTime
    if ((Get-Item $src).LastWriteTime -gt $objTime) { return $true }
    $dep = $obj -replace '\.o$', '.d'
    if (-not (Test-Path $dep)) { return $true }
    $text = (Get-Content $dep -Raw) -replace '\\\r?\n', ' '
    $colon = $text.IndexOf(':')
    if ($colon -lt 0) { return $true }
    foreach ($token in ($text.Substring($colon + 1) -split '\s+' | Where-Object { $_ })) {
        $depPath = $token.Trim('"')
        if ((Test-Path $depPath) -and ((Get-Item $depPath).LastWriteTime -gt $objTime)) {
            return $true
        }
    }
    return $false
}

function Build-Objects([string[]]$sources, [string]$label, [string[]]$extraFlags = @()) {
    $objects = @()
    $cores = [Environment]::ProcessorCount
    $jobCount = [Math]::Min(8, [Math]::Max(1, $cores))
    $running = @()
    $failed = $null
    $rebuilt = 0
    foreach ($src in $sources) {
        $full = Join-Path $Root $src
        $obj = Get-ObjPath $full
        $objects += $obj
        if (-not (Test-NeedsRebuild $full $obj)) { continue }
        while ($running.Count -ge $jobCount) {
            $running = @($running | Where-Object { -not $_.Process.HasExited })
            if ($running.Count -ge $jobCount) { Start-Sleep -Milliseconds 20 }
        }
        Write-Host "  CXX $src"
        $dep = $obj -replace '\.o$', '.d'
        $argsList = @($cxxflags) + $extraFlags + @('-MMD','-MP','-MF',$dep,'-c',$full,'-o',$obj)
        $psi = New-Object System.Diagnostics.ProcessStartInfo
        $psi.FileName = 'g++'
        $psi.Arguments = (($argsList | ForEach-Object { if ($_ -match '[\s"]') { '"' + ($_ -replace '"','\"') + '"' } else { $_ } }) -join ' ')
        $psi.UseShellExecute = $false
        $psi.CreateNoWindow = $false
        $proc = [System.Diagnostics.Process]::Start($psi)
        $running += [PSCustomObject]@{ Process = $proc; Source = $src }
        $rebuilt++
    }
    foreach ($job in $running) {
        $job.Process.WaitForExit()
        if ($job.Process.ExitCode -ne 0 -and -not $failed) { $failed = $job.Source }
    }
    if ($failed) { throw "compile failed: $failed" }
    Write-Host "$label`: $rebuilt recompiled, $($sources.Count) total"
    return ,$objects
}

function Test-NeedsLink([string]$exe, [string[]]$inputs) {
    if (-not (Test-Path $exe)) { return $true }
    $exeTime = (Get-Item $exe).LastWriteTime
    foreach ($i in $inputs) {
        if ((Test-Path $i) -and ((Get-Item $i).LastWriteTime -gt $exeTime)) { return $true }
    }
    return $false
}

function Needs-Resource([string]$out, [string[]]$inputs) {
    if (-not (Test-Path $out)) { return $true }
    $t = (Get-Item $out).LastWriteTime
    foreach ($i in $inputs) {
        if ((Test-Path $i) -and ((Get-Item $i).LastWriteTime -ge $t)) { return $true }
    }
    return $false
}

# ---- 1. Resources ----
$res = Join-Path $Build 'lightsuite.res'
$resInputs = @('resources\LightSuite.rc', 'resources\lightsuite.ico', 'src\app_version.h', 'resources\app.manifest')
if (Needs-Resource $res $resInputs) {
    Write-Host '  RC resources\LightSuite.rc'
    & windres -I src -I resources resources\LightSuite.rc -O coff -o $res
    if ($LASTEXITCODE -ne 0) { throw 'resource compile failed' }
}

# ---- 2. LightLink transport object (pure C) ----
$linkObj = Join-Path $Build 'lightlink.o'
if (Needs-Resource $linkObj @('src\core\lightlink.c', 'src\core\lightlink.h')) {
    Write-Host '  CC src\core\lightlink.c'
    & gcc -std=c11 -O2 -Wall -Wextra -Isrc -c src\core\lightlink.c -o $linkObj
    if ($LASTEXITCODE -ne 0) { throw 'lightlink compile failed' }
}

# ---- 3. Pure core + LightLink tests ----
$coreSources = @(Get-ChildItem 'src\core' -Filter '*.cpp' | ForEach-Object { 'src\core\' + $_.Name })
$coreObjs = Build-Objects $coreSources 'core'
if (-not $SkipTests) {
    $testObjs = Build-Objects @('src\tests\test_main.cpp') 'test_main'
    $testExe = Join-Path $Build 'LightSuite-tests.exe'
    if (Test-NeedsLink $testExe ($coreObjs + $testObjs)) {
        Write-Host '  LINK build\LightSuite-tests.exe'
        $linkArgs = @($coreObjs) + @($testObjs) + @('-o', $testExe)
        & g++ @cxxflags -static @linkArgs
        if ($LASTEXITCODE -ne 0) { throw 'tests link failed' }
        Assert-StaticRuntime $testExe
    }
    & $testExe
    if ($LASTEXITCODE -ne 0) { throw 'tests failed' }

    $linkTestObjs = Build-Objects @('src\tests\test_lightlink.cpp') 'test_lightlink'
    $linkTestExe = Join-Path $Build 'LightLink-tests.exe'
    if (Test-NeedsLink $linkTestExe ($linkTestObjs + @($linkObj))) {
        Write-Host '  LINK build\LightLink-tests.exe'
        $linkArgs = @($linkTestObjs) + @($linkObj) + @('-o', $linkTestExe)
        & g++ @cxxflags -static @linkArgs
        if ($LASTEXITCODE -ne 0) { throw 'lightlink tests link failed' }
        Assert-StaticRuntime $linkTestExe
    }
    & $linkTestExe
    if ($LASTEXITCODE -ne 0) { throw 'lightlink tests failed' }
}

# ---- 4. Application + render + setup objects ----
$platformSources = @(Get-ChildItem 'src\platform' -Filter '*.cpp' | ForEach-Object { 'src\platform\' + $_.Name })
$uiSources = @(Get-ChildItem 'src\ui' -Filter '*.cpp' | ForEach-Object { 'src\ui\' + $_.Name })
$platformObjs = Build-Objects $platformSources 'platform'
$uiObjs = Build-Objects $uiSources 'ui'
$uiWithoutMainWindow = @()
for ($i = 0; $i -lt $uiSources.Count; $i++) {
    if ($uiSources[$i] -ne 'src\ui\main_window.cpp') { $uiWithoutMainWindow += $uiObjs[$i] }
}
$mainObjs = Build-Objects @('src\main.cpp') 'main'

$appExe = Join-Path $Build 'LightSuite.exe'
$appInputs = @($mainObjs) + @($coreObjs) + @($platformObjs) + @($uiObjs) + @($linkObj, $res)
if (Test-NeedsLink $appExe $appInputs) {
    Write-Host '  LINK build\LightSuite.exe'
    $linkArgs = $appInputs + @('-o', $appExe)
    & g++ @linkCommon @linkArgs @libs
    if ($LASTEXITCODE -ne 0) { throw 'app link failed' }
    Assert-StaticRuntime $appExe
} else {
    Write-Host 'app up to date'
}

# 4b. DEV sandbox copy (warn-not-fail when a running DEV instance holds it).
$devExe = Join-Path $Build 'LightSuite-DEV.exe'
try {
    Copy-Item -LiteralPath $appExe -Destination $devExe -Force -ErrorAction Stop
} catch {
    Write-Warning "Could not update $devExe (locked by a running DEV instance?): $($_.Exception.Message)"
}

# 5. Setup / uninstaller (embeds build\LightSuite.exe as RCDATA 501).
$setupRes = Join-Path $Build 'lightsuite_setup.res'
$setupResInputs = @('resources\LightSuiteSetup.rc', 'resources\lightsuite.ico', 'src\setup\setup.manifest',
    'src\app_version.h', $appExe)
if (Needs-Resource $setupRes $setupResInputs) {
    Write-Host '  RC resources\LightSuiteSetup.rc'
    & windres -I src -I resources resources\LightSuiteSetup.rc -O coff -o $setupRes
    if ($LASTEXITCODE -ne 0) { throw 'setup resource compile failed' }
}
$setupObjs = Build-Objects @('src\setup\setup.cpp') 'setup' @('-Isrc\ui')
$setupUiObjs = @()
for ($i = 0; $i -lt $uiSources.Count; $i++) {
    $n = Split-Path $uiSources[$i] -Leaf
    if ($n -in @('theme.cpp', 'text.cpp', 'gfx.cpp', 'widgets.cpp')) { $setupUiObjs += $uiObjs[$i] }
}
$setupExe = Join-Path $Build 'LightSuiteSetup.exe'
if (Test-NeedsLink $setupExe ($setupObjs + $setupUiObjs + @($setupRes))) {
    Write-Host '  LINK build\LightSuiteSetup.exe'
    $linkArgs = @($setupObjs) + @($setupUiObjs) + @($setupRes, '-o', $setupExe)
    & g++ @linkCommon @linkArgs @libs
    if ($LASTEXITCODE -ne 0) { throw 'setup link failed' }
    Assert-StaticRuntime $setupExe
}

# 6. Windowless render harness (tests only; unity-includes main_window.cpp).
$renderObjs = Build-Objects @('src\tests\render_main.cpp') 'render_main'
$renderExe = Join-Path $Build 'LightSuiteRender.exe'
$renderInputs = @($renderObjs) + @($coreObjs) + @($platformObjs) + @($uiWithoutMainWindow) + @($linkObj, $res)
if (Test-NeedsLink $renderExe $renderInputs) {
    Write-Host '  LINK build\LightSuiteRender.exe'
    $linkArgs = @('-std=c++17','-O2','-specs=scripts\no-default-manifest.specs','-static') + $renderInputs + @('-o', $renderExe)
    & g++ @linkArgs @libs
    if ($LASTEXITCODE -ne 0) { throw 'render link failed' }
    Assert-StaticRuntime $renderExe
}

Write-Host 'BUILD_OK'
