#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
export SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1
export SDL_JOYSTICK_DEVICE=/dev/null
exec xvfb-run -a -s "-screen 0 1280x800x24" bash -eu <<'TEST'
game=$(sed -n 's/^project_name = "\(.*\)"/\1/p' game/project.toml)
title=$(sed -n 's/^display_name = "\(.*\)"/\1/p' game/project.toml)
args=()
if [[ $game == crimsongem ]]; then args+=(--load-state logs/system/slot1.rgs); fi
dir=logs/intro-input
mkdir -p "$dir"
scripts/run.sh --mute --writable-root "$dir/ms0" "${args[@]}" >"$dir/out" 2>&1 &
p=$!
trap 'kill -KILL "$p" 2>/dev/null || true' EXIT
w=$(timeout 12 xdotool search --all --onlyvisible --sync --pid "$p" --name "^$title( [|] .*)?$"|head -1)
check(){
 [[ $(readlink /proc/$p/exe) == "$PWD/build/linux/$game" && $(xdotool getwindowpid "$w") == "$p" && $(xdotool getwindowname "$w") == "$title"* ]]
}
press(){
 check
 xdotool keydown --window "$w" "$1"
 sleep .12
 check
 xdotool keyup --window "$w" "$1"
}
sleep 1
check
import -window "$w" -resize 180x "$dir/before.jpg"
press k
sleep 2
check
import -window "$w" -resize 180x "$dir/after.jpg"
exit 0
TEST
