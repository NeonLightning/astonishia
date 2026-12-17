#!/bin/bash
set -eu
umask 077
cd "$(dirname "$0")/.support"
if [[ -v RECOMPLAUNCHER_DATA || ${1:-} == --prepare || ${1:-} == --play ]]; then
    [[ ${RECOMPLAUNCHER_DATA:-} = /* ]] || { echo "Missing absolute RECOMPLAUNCHER_DATA" >&2; exit 2; }
    host="$RECOMPLAUNCHER_DATA/host"
    mkdir -p "$host/.support"
    (
      flock 8
      if [[ ! -x "$host/.launcher" ]] || ! cmp -s payload-id "$host/.support/payload-id"; then
        echo "progress 0.01 Preparing offline tools"
        cp -a --remove-destination sdk bin prebuilt templates scripts toolchain DejaVuSansCondensed.ttf "$host/.support/"
        cp --remove-destination ../.launcher "$host/.launcher"
        cp payload-id "$host/.support/payload-id.new"
        mv "$host/.support/payload-id.new" "$host/.support/payload-id"
      fi
    ) 8>"$host/.stage.lock"
    cd "$host/.support"
fi
base=$PWD
lib="$base/sdk/usr/lib"
loader="$lib/ld-linux-x86-64.so.2"
(
  flock 9
  if [[ ! -f .installed || $(cat .installed) != "$base" || ../.launcher -nt .installed ]]; then
    for exe in ../.launcher bin/psp{decrypt,rism} bin/unpack-cso sdk/usr/bin/{cmake,ninja}; do
      "$loader" --library-path "$lib" bin/patchelf --set-interpreter "$loader" --force-rpath --set-rpath "$lib" "$exe"
    done
    printf '%s\n' "$base" >.installed
  fi
) 9>.install.lock
export QT_PLUGIN_PATH="$lib/qt6/plugins"
exec "$base/../.launcher" "$@"
