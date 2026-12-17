#!/usr/bin/env bash
set -euo pipefail
umask 077
cd "$(dirname "$0")/.."
root=$PWD
mkdir -p logs/scale
work=$(mktemp -d "$root/logs/scale/run.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
cp build/linux/astonishia "$work/"
mkdir -p "$work/.support/game/ms0"
cp build/linux/.support/{guest_image.bin,relocations.bin} "$work/.support/"
ln -s "$root"/build/linux/.support/game/{disc,original} "$work/.support/game/"
export root SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1
cd "$work"
xvfb-run -a -s "-screen 0 1440x900x24" bash -eu -s "$@" <<'TEST'
scene=${1:-title}
mode=${2:-fit}
out="$root/logs/scale/$scene-$mode"
[[ $scene == town || $scene == title ]] || exit 2
mkdir -p "$out"
args=()
if [[ $scene != title ]]; then args=(--load-state "$root/logs/$scene/slot1.rgs"); fi
: >"$out/wm.log"
python3 "$root/tools/test-fullscreen.py" >"$out/wm.log" 2>"$out/wm.err" &
wm=$!
until grep -q ready "$out/wm.log"; do kill -0 "$wm" || { cat "$out/wm.err"; exit 1; }; sleep .05; done
echo 4 >.support/game/render-scale.txt
SDL_VIDEO_MINIMIZE_ON_FOCUS_LOSS=0 RGL_RENDER_SCALE=3 ./astonishia --display-scale "$mode" --render-log --mute "${args[@]}" >"$out/game.log" 2>&1 &
p=$!
trap 'kill -KILL "$wm" "$p" 2>/dev/null || true' EXIT
w=$(timeout 10 xdotool search --sync --onlyvisible --all --pid "$p" --name '^Astonishia Story( [|] .*)?$'|head -1)
target(){
 [[ $(readlink /proc/$p/exe) == "$PWD/astonishia" && $(xdotool getwindowpid "$w") == "$p" && $(xdotool getwindowname "$w") == "Astonishia Story"* ]]
}
press(){
 target
 xdotool key --window "$w" --delay 155 "$1" 2>/dev/null
 sleep .15
}
shot(){
 target
 import -window "$w" -resize 480x272 "$out/$1.png"
}
sleep 2
if [[ $mode != fit ]]; then
 target
 xdotool windowsize "$w" 1200 750
 sleep .5
fi
if [[ $scene == title ]]; then press k; sleep 3; fi
shot 01-before
press F10
press F9
shot 01-hotkey
press Escape
press Escape
sleep .3
shot 01-resume
for key in Escape Down Return Down Down Right; do press "$key"; done
shot 02-menu
[[ $(cat .support/game/smoothing-percent.txt) == 10 ]]
press Left
press Down
press Return
sleep .8
shot 02-fullscreen
press Return
sleep .8
shot 02-windowed
grep -Fx "fullscreen 1" "$out/wm.log"
grep -Fx "fullscreen 0" "$out/wm.log"
press Escape
press Escape
sleep .6
shot 03-final
grep -F "render=480x272 scaling=$mode" "$out/game.log"
if grep '^\[display\]' "$out/game.log" | grep -v 'render=480x272 '; then exit 1; fi
[[ $(cat .support/game/render-scale.txt) == 4 ]]
# Allow small movements of animated sprites.
for step in 01-hotkey 01-resume 03-final; do
 error=$(magick "$out/01-before.png" "$out/$step.png" -compose difference -composite -format "%[fx:mean]" info:)
 echo "$scene $mode $step frame difference $error"
 awk -v diff="$error" 'BEGIN {exit !(diff < 0.08)}'
done
grep -E 'terminal|display|error' "$out/game.log" |grep -v present_fps |tail -12
TEST
