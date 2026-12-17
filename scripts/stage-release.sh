#!/usr/bin/env bash
# Call only on clean offline SDK stages. Never stage from a player install.
set -euo pipefail
cd "$(dirname "$0")/.."
stage=$(realpath "${1:?supply directory containing clean lin and win folders}")
scripts/windows-stage.sh "${2:?pass the MinGW64 Qt prefix}" "$stage/win"
dir="$stage/lin"
python3 tools/release/audit.py "$dir"
s="$dir/.support"
install -m755 build/linux/.support/bin/unpack-cso "$s/bin/"
cp tools/release/setup.cmake "$s/scripts/"
cp tools/release/CMakeLists.txt "$s/templates/"
cp -r game/{patches,platform} "$s/templates/"
install -Dm644 toolchain/psprism/runtime/src/stubs/ge/map_bounds.hpp \
  "$s/templates/runtime/src/stubs/ge/map_bounds.hpp"
cp -r launcher/. "$s/launcher-source/"
cp tools/release/README.txt "$dir/"
cp "${AST_LINUX_LAUNCHER:-build/linux/Astonishia Launcher}" "$dir/.launcher"
install -m755 scripts/release-start.sh "$dir/Astonishia Launcher"
(cd "$dir"; find .launcher .support/{sdk,bin,scripts,templates,toolchain,prebuilt,launcher-source} -type f -print0 | LC_ALL=C sort -z | xargs -0 sha256sum) | sha256sum | cut -d' ' -f1 > "$s/payload-id"
