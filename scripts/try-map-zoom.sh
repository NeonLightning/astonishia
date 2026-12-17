#!/usr/bin/env bash
# Start a town test at 25% unless a different test zoom was requested.
set -eu
cd "$(dirname "$0")/.."
export AST_MAP_ZOOM=${AST_MAP_ZOOM:-25}
if (( $# == 0 )) && [[ -s logs/town/slot1.rgs ]]; then
    set -- --load-state "$PWD/logs/town/slot1.rgs"
fi
exec scripts/run.sh "$@"
