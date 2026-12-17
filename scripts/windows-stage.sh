#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
m=$(realpath "${1:?supply the matching mingw64 Qt development prefix}")
w=$(realpath "${2:-build/.work/compact/win}")
s=$w/.support
test -s "$s/lib/runtime.a"
test ! -e "$s/game"
test ! -e "$w/astonishia.exe"
test -s "$s/sdk/include/GL/gl.h"
test ! -e "$s/sdk/bin/cmake.exe"
test ! -e "$s/sdk/bin/ninja.exe"
compile() {
  x86_64-w64-mingw32-g++ -std=c++20 -O1 -s -DNOMINMAX -Ilauncher/tools \
    -Itoolchain/psprism/runtime/src/host -I"$m"/include/qt6 \
    -I"$m"/include/qt6/{QtCore,QtGui,QtWidgets} "$1" \
    "$m"/lib/libQt6{Widgets,Gui,Core}.dll.a -mwindows -o "$2" "${@:3}"
}
compile tools/release/Build.cpp "$w/Build.exe" -idirafter "$m/include" "$m/lib/libz.dll.a"
test -s "$w/libz-1.dll"
x86_64-w64-mingw32-objdump -p "$w/Build.exe" | grep -i 'DLL Name: libz-1.dll'
compile launcher/tools/launcher.cpp "$w/Astonishia Launcher.exe" -lSDL2
mkdir -p "$s"/{templates,toolchain/pspdecrypt,launcher-source}
cp -r game/{patches,platform} "$s/templates/"
cp -r launcher/. "$s/launcher-source/"
cp tools/release/Build.cpp "$s/"
git ls-files -z toolchain/psprism | tar -cf - --null -T - | tar -xC "$s"
git -C toolchain/pspdecrypt archive HEAD | tar -xC "$s/toolchain/pspdecrypt"
cp tools/release/windows-sources.txt "$w/SDK-SOURCES.txt"
cp LICENSE LICENSING.md THIRD_PARTY_NOTICES.md recomplauncher.json tools/release/README.txt "$w/"
(cd "$w"; find . -type f ! -name payload-id -print0 | LC_ALL=C sort -z | xargs -0 sha256sum) | sha256sum | cut -d' ' -f1 > "$s/payload-id"
python3 tools/release/audit.py "$w"
