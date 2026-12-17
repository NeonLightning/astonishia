#!/usr/bin/env bash
set -euo pipefail
umask 077
repo_dir="$(cd -- "$(dirname -- "$0")/.." && pwd -P)"
cd "$repo_dir"
jobs=${JOBS:-4}
mkdir -p build/.work/pspdecrypt
rsync -a --exclude=.git --exclude='*.o' --exclude=/pspdecrypt toolchain/pspdecrypt/ build/.work/pspdecrypt/
make -C build/.work/pspdecrypt CC=gcc CXX=g++ -j"$jobs"
make -C toolchain/psprism BUILD_DIR=../../build/.work/psprism -j"$jobs" psprism
./scripts/launcher-build.sh
install -m 700 build/.work/psprism/bin/psprism build/.work/pspdecrypt/pspdecrypt build/linux/.support/bin/
