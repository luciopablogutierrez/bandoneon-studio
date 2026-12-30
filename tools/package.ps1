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
# The C++ runtime of the score engraver (bandoscore.dll and verovio.dll).
if ($crt) { foreach ($dll in 'vcruntime140_1.dll', 'msvcp140.dll') { Copy-Item (Join-Path $crt.DirectoryName $dll) $app } }

# The recorded bandoneon (Jorg Bleymehl's SoundFont); without it the reed synth plays.
if (Test-Path (Join-Path $root 'sound')) { Copy-Item (Join-Path $root 'sound') $app -Recurse }

# The score engraver: Verovio (LGPL-3.0, a separate DLL) and lunasvg (MIT, inside bandoscore.dll).
# Build it once with tools\build_score_engine.ps1; without it the Score tab uses the simple staff.
if (Test-Path (Join-Path $root 'bandoscore.dll')) {
    foreach ($dll in 'bandoscore.dll', 'verovio.dll') { Copy-Item (Join-Path $root $dll) $app }
    Copy-Item (Join-Path $root 'score') $app -Recurse
} else { Write-Warning 'bandoscore.dll not found: run tools\build_score_engine.ps1 for the engraved score' }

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
# Scores open with a double click: .musicxml and .mxl get Bandoneon Studio in "Open with", and
# it becomes the default only for a type no other program has claimed (MuseScore keeps its own).
$exe = Join-Path $dest 'bandoneon-studio.exe'
$classes = 'HKCU:\Software\Classes'
$prog = "$classes\BandoneonStudio.Score"
New-Item -Force "$prog\shell\open\command" | Out-Null
Set-Item $prog 'MusicXML score (Bandoneon Studio)'
Set-Item "$prog\shell\open\command" ('"' + $exe + '" "%1"')
New-Item -Force "$prog\DefaultIcon" | Out-Null
Set-Item "$prog\DefaultIcon" ('"' + $exe + '",0')
foreach ($ext in '.musicxml', '.mxl') {
    $key = "$classes\$ext"
    if (-not (Test-Path $key)) { New-Item $key | Out-Null }
    if (-not (Test-Path "$key\OpenWithProgids")) { New-Item "$key\OpenWithProgids" | Out-Null }
    New-ItemProperty -Force -Path "$key\OpenWithProgids" -Name 'BandoneonStudio.Score' -Value '' -PropertyType String | Out-Null
    $current = (Get-Item $key).GetValue('')
    $chosen = Test-Path "HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\$ext\UserChoice"
    $system = Test-Path "Registry::HKEY_LOCAL_MACHINE\Software\Classes\$ext"
    if (-not $current -and -not $chosen -and -not $system) { Set-Item $key 'BandoneonStudio.Score' }
}
Write-Host "Bandoneon Studio is installed in $dest. You will find it in the Start menu."
Write-Host "To uninstall it, run $dest\uninstall.ps1"
'@ | Set-Content -Encoding utf8 (Join-Path $app 'install.ps1')

@'
# Uninstalls Bandoneon Studio for this user. Preferences (%APPDATA%\BandoneonStudio) are kept.
$dest = Join-Path $env:LOCALAPPDATA 'Programs\BandoneonStudio'
Remove-Item (Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Bandoneon Studio.lnk') -ErrorAction SilentlyContinue
# Forget the score file types it registered.
Remove-Item -Recurse 'HKCU:\Software\Classes\BandoneonStudio.Score' -ErrorAction SilentlyContinue
foreach ($ext in '.musicxml', '.mxl') {
    $key = "HKCU:\Software\Classes\$ext"
    Remove-ItemProperty -Path "$key\OpenWithProgids" -Name 'BandoneonStudio.Score' -ErrorAction SilentlyContinue
    if ((Test-Path $key) -and (Get-Item $key).GetValue('') -eq 'BandoneonStudio.Score') { Set-Item $key '' }
}
Set-Location $env:TEMP
Remove-Item -Recurse -Force $dest
Write-Host 'Bandoneon Studio was uninstalled.'
'@ | Set-Content -Encoding utf8 (Join-Path $app 'uninstall.ps1')

@'
Bandoneon Studio
===========
Portable: run bandoneon-studio.exe from this folder.
Install: right-click install.ps1 > "Run with PowerShell".
Open a score: bandoneon-studio.exe path\to\song.musicxml, drag the file onto the window, or,
once installed, double-click a .musicxml or .mxl file (or right-click > Open with).
Preferences are saved in %APPDATA%\BandoneonStudio\prefs.json.
'@ | Set-Content -Encoding utf8 (Join-Path $app 'README.txt')

Compress-Archive -Path $app -DestinationPath (Join-Path $dist 'BandoneonStudio-portable.zip')
Get-ChildItem $dist -Recurse | Select-Object FullName, Length
