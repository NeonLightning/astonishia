#!/usr/bin/env bash
set -euo pipefail
umask 077
cd "$(dirname "$0")/.."
root=$PWD
mkdir -p logs/launcher-tests
work=$(mktemp -d "$PWD/logs/launcher-tests/options.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
cp build/linux/{astonishia,"Astonishia Launcher"} "$work/"
mkdir -p "$work/.support/game/"{ms0,states}
cp build/linux/.support/{guest_image.bin,relocations.bin,complete} "$work/.support/"
cp build/linux/.support/game/project.toml "$work/.support/game/"
ln -s "$PWD"/build/linux/.support/game/{disc,original} "$work/.support/game/"
cp logs/town/slot1.rgs* "$work/.support/game/states/"
if [[ ! -f "$work/.support/game/states/slot1.rgs.bmp" ]]; then
  magick -size 480x272 xc:navy "$work/.support/game/states/slot1.rgs.bmp"
fi
echo broken >"$work/.support/game/states/incompatible.rgs"
g++ -fPIC -std=c++20 -Itoolchain/psprism/runtime/src/host tools/test-launcher-options.cpp $(pkg-config --cflags --libs Qt6Widgets sdl2) -o "$work/check"
cd "$work"
export QT_QPA_PLATFORM=xcb SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1
xvfb-run -a -s "-screen 0 1440x900x24" bash -eu <<'TEST'
QT_QPA_PLATFORM=offscreen timeout -k 2 30 ./check --navigation
timeout 18 ./check
./"Astonishia Launcher" &
p=$!
trap 'kill "$p" 2>/dev/null || true' EXIT
w=$(timeout 8 xdotool search --all --onlyvisible --sync --pid "$p" --name "^Astonishia Story Launcher$")
sleep .5
xdotool key --window "$w" Return 2>/dev/null
timeout 18 tail --pid="$p" -f /dev/null || { cat .support/logs/startup.log; exit 1; }
wait "$p"
trap - EXIT
gw=$(xdotool search --onlyvisible --name "^Astonishia Story( [|] Loaded slot1)?$")
gp=$(xdotool getwindowpid "$gw")
[[ $(readlink /proc/$gp/exe) == "$PWD/astonishia" ]]
trap 'kill -KILL "$gp" 2>/dev/null || true' EXIT
tr '\0' '\n' </proc/$gp/cmdline >args
for arg in --mute --fullscreen --load-state; do grep -Fx -- "$arg" args; done
head -20 .support/logs/startup.log
grep -F 'render=480x272 scaling=integer' .support/logs/startup.log
grep -F '[map] zoom out=25%' .support/logs/startup.log
grep -F 'Sharp Bilinear smooth=60' .support/logs/startup.log
grep -F '[savestate] loaded ' .support/logs/startup.log
sleep 1
[[ $(xdotool getwindowpid "$gw") == "$gp" && $(xdotool getwindowname "$gw") == "Astonishia Story"* ]]
xdotool key --window "$gw" F5
sleep 2
tail -8 .support/logs/startup.log
import -window "$gw" resumed.png
TEST
python3 - <<'PYTEST'
import struct
data=open('.support/game/states/slot1.rgs','rb').read()
for offset,expected in [(0x42bc00,99999),(0x42bc38,999),(0x42b810,99),(0x42b8ec,99),(0x42c29c,64),(0x42c2a0,39)]:
    value=struct.unpack_from('<I',data,60+offset)[0]
    print(hex(offset),value)
    assert value==expected
PYTEST
