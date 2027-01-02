#!/usr/bin/env bash
# Package the five files consumed by the two-stage sony-a6000 boot.
set -euo pipefail
export LC_ALL=C

if (( $# < 1 || $# > 2 )); then
    echo "Usage: bash $0 output.tar.gz [prepared-board-directory]" >&2
    exit 2
fi

project=$(cd "$(dirname "$0")/.." && pwd -P)
cache=${A6K_BUILD_CACHE:-"$project/.gocache/a6000-system"}
board=$(realpath -e -- "${2:-$cache/upstream/emulators/a6000}")
outdir=$(dirname -- "$1")
outname=$(basename -- "$1")
[[ $outname == *.tar.gz ]] || { echo "Choose a .tar.gz output filename." >&2; exit 2; }
mkdir -p -- "$outdir"
outdir=$(realpath -e -- "$outdir")

if [[ ! -f "$board/inputs.local.json" || ! -f "$board/state/logical-inputs.sha256" ]]; then
    echo "Run build/prepare-camera.sh on the extracted firmware before exporting." >&2
    exit 1
fi
# Wait for any simultaneous provisioning run to publish its completed inputs.
exec 9<"$board/state/.prepare.lock"
flock -s 9
inputs=(python3 -I "$board/tools/inputs.py")
"${inputs[@]}" check --nand
fw=$("${inputs[@]}" get fw_dir)
data=$("${inputs[@]}" get data_dir)
nand=$("${inputs[@]}" get nand)
loader="$board/provision/loader.cpio"
loader_record=$(sha256sum -- "$loader")
grep -Fqx -- "$loader_record" "$board/state/logical-inputs.sha256" || {
    echo "The loader differs from the provisioned image. Rerun build/prepare-camera.sh." >&2
    exit 1
}

stage=$(mktemp -d)
partial=''
trap 'rm -rf -- "$stage"; if [[ -n "$partial" ]]; then rm -f -- "$partial"; fi' EXIT
partial=$(mktemp --tmpdir="$outdir" .a6000-fixture.XXXXXXXX)
kernel="$fw/unpacked/firmware.tar_unpacked/0700_part_image/dev/nflasha3_unpacked_unpacked/vmlinux.bin"
ln -s -- "$kernel" "$stage/vmlinux.bin"
ln -s -- "$loader" "$stage/loader.cpio"
ln -s -- "$nand" "$stage/synth.nand"
ln -s -- "$data/handoff_80021000.bin" "$stage/handoff_80021000.bin"
ln -s -- "$data/submicro_frames.bin" "$stage/submicro_frames.bin"

# Strip machine-local paths, timestamps and owners. Flat regular files let the
# Rust runner use the same archive at any checkout path without shell scripts.
tar --create --file=- --directory="$stage" --dereference --format=ustar \
    --mtime=@0 --owner=0 --group=0 --numeric-owner --mode=0444 -- \
    vmlinux.bin loader.cpio synth.nand handoff_80021000.bin submicro_frames.bin |
    gzip -n -1 > "$partial"
mv -fT -- "$partial" "$outdir/$outname"
partial=''
sha256sum -- "$outdir/$outname"
