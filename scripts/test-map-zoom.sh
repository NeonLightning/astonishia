#!/usr/bin/env bash
# Check both camera modes against the same private field save.
set -euo pipefail
umask 077
cd "$(dirname "$0")/.."
root=$PWD
work=$(mktemp -d "$root/.map-check.XXXXXX")
out=$work
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/.support/game/ms0"
cp build/linux/astonishia "$work/"
cp build/linux/.support/{guest_image,relocations}.bin "$work/.support/"
ln -s "$root"/build/linux/.support/game/{disc,original} "$work/.support/game/"
cp logs/town/slot1.rgs "$work/town.rgs"
cd "$work"
export out SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1
for mode in 0 1; do
  AST_MAP_ZOOM=$mode timeout 25 xvfb-run -a -s '-screen 0 1440x900x24' bash -eu <<'TEST'
name="$out/view-$AST_MAP_ZOOM"
./astonishia --display-scale fit --filter 0 --mute --load-state "$PWD/town.rgs" >"$name.log" 2>&1 &
p=$!
trap 'kill "$p" 2>/dev/null || true' EXIT
w=$(timeout 12 xdotool search --sync --onlyvisible --all --pid "$p" --name '^Astonishia Story' | head -1)
sleep 2
grep -F '[savestate] loaded' "$name.log"
test "$(xdotool getwindowpid "$w")" = "$p"
test "$(readlink /proc/$p/exe)" = "$PWD/astonishia"
if [[ $AST_MAP_ZOOM == 1 ]]; then
  xdotool windowmove "$w" 0 0 windowsize "$w" 1200 680
else
  xdotool windowmove "$w" 0 0 windowsize "$w" 960 544
fi
sleep .5
check_frame() {
  # Stream each observation through ImageMagick without keeping screenshots.
  colors=$(import -window "$w" -depth 8 miff:- | identify -format '%k' -)
  echo "zoom=$AST_MAP_ZOOM $1 colors=$colors"
  test "$colors" -gt 128
}
check_frame stationary
if [[ $AST_MAP_ZOOM == 1 ]]; then
  # The western red flag is completely outside the original actor list.
  # Count red cloth pixels in its interior at 2x scale, excluding the pole.
  red=$(import -window "$w" -depth 8 miff:- |
    magick - -crop 48x52+40+12 +repage -fx 'r>0.4 && r>1.8*g && r>1.8*b ? 1 : 0' \
      -format '%[fx:round(mean*w*h)]' info:)
  echo "West flag red pixels=$red"
  test "$red" -gt 350
fi
xdotool windowfocus "$w" keydown Left
sleep .65
xdotool keyup Left
sleep .25
check_frame walking
TEST
done
cmp "$root/logs/town/slot1.rgs" town.rgs
