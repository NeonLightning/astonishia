#!/usr/bin/env bash
set -euo pipefail
umask 077
cd "$(dirname "$0")/.."
test -s build/linux/.support/complete
test -x build/linux/astonishia
mkdir -p logs/launcher-tests
export SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy QT_QPA_PLATFORM=xcb LIBGL_ALWAYS_SOFTWARE=1
exec xvfb-run -a -s "-screen 0 1440x900x24" bash -eu -c '
root=$PWD
cd /tmp
"$root/build/linux/Astonishia Launcher" >"$root/logs/launcher-tests/qt.log" 2>&1 &
p=$!
trap "kill $p 2>/dev/null || true" EXIT
w=$(timeout 12 xdotool search --all --onlyvisible --sync --pid "$p" --name "^Astonishia Story Launcher$")
sleep .5
import -window "$w" "$root/logs/launcher-tests/linux.jpg"
[[ $(xdotool getwindowpid "$w") == "$p" && $(xdotool getwindowname "$w") == "Astonishia Story Launcher" ]]
xdotool key --window "$w" Return 2>/dev/null
timeout 15 tail --pid="$p" -f /dev/null
wait "$p"
trap - EXIT
gw=$(xdotool search --onlyvisible --name "^Astonishia Story$")
gp=$(xdotool getwindowpid "$gw")
[[ $(readlink /proc/$gp/exe) == "$root/build/linux/astonishia" ]]
trap "kill -KILL $gp 2>/dev/null || true" EXIT
sleep 2
import -window "$gw" "$root/logs/launcher-tests/linux-game.jpg"
grep -F "entering module_start" "$root/build/linux/.support/logs/startup.log"
'
