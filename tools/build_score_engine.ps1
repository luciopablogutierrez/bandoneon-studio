# Builds the score engraver that the Score tab uses: Verovio 6.5.0 (LGPL-3.0) as verovio.dll,
# lunasvg 3.5.0 (MIT) linked into bandoscore.dll (score_engine\bandoscore.cpp), plus Verovio's
# resource folder and the Leipzig font (SIL OFL 1.1). Everything lands next to the exe:
#   bandoscore.dll, verovio.dll, score\data\..., score\Leipzig.ttf
# Needs git, Visual Studio 2022 Build Tools (C++), and Python (pip installs cmake and ninja).
# Usage: powershell -ExecutionPolicy Bypass -File tools\build_score_engine.ps1 [-Src <folder>]
param([string]$Src = (Join-Path $env:LOCALAPPDATA 'BandoneonStudio-build'))
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
New-Item -ItemType Directory -Force $Src | Out-Null
Set-Location $Src
if (-not (Test-Path 'verovio')) { git clone -q --depth 1 --branch version-6.5.0 https://github.com/rism-digital/verovio.git }
if (-not (Test-Path 'lunasvg')) { git clone -q --depth 1 --recurse-submodules --branch v3.5.0 https://github.com/sammycage/lunasvg.git }
python -m pip install --user -q cmake ninja
$py = python -c "import cmake, ninja; print(cmake.CMAKE_BIN_DIR + ';' + ninja.BIN_DIR)"
$vcvars = Get-ChildItem 'C:\Program Files*\Microsoft Visual Studio\2022\*\VC\Auxiliary\Build\vcvars64.bat' | Select-Object -First 1
$bs = Join-Path $root 'score_engine\bandoscore.cpp'
$bat = @"
@echo off
call "$($vcvars.FullName)" >nul 2>nul
set PATH=$py;%PATH%
cd /d "$Src"
cmake -S verovio\cmake -B build-vrv -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_AS_LIBRARY=ON -DCMAKE_WINDOWS_EXPORT_ALL_SYMBOLS=ON -DNO_HUMDRUM_SUPPORT=ON -DNO_PAE_SUPPORT=ON -DNO_ABC_SUPPORT=ON -DNO_GABC_SUPPORT=ON -DNO_EDIT_SUPPORT=ON || exit /b 1
cmake --build build-vrv || exit /b 1
cmake -S lunasvg -B build-luna -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF -DLUNASVG_BUILD_EXAMPLES=OFF || exit /b 1
cmake --build build-luna || exit /b 1
if not exist build-bs mkdir build-bs
cl /nologo /O2 /EHsc /std:c++17 /MD /utf-8 /DLUNASVG_BUILD_STATIC /DPLUTOVG_BUILD_STATIC /Ilunasvg\include /LD "$bs" /Fe:build-bs\bandoscore.dll /Fo:build-bs\ /link build-luna\lunasvg.lib build-luna\plutovg\plutovg.lib build-vrv\verovio.lib || exit /b 1
"@
$batFile = Join-Path $Src 'build.bat'
Set-Content -Encoding ascii $batFile $bat
cmd /c $batFile
if ($LASTEXITCODE -ne 0) { throw 'score engine build failed' }
Copy-Item (Join-Path $Src 'build-bs\bandoscore.dll') $root -Force
Copy-Item (Join-Path $Src 'build-vrv\verovio.dll') $root -Force
$score = Join-Path $root 'score'
if (Test-Path $score) { Remove-Item -Recurse -Force $score }
New-Item -ItemType Directory -Force $score | Out-Null
Copy-Item (Join-Path $Src 'verovio\data') $score -Recurse
Copy-Item (Join-Path $Src 'verovio\fonts\Leipzig\Leipzig.ttf') $score
Write-Host 'score engine ready: bandoscore.dll, verovio.dll, score\'
