#!/bin/sh
# Builds Bandoneón Studio for macOS (Apple Silicon) and packs it as a disk image:
#   dist/BandoneonStudio-macOS-arm64.dmg  - open it and drag the app to Applications
# Inside the app: the program, the score engraver (libbandoscore.dylib with lunasvg, and
# libverovio.dylib, LGPL-3.0, kept as its own library), the recorded bandoneon, the examples,
# and the licenses and notices.
# Needs macOS 15+ on arm64, Xcode's command line tools, git, cmake and Blood 0.0.26 on PATH.
# Usage: sh tools/package_mac.sh [build-folder]
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
src=${1:-"$HOME/.cache/bandoneon-studio-build"}
mkdir -p "$src"

# ---- the score engraver: Verovio 6.5.0 and lunasvg 3.5.0, same versions as on Windows ----
cd "$src"
[ -d verovio ] || git clone -q --depth 1 --branch version-6.5.0 https://github.com/rism-digital/verovio.git
[ -d lunasvg ] || git clone -q --depth 1 --recurse-submodules --branch v3.5.0 https://github.com/sammycage/lunasvg.git
if [ ! -f build-vrv/libverovio.dylib ]; then
  cmake -S verovio/cmake -B build-vrv -DCMAKE_BUILD_TYPE=Release -DBUILD_AS_LIBRARY=ON \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 -DCMAKE_INSTALL_NAME_DIR=@rpath \
    -DNO_HUMDRUM_SUPPORT=ON -DNO_PAE_SUPPORT=ON -DNO_ABC_SUPPORT=ON -DNO_GABC_SUPPORT=ON -DNO_EDIT_SUPPORT=ON
  cmake --build build-vrv -j "$(sysctl -n hw.ncpu)"
fi
if [ ! -f build-luna/liblunasvg.a ]; then
  cmake -S lunasvg -B build-luna -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 -DLUNASVG_BUILD_EXAMPLES=OFF
  cmake --build build-luna -j "$(sysctl -n hw.ncpu)"
fi
install_name_tool -id @rpath/libverovio.dylib build-vrv/libverovio.dylib
mkdir -p build-bs
clang++ -O2 -std=c++17 -shared -fvisibility=hidden -mmacosx-version-min=15.0 \
  -DLUNASVG_BUILD_STATIC -DPLUTOVG_BUILD_STATIC -Ilunasvg/include \
  "$root/score_engine/bandoscore.cpp" \
  build-luna/liblunasvg.a "$(find build-luna -name libplutovg.a | head -n 1)" \
  -Lbuild-vrv -lverovio -Wl,-rpath,@loader_path -install_name @rpath/libbandoscore.dylib \
  -o build-bs/libbandoscore.dylib

# ---- the program ----
cd "$root"
blood test
blood build bando.main -o bandoneon-studio

# ---- the app bundle ----
dist="$root/dist"
app="$dist/Bandoneon Studio.app"
rm -rf "$dist"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Frameworks" "$app/Contents/Resources"
cp bandoneon-studio "$app/Contents/MacOS/"
cp "$src/build-bs/libbandoscore.dylib" "$src/build-vrv/libverovio.dylib" "$app/Contents/Frameworks/"
res="$app/Contents/Resources"
cp -R sound "$res/"
mkdir -p "$res/score" "$res/ejemplos"
cp -R "$src/verovio/data" "$res/score/"
cp "$src/verovio/fonts/Leipzig/Leipzig.ttf" "$res/score/"
cp ejemplos/*.musicxml "$res/ejemplos/"
cp LICENSE LEGAL.md PRIVACY.md THIRD-PARTY-NOTICES.md "$res/"
cp -R licenses "$res/"

# The icon, from the same logo as on Windows.
iconset="$src/AppIcon.iconset"
rm -rf "$iconset"
mkdir -p "$iconset"
for s in 16 32 128 256; do
  sips -z $s $s assets/logo.png --out "$iconset/icon_${s}x${s}.png" >/dev/null
  d=$((s * 2))
  sips -z $d $d assets/logo.png --out "$iconset/icon_${s}x${s}@2x.png" >/dev/null
done
cp assets/logo.png "$iconset/icon_512x512.png"
iconutil -c icns "$iconset" -o "$res/AppIcon.icns"

version=$(sed -n 's/^ *version: "\(.*\)"/\1/p' package.blood | head -n 1)
cat > "$app/Contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleName</key><string>Bandoneón Studio</string>
  <key>CFBundleDisplayName</key><string>Bandoneón Studio</string>
  <key>CFBundleIdentifier</key><string>io.github.luciopablogutierrez.bandoneon-studio</string>
  <key>CFBundleExecutable</key><string>bandoneon-studio</string>
  <key>CFBundleIconFile</key><string>AppIcon</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>$version</string>
  <key>CFBundleVersion</key><string>$version</string>
  <key>LSMinimumSystemVersion</key><string>15.0</string>
  <key>NSHighResolutionCapable</key><true/>
  <key>NSMicrophoneUsageDescription</key><string>Bandoneón Studio listens to your bandoneon to check the notes you play. Nothing is recorded or sent anywhere.</string>
</dict>
</plist>
EOF

# Ad-hoc signature (no Apple developer account): Apple Silicon needs every binary signed.
codesign --force --sign - "$app/Contents/Frameworks/libverovio.dylib"
codesign --force --sign - "$app/Contents/Frameworks/libbandoscore.dylib"
codesign --force --sign - "$app"

# ---- the disk image ----
stage="$src/dmg"
rm -rf "$stage"
mkdir -p "$stage"
cp -R "$app" "$stage/"
ln -s /Applications "$stage/Applications"
hdiutil create -volname "Bandoneon Studio" -srcfolder "$stage" -ov -format UDZO \
  "$dist/BandoneonStudio-macOS-arm64.dmg"
echo "ready: dist/BandoneonStudio-macOS-arm64.dmg"
