#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
w=$(realpath "${1:?pass the clean Windows stage}")
mkdir -p "${2:?pass the output folder}"
out=$(realpath "$2")
file=Astonishia-Story-Windows-x86_64.zip
test -s "$w/Build.exe"
test -s "$w/.support/payload-id"
test ! -e "$out/$file"
python3 tools/release/audit.py "$w"
(cd "$w"; zip -q -r -6 "$out/$file" .)
(cd "$out"; unzip -tq "$file"; sha256sum "$file" > "$file.sha256")
