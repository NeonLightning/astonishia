#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1 SDL_JOYSTICK_DEVICE=/dev/null
xvfb-run -a -s "-screen 0 1400x900x24" bash -ec '
echo "export DISPLAY=$DISPLAY XAUTHORITY=$XAUTHORITY" >logs/replaydisp
./scripts/run.sh --load-state logs/check/slot1.rgs --writable-root logs/ms0 --gamepad-log --verbose >logs/replay 2>&1 &
pid=$!
echo "$pid" >logs/replaypid
trap "kill -KILL $pid 2>/dev/null || true" EXIT
sleep 150
'
