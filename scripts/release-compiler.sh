#!/bin/sh
tool=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)/${0##*/}
lib=${tool%/sdk/usr/*}/sdk/usr/lib
exec "$lib/ld-linux-x86-64.so.2" --library-path "$lib" --argv0 "$tool" "$tool.elf" "$@"
