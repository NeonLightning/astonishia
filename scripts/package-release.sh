#!/usr/bin/env bash
# Package the two clean SDK folders prepared by stage-release.sh.
set -euo pipefail
umask 022
cd "$(dirname "$0")/.."
stage=$(realpath "${1:?pass the clean stage parent}")
tools=$(realpath "${2:?pass the folder with appimagetool and runtime-x86_64}")
out="$stage/out"
app="$stage/AppDir"
mkdir "$out" "$app"
for os in lin win; do
  dir="$stage/$os"
  python3 tools/release/audit.py "$dir"
  test -s "$dir/.support/payload-id"
  cp LICENSE LICENSING.md THIRD_PARTY_NOTICES.md recomplauncher.json "$dir/"
done
(cd "$stage/win"; zip -q -r -3 "$out/Astonishia-Story-Windows-x86_64.zip" .) &
windows=$!
tar --owner=0 --group=0 --transform='flags=r;s,^lin,Astonishia-Story,' -C "$stage" -cf - lin | gzip -2 >"$out/Astonishia-Story-Linux-x86_64.tar.gz" &
linux=$!
cp -a "$stage/lin/." "$app/"
cp tools/release/{AppRun,astonishia.desktop,astonishia.svg,AppImage-LICENSE.txt} "$app/"
rsvg-convert -w 256 -h 256 "$app/astonishia.svg" -o "$app/astonishia.png"
ln -s astonishia.png "$app/.DirIcon"
python3 - "$app/recomplauncher.json" <<'PY'
import json,sys,pathlib
p=pathlib.Path(sys.argv[1])
profile=json.loads(p.read_text())
for step in ('prepare','start'):
    profile[step]['program']=['Astonishia-Story-Linux-x86_64.AppImage']
p.write_text(json.dumps(profile,indent=2,ensure_ascii=False)+'\n')
PY
(cd "$app"; find . -type f ! -name .bundle-id -print0 | LC_ALL=C sort -z | xargs -0 sha256sum) | sha256sum | cut -d' ' -f1 > "$app/.bundle-id"
chmod -R a+rX "$app"
ARCH=x86_64 "$tools/appimagetool" --appimage-extract-and-run --no-appstream --runtime-file "$tools/runtime-x86_64" --comp zstd --mksquashfs-opt=-Xcompression-level --mksquashfs-opt=8 --mksquashfs-opt=-processors --mksquashfs-opt=4 "$app" "$out/Astonishia-Story-Linux-x86_64.AppImage"
wait "$windows"
wait "$linux"
(cd "$out"; sha256sum Astonishia-Story-* >SHA256SUMS.txt)
