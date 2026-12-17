#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1
export HOST_DISPLAY=$DISPLAY HOST_AUTH=$XAUTHORITY
xrandr --listmonitors |grep -qE 'DP-1 1920/.*x1080/.*\+0\+0 ' || exit 2
mkdir -p build/linux/.support/bin
[[ -x build/linux/.support/bin/preview ]] || c++ -O2 tools/preview.cpp -lX11 -lXext -o build/linux/.support/bin/preview
exec xvfb-run -a -s "-screen 0 1400x900x24" bash -ec '
echo "export DISPLAY=$DISPLAY XAUTHORITY=$XAUTHORITY" >logs/display
./scripts/run.sh --writable-root logs/ms0 "$@" >logs/visible 2>&1 &
pid=$!
echo "$pid" >logs/pid
trap "kill -KILL $pid 2>/dev/null || true" EXIT
w=$(timeout 10 xdotool search --sync --onlyvisible --pid "$pid" --name "^Astonishia Story$"|head -1)
test -n "$w"
touch logs/show
DISPLAY="$HOST_DISPLAY" XAUTHORITY="$HOST_AUTH" build/linux/.support/bin/preview "$DISPLAY" "$XAUTHORITY" "$w" logs/show
' _ "$@"
