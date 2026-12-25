param(
    [switch]$SkipTests
)

$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Build = Join-Path $Root 'build'
if (-not (Test-Path $Build)) { New-Item -ItemType Directory -Force -Path $Build | Out-Null }

function Invoke-Step {
    param([string]$Exe, [string[]]$Arguments, [string]$WorkDir)
    Push-Location $WorkDir
    try {
        & $Exe @Arguments
        if ($LASTEXITCODE -ne 0) {
            throw "$Exe failed with exit code $LASTEXITCODE"
        }
    } finally {
        Pop-Location
    }
}

# 1. Resources (icons, manifest, version info)
$res = Join-Path $Build 'lightsuite.res'
Invoke-Step -Exe 'windres' -Arguments @('-I', (Join-Path $Root 'src'), '-I', '.', 'LightSuite.rc', '-O', 'coff', '-o', $res) -WorkDir (Join-Path $Root 'resources')

# 2. LightLink transport object (pure C, shared verbatim with the apps)
$linkObj = Join-Path $Build 'lightlink.o'
Invoke-Step -Exe 'gcc' -Arguments @('-std=c11', '-O2', '-Wall', '-Wextra', '-Isrc', '-c', 'src\core\lightlink.c', '-o', $linkObj) -WorkDir $Root

# 3. Pure core + LightLink tests
if (-not $SkipTests) {
    $coreSrc = @(Get-ChildItem (Join-Path $Root 'src\core') -Filter '*.cpp' | ForEach-Object { $_.FullName })
    $testExe = Join-Path $Build 'LightSuite-tests.exe'
    $testArgs = @('-std=c++17', '-O2', '-Wall', '-Wextra', '-Isrc') + $coreSrc + @(
        (Join-Path $Root 'src\tests\test_main.cpp'),
        '-o', $testExe
    )
    Invoke-Step -Exe 'g++' -Arguments $testArgs -WorkDir $Root
    Invoke-Step -Exe $testExe -Arguments @() -WorkDir $Root

    $linkTestExe = Join-Path $Build 'LightLink-tests.exe'
    Invoke-Step -Exe 'g++' -Arguments @('-std=c++17', '-O2', '-Wall', '-Wextra', '-Isrc', (Join-Path $Root 'src\tests\test_lightlink.cpp'), $linkObj, '-o', $linkTestExe) -WorkDir $Root
    Invoke-Step -Exe $linkTestExe -Arguments @() -WorkDir $Root
}

# 4. Application
$appSrc = @()
foreach ($dir in 'src\core', 'src\platform', 'src\ui') {
    $appSrc += @(Get-ChildItem (Join-Path $Root $dir) -Filter '*.cpp' | ForEach-Object { $_.FullName })
}
$libs = @(
    '-lgdiplus', '-ldwrite', '-lgdi32', '-luser32', '-lshell32', '-lshlwapi',
    '-lole32', '-loleaut32', '-luuid', '-ladvapi32', '-ldwmapi', '-lcomctl32',
    '-lwinhttp', '-lbcrypt', '-lversion'
)
$appArgs = @(
    '-std=c++17', '-O2', '-Wall', '-Wextra', '-DUNICODE', '-D_UNICODE',
    '-D_WIN32_WINNT=0x0A00', '-DWINVER=0x0A00', '-Isrc', '-municode', '-mwindows',
    '-specs=scripts\no-default-manifest.specs', '-static-libgcc', '-static-libstdc++'
) + $appSrc + @((Join-Path $Root 'src\main.cpp'), $linkObj, $res, '-o', (Join-Path $Build 'LightSuite.exe')) + $libs
Invoke-Step -Exe 'g++' -Arguments $appArgs -WorkDir $Root

# 5. Setup / uninstaller (embeds build\LightSuite.exe as RCDATA 501)
$setupRes = Join-Path $Build 'lightsuite_setup.res'
Invoke-Step -Exe 'windres' -Arguments @('-I', (Join-Path $Root 'src'), '-I', (Join-Path $Root 'resources'), 'resources\LightSuiteSetup.rc', '-O', 'coff', '-o', $setupRes) -WorkDir $Root
$setupUiSrc = @('src\ui\theme.cpp', 'src\ui\text.cpp', 'src\ui\gfx.cpp', 'src\ui\widgets.cpp' | ForEach-Object { Join-Path $Root $_ })
$setupArgs = @(
    '-std=c++17', '-O2', '-Wall', '-Wextra', '-DUNICODE', '-D_UNICODE',
    '-D_WIN32_WINNT=0x0A00', '-DWINVER=0x0A00', '-Isrc', '-Isrc\ui', '-municode', '-mwindows',
    '-specs=scripts\no-default-manifest.specs', '-static-libgcc', '-static-libstdc++'
) + @((Join-Path $Root 'src\setup\setup.cpp')) + $setupUiSrc + @($setupRes, '-o', (Join-Path $Build 'LightSuiteSetup.exe')) + $libs
Invoke-Step -Exe 'g++' -Arguments $setupArgs -WorkDir $Root

Write-Host 'BUILD_OK'
