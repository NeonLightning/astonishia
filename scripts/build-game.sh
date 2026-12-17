#!/usr/bin/env bash
set -euo pipefail
umask 077
support="$(cd -- "$(dirname -- "$0")/.." && pwd -P)"
cd "$support"
mkdir -p logs
exec 9>logs/build.lock
flock -n 9 || { echo "Another build is running."; exit 1; }
valid_disc() {
    [[ -f "$1" && $(stat -c %s -- "$1") == 115539968 &&
       "$(sha256sum < "$1" | cut -d' ' -f1)" == 7e79576f1e6c4194cacf42ec64e629bd981113ef5c0f79b96b2a1cd03ff16543 ]]
}
if (( $# )); then
    echo "Checking the US 1.02 image…"
    image="$(realpath -- "$1")"
    if [[ "${image,,}" == *.cso ]]; then
        echo "Expanding CSO v1…"
        scratch=$(mktemp -d "$support/.cso-XXXXXXXX")
        trap 'rm -f -- "$scratch/disc.iso"; rmdir -- "$scratch"' EXIT
        bin/unpack-cso "$image" "$scratch/disc.iso"
        image="$scratch/disc.iso"
    fi
    valid_disc "$image" || exit 3
fi
if [[ ! -f game/project.toml ]]; then
    : "${image:?Select an Astonishia Story ISO or CSO first}"
    export PSPRECOMP_TOOLCHAIN_ROOT="$support/toolchain/psprism"
    export PSPRECOMP_PSPDECRYPT="$support/bin/pspdecrypt"
    bin/psprism init "$image" --display-name 'Astonishia Story' --project-name astonishia --output game --extract-disc -y
fi
test -s game/disc/PSP_GAME/USRDIR/asto.dat
valid_disc game/original/disc.iso || exit 3
rsync -a --checksum templates/ game/
rsync -a --checksum toolchain/psprism/runtime/ game/runtime/
cmake -S game -B game/build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DRGL_DESKTOP_DIALOGS=OFF
cmake --build game/build/linux --target astonishia --parallel "${JOBS:-8}"
test -x ../astonishia
for data in guest_image.bin relocations.bin; do
    cmake -E copy_if_different "game/src/generated/$data" "$data"
done
test -s guest_image.bin
test -s relocations.bin
echo ULUS10083 >complete.tmp
mv -f complete.tmp complete
