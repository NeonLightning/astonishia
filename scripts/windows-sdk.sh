#!/usr/bin/env bash
# Import only redistributable dependencies from the pinned portable kit.
set -euo pipefail
cd "$(dirname "$0")/.."
kit=$(realpath "${1:?supply CrimsonGemSaga-Windows-x64.zip v0.1.0}")
dev=$(realpath "${2:?supply the matching MinGW64 and multimedia development directory}")
r=$(realpath -m "${3:-build/.work/compact}")
echo "c2c287f7699ef6a9ca781d8ef9e4f42b174f815936ff76976f34a865c7e092a5  $kit" | sha256sum -c -
mkdir -p "$r"
mkdir "$r/win"
unzip -qq "$kit" '*.dll' '.support/sdk/*' '.support/lib/*.lib' '.support/lib/*.dll.a' '.support/bin/psp*.exe' '.support/fonts/DejaVuSansCondensed.ttf' 'licenses/*' 'windows-packages.txt' -d "$r/win"
mv "$r/win/.support/fonts/DejaVuSansCondensed.ttf" "$r/win/.support/"
cp /usr/share/licenses/ttf-dejavu/LICENSE "$r/win/.support/DejaVu-LICENSE"
src=$PWD/toolchain/psprism/runtime
mkdir -p "$r/obj-msys"
cd "$r/obj-msys"
export src r dev
printf '%s\n' "$src"/src/{runtime,utility_data,psp_sdk_bridge,host/{audio_engine,common,windows,linux_frontend},stubs/mpeg/media_engine}.cpp "$src"/third_party/at3_standalone/{atrac,atrac3,atrac3plus,atrac3plusdec,atrac3plusdsp,get_bits,compat,fft,mem}.cpp | xargs -P5 -n1 bash -ec '
 obj=$(basename "$1" .cpp).o
 x86_64-w64-mingw32-g++ -std=c++20 -nostdinc -nostdinc++ \
   -isystem "$r"/win/.support/sdk/include/c++/16.2.0 \
   -isystem "$r"/win/.support/sdk/include/c++/16.2.0/x86_64-w64-mingw32 \
   -isystem "$r"/win/.support/sdk/lib/gcc/x86_64-w64-mingw32/16.2.0/include \
   -isystem "$r"/win/.support/sdk/lib/gcc/x86_64-w64-mingw32/16.2.0/include-fixed \
   -isystem "$r"/win/.support/sdk/include \
   -idirafter /usr/x86_64-w64-mingw32/include -O2 -DNDEBUG -DNOMINMAX -I/usr/x86_64-w64-mingw32/include/SDL2 -DRGL_HAS_FFMPEG=1 -I"$src"/{include,include/pspsdk,src,../include,third_party/at3_standalone} -I "$dev"/ffmpeg-*/include -I "$dev"/SDL2_image-*/x86*/include -I "$dev"/SDL2_ttf-*/x86*/include -c "$1" -o "$obj"
' _
x86_64-w64-mingw32-ar rcs ../win/.support/lib/runtime.a *.o
