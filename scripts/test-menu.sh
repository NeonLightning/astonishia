#!/bin/bash
set -eu
umask 077
cd "$(dirname "$0")/.."
export SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1
test -s logs/check/slot1.rgs
exec xvfb-run -a -s "-screen 0 2304x1200x24" bash -ec '
./scripts/run.sh --load-state logs/check/slot1.rgs --writable-root logs/ms0 >logs/size-test 2>&1 &
pid=$!
trap "kill -KILL $pid 2>/dev/null || true" EXIT
target(){
 test "$(readlink /proc/$pid/exe)" = "$PWD/build/linux/astonishia"
 w=$(xdotool search --all --onlyvisible --pid "$pid" --name "^Astonishia Story$")
}
sleep 4
target
xdotool key --window "$w" Escape
sleep 1
grep -q "terminal.*paused" logs/size-test
for size in 480x272 1920x810 1280x720; do
 target
 xdotool windowmove "$w" 0 0 windowsize "$w" "${size%x*}" "${size#*x}"
 sleep 1
 import -window "$w" logs/menu-$size.png
 magick logs/menu-$size.png -gravity East -crop 40%x100%+0+0 -format "%k colors on right\n" info:
done
'
