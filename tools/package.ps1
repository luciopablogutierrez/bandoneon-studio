# Builds Bandoneon Studio and packs it for other Windows PCs:
#   dist\BandoneonStudio-portable.zip  - unzip anywhere and run bandoneon-studio.exe
#   dist\BandoneonStudio\install.ps1   - inside the zip: installs for the current user (no admin)
# Usage: powershell -ExecutionPolicy Bypass -File tools\package.ps1
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dist = Join-Path $root 'dist'
$app = Join-Path $dist 'BandoneonStudio'

& (Join-Path $PSScriptRoot 'build.ps1')

if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }
New-Item -ItemType Directory -Force $app | Out-Null
Copy-Item (Join-Path $root 'bandoneon-studio.exe') $app
# The licenses and notices travel with the program.
foreach ($f in 'LICENSE', 'LEGAL.md', 'PRIVACY.md', 'THIRD-PARTY-NOTICES.md') { Copy-Item (Join-Path $root $f) $app }
Copy-Item (Join-Path $root 'licenses') $app -Recurse
New-Item -ItemType Directory -Force (Join-Path $app 'ejemplos') | Out-Null
Copy-Item (Join-Path $root 'ejemplos\*.musicxml') (Join-Path $app 'ejemplos')

# The exe links the Visual C++ runtime; ship it app-local so PCs without the
# VC++ redistributable can run it (the file comes from Visual Studio's Redist folder).
$crt = Get-ChildItem 'C:\Program Files (x86)\Microsoft Visual Studio\*\*\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT\vcruntime140.dll' -ErrorAction SilentlyContinue |
    Sort-Object FullName -Descending | Select-Object -First 1
if ($crt) { Copy-Item $crt.FullName $app } else { Write-Warning 'vcruntime140.dll not found: the zip will need the VC++ redistributable' }

@'
# Installs Bandoneon Studio for this user (no administrator rights needed).
$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot
$dest = Join-Path $env:LOCALAPPDATA 'Programs\BandoneonStudio'
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item (Join-Path $src '*') $dest -Recurse -Force -Exclude 'install.ps1'
$menu = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs'
$shell = New-Object -ComObject WScript.Shell
$lnk = $shell.CreateShortcut((Join-Path $menu 'Bandoneon Studio.lnk'))
$lnk.TargetPath = Join-Path $dest 'bandoneon-studio.exe'
$lnk.WorkingDirectory = $dest
$lnk.Save()
Write-Host "Bandoneon Studio is installed in $dest. You will find it in the Start menu."
Write-Host "To uninstall it, run $dest\uninstall.ps1"
'@ | Set-Content -Encoding utf8 (Join-Path $app 'install.ps1')

@'
# Uninstalls Bandoneon Studio for this user. Preferences (%APPDATA%\BandoneonStudio) are kept.
$dest = Join-Path $env:LOCALAPPDATA 'Programs\BandoneonStudio'
Remove-Item (Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Bandoneon Studio.lnk') -ErrorAction SilentlyContinue
Set-Location $env:TEMP
Remove-Item -Recurse -Force $dest
Write-Host 'Bandoneon Studio was uninstalled.'
'@ | Set-Content -Encoding utf8 (Join-Path $app 'uninstall.ps1')

@'
Bandoneon Studio
===========
Portable: run bandoneon-studio.exe from this folder.
Install: right-click install.ps1 > "Run with PowerShell".
Open a score: bandoneon-studio.exe path\to\song.musicxml (or drag the file onto the exe).
Preferences are saved in %APPDATA%\BandoneonStudio\prefs.json.
'@ | Set-Content -Encoding utf8 (Join-Path $app 'README.txt')

Compress-Archive -Path $app -DestinationPath (Join-Path $dist 'BandoneonStudio-portable.zip')
Get-ChildItem $dist -Recurse | Select-Object FullName, Length
