#!/usr/bin/env bash
set -euo pipefail
umask 077
repo_dir="$(cd -- "$(dirname -- "$0")/.." && pwd -P)"
cd "$repo_dir"
install_dir=build/linux
support_dir="$install_dir/.support"
mkdir -p "$support_dir"/{bin,scripts,templates,toolchain/psprism}
cmake -S launcher -B build/.work/launcher -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/.work/launcher --parallel "${JOBS:-4}"
rsync -a --checksum game/ "$support_dir/templates/"
rsync -a --checksum toolchain/psprism/{runtime,include,LICENSE,LICENSING.md,THIRD_PARTY_NOTICES.md} "$support_dir/toolchain/psprism/"
install -m 700 scripts/build-game.sh "$support_dir/scripts/"
printf 'Launcher built in %s\n' "$install_dir"
