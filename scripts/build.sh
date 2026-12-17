#!/usr/bin/env bash
set -euo pipefail
repo_dir="$(cd -- "$(dirname -- "$0")/.." && pwd -P)"
if (( $# > 1 )); then
    echo 'Usage: scripts/build.sh [game.iso|game.cso]' >&2
    exit 2
fi
args=()
if (( $# )); then args+=("$(realpath -- "$1")"); fi
cd "$repo_dir"
./scripts/prepare-linux.sh
exec ./build/linux/.support/scripts/build-game.sh "${args[@]}"
