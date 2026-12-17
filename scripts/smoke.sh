#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1
exec xvfb-run -a -s "-screen 0 1280x800x24" bash -c '
ulimit -c 0
./scripts/run.sh --verbose --render-log --writable-root logs/ms0 >logs/play 2>&1 &
pid=$!
trap "kill -KILL $pid 2>/dev/null || true" EXIT
for i in 1 2 3 4 5 6 7 8; do
 sleep 2
 kill -0 $pid || break
 w=$(xdotool search --onlyvisible --pid "$pid" --name "^Astonishia Story$" |head -1)
 if [[ -n "$w" ]]; then import -window "$w" -resize 480x272 logs/frame$i.jpg; fi
done
tail -15 logs/play
'
