#!/bin/bash
cd "$(dirname "$0")/.." || exit 1
export SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1 DEBUGINFOD_URLS=
xvfb-run -a gdb -nx -batch -ex 'set pagination off' -ex 'python import threading; threading.Timer(5, lambda: gdb.post_event(lambda: gdb.execute("interrupt"))).start()' -ex run -ex 'thread apply all bt 10' --args build/linux/astonishia >logs/stack 2>&1
grep -E "run_function|sceKernel|psprecomp|refract" logs/stack|head -28
