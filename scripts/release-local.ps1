param(
    [string]$BackupDir = ""
)

$ErrorActionPreference = "Stop"

$Root = Split-Path $PSScriptRoot -Parent
$VersionHeader = Get-Content (Join-Path $Root "src\app_version.h") -Raw
if ($VersionHeader -notmatch 'LIGHTSUITE_VERSION_ANSI\s+"([^"]+)"') {
    throw "Could not read LIGHTSUITE_VERSION_ANSI from src\app_version.h"
}
$Version = $Matches[1]
Write-Output "LightSuite ${Version}: build + test + package"

function Log-Step([string]$Message) {
    Write-Host "[release $(Get-Date -Format HH:mm:ss)] $Message"
}

$BuildLog = Join-Path $env:TEMP "LightSuite-release-$Version-build.log"
Log-Step "Building and testing (full log: $BuildLog)"
& (Join-Path $Root 'scripts\build.bat') 2>&1 | Tee-Object -FilePath $BuildLog
$BuildExit = $LASTEXITCODE
if ($BuildExit -ne 0) { throw "Build failed with exit code $BuildExit (see $BuildLog)" }
Log-Step "Build OK"

Log-Step "Staging portable package"
$Stage = Join-Path $env:TEMP "LightSuite-release-$Version"
if (Test-Path $Stage) { Remove-Item $Stage -Recurse -Force }
foreach ($Dir in @("scripts", "resources", "docs\screenshots", "src")) {
    New-Item -ItemType Directory -Force -Path (Join-Path $Stage $Dir) | Out-Null
}
Copy-Item (Join-Path $Root "build\LightSuite.exe") $Stage
Copy-Item (Join-Path $Root "scripts\*") (Join-Path $Stage "scripts")
Copy-Item (Join-Path $Root "resources\*") (Join-Path $Stage "resources") -Recurse
if (Test-Path (Join-Path $Root "docs\screenshots")) {
    Copy-Item (Join-Path $Root "docs\screenshots\*") (Join-Path $Stage "docs\screenshots")
}
if (Test-Path (Join-Path $Root "docs\plan.md")) {
    Copy-Item (Join-Path $Root "docs\plan.md") (Join-Path $Stage "docs")
}
Copy-Item (Join-Path $Root "src\*") (Join-Path $Stage "src") -Recurse
Copy-Item (Join-Path $Root "README.md"), (Join-Path $Root "LICENSE"), (Join-Path $Root "SECURITY.md") $Stage

$OutDir = if ($BackupDir) { $BackupDir } else { Join-Path $Root "dist" }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$Zip = Join-Path $OutDir "LightSuite-v$Version-win64.zip"
if (Test-Path $Zip) { Remove-Item $Zip -Force }
Log-Step "Creating zip"
Compress-Archive -Path (Join-Path $Stage "*") -DestinationPath $Zip -CompressionLevel Optimal
$Hash = (Get-FileHash $Zip -Algorithm SHA256).Hash.ToLowerInvariant()
$Sha = Join-Path $OutDir "LightSuite-v$Version-win64.zip.sha256"
Set-Content -Path $Sha -Value "$Hash  LightSuite-v$Version-win64.zip" -Encoding ascii
Remove-Item $Stage -Recurse -Force

# Installer (self-contained setup + uninstaller).
Log-Step "Packaging setup.exe"
$SetupExe = Join-Path $OutDir "LightSuite-v$Version-win64-setup.exe"
Copy-Item (Join-Path $Root "build\LightSuiteSetup.exe") $SetupExe -Force
$SetupHash = (Get-FileHash $SetupExe -Algorithm SHA256).Hash.ToLowerInvariant()
$SetupSha = Join-Path $OutDir "LightSuite-v$Version-win64-setup.exe.sha256"
Set-Content -Path $SetupSha -Value "$SetupHash  LightSuite-v$Version-win64-setup.exe" -Encoding ascii

Write-Output "packaged $Zip ($([math]::Round((Get-Item $Zip).Length / 1MB, 2)) MB)"
Write-Output "sha256 $Hash"
Write-Output "packaged $SetupExe ($([math]::Round((Get-Item $SetupExe).Length / 1MB, 2)) MB)"
Write-Output "setup sha256 $SetupHash"
