# Builds bandoneon-studio.exe and puts the logo in it (Explorer, taskbar and shortcuts show it).
# Blood links no Windows resources, so tools\seticon.exe writes the icon after the build.
# Usage: powershell -ExecutionPolicy Bypass -File tools\build.ps1
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$tools = $PSScriptRoot
$ico = Join-Path $root 'assets\bandoneon-studio.ico'
if (-not (Test-Path $ico)) { & (Join-Path $tools 'logo.ps1') | Out-Null }
$seticon = Join-Path $tools 'seticon.exe'
if (-not (Test-Path $seticon)) {
    clang -O2 (Join-Path $tools 'seticon.c') -o $seticon
    if ($LASTEXITCODE -ne 0) { throw 'could not build seticon.exe (needs clang)' }
}
Push-Location $root
try {
    blood build bando.main -o bandoneon-studio.exe
    if ($LASTEXITCODE -ne 0) { throw 'blood build failed' }
    & $seticon (Join-Path $root 'bandoneon-studio.exe') $ico
    if ($LASTEXITCODE -ne 0) { throw 'could not set the icon' }
} finally { Pop-Location }
