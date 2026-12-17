#!/usr/bin/env bash
# Call only on clean offline SDK stages. Never stage from a player install.
set -euo pipefail
cd "$(dirname "$0")/.."
stage=$(realpath "${1:?supply directory containing clean lin and win folders}")
for os in lin win; do
  dir="$stage/$os"
  python3 tools/release/audit.py "$dir"
  s="$dir/.support"
  cp tools/release/setup.cmake "$s/scripts/"
  cp tools/release/CMakeLists.txt "$s/templates/"
  cp -r game/{patches,platform} "$s/templates/"
  cp -r launcher/. "$s/launcher-source/"
  cp tools/release/README.txt "$dir/"
  if [[ $os == lin ]]; then
    cp 'build/linux/Astonishia Launcher' "$dir/.launcher"
    install -m755 scripts/release-start.sh "$dir/Astonishia Launcher"
  else
    cp 'build/windows/Astonishia Launcher.exe' "$dir/"
  fi
  (cd "$s"; find sdk bin scripts templates toolchain prebuilt launcher-source -type f -print0 | LC_ALL=C sort -z | xargs -0 sha256sum) | sha256sum | cut -d' ' -f1 > "$s/payload-id"
done
