#!/usr/bin/env bash
# Prepare the sony-a6000 QEMU machine from a local ILCE-6000 3.21 extraction.
set -euo pipefail
export LC_ALL=C

usage() {
    echo "Usage: bash $0 [--inputs-only|--provision-only] [outDir [boardDir [qemuBinary [fwtoolDir]]]]"
}
mode=all
case "${1:-}" in
    --inputs-only) mode=inputs; shift ;;
    --provision-only) mode=provision; shift ;;
    -h|--help) usage; exit 0 ;;
esac
if (( $# > 4 )); then usage >&2; exit 2; fi

project=$(cd "$(dirname "$0")/.." && pwd -P)
cache=${A6K_BUILD_CACHE:-"$project/.gocache/a6000-system"}
extracted=$(realpath -e -- "${1:-$project/../outDir}")
board=$(realpath -e -- "${2:-$cache/upstream/emulators/a6000}")
qemu=${3:-${A6K_QEMU:-$cache/bin/qemu-system-arm}}
fwtool=${4:-$cache/fwtool}
fwtool_revision=cdba742b73eed5981480c326aeb30033aabf0223
tree="$extracted/firmware.tar_unpacked"
devices="$tree/0700_part_image/dev"
kernel="$devices/nflasha3_unpacked_unpacked"
rootfs="$devices/nflasha7_unpacked_unpacked"
[[ -f "$kernel/vmlinux.bin" && -f "$board/tools/mknand_synth.py" ]] || {
    echo "Expected an extracted updater and an AlphaPrism ILCE-6000 board directory." >&2
    exit 1
}
if [[ $mode != inputs ]]; then
    qemu=$(realpath -e -- "$qemu")
    "$qemu" -machine help | grep -E '^sony-a6000[[:space:]]' >/dev/null || {
        echo "The selected QEMU build must provide the sony-a6000 machine." >&2; exit 1
    }
fi

state="$board/state"
mkdir -p -- "$state"
exec 9>"$state/.prepare.lock"
flock -x 9
work=$(mktemp -d -- "$state/.prepare.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
# The upstream tools expect a parent containing unpacked/firmware.tar_unpacked.
reference=$(printf '%s' "$extracted" | sha256sum | cut -c1-16)
fw="$state/firmware-$reference"
mkdir -p -- "$fw"
if [[ ! -e "$fw/unpacked" && ! -L "$fw/unpacked" ]]; then ln -s -- "$extracted" "$fw/unpacked"; fi
[[ $(realpath -e -- "$fw/unpacked") == "$extracted" ]] || { echo "Incorrect firmware reference in $fw" >&2; exit 1; }
export A6K_FW="$fw"

hash_inputs() {
    # Also cover the packed partitions the guest will mount after the stage-1 loader.
    {
        find "$devices" -maxdepth 1 -type f -regextype posix-extended -regex '.*/nflasha[0-9]+' -print0
        find "$tree/0110_backup" "$tree/0800_appli/setting" "$tree/0800_appli/lens" -type f -print0
        find -L "$rootfs/lib" -maxdepth 1 -type f -print0
        printf '%s\0' "$tree/0300_partconf/partinf.conf" "$tree/0800_appli/tmp/config.spec" \
            "$kernel/vmlinux.bin" "$kernel/initrd.img" "$rootfs/bin/busybox" \
            "$kernel"/initrd.img_unpacked/kmod/{devno,dmac,ldec,lld,nand}.ko \
            "$board/provision/a6kcopy" "$board/provision/loader.cpio" "$state/synth.bin" \
            "$board/data/handoff_80021000.bin" "$board/data/submicro_frames.bin"
    } | sort -z | xargs -0 sha256sum --
}

build_helper() {
    local source="$board/provision/a6kcopy.c" output="$work/a6kcopy"
    local flags=(-march=armv7-a -marm -O2 -nostdlib -static -ffreestanding)
    local windows_clang='/mnt/c/Program Files/LLVM/bin/clang.exe'
    if command -v arm-none-eabi-gcc >/dev/null; then
        arm-none-eabi-gcc "${flags[@]}" -Wl,-Ttext-segment=0x10000 -o "$output" "$source"
    elif command -v clang >/dev/null && command -v ld.lld >/dev/null; then
        clang --target=arm-linux-gnueabi "${flags[@]}" -mfloat-abi=soft -fno-stack-protector \
            -fuse-ld=lld -Wl,--image-base=0x10000 -o "$output" "$source"
    elif [[ -x "$windows_clang" ]] && command -v wslpath >/dev/null; then
        "$windows_clang" --target=arm-linux-gnueabi "${flags[@]}" -mfloat-abi=soft -fno-stack-protector \
            -fuse-ld=lld -Wl,--image-base=0x10000 -o "$(wslpath -w "$output")" "$(wslpath -w "$source")"
    else
        echo "Install gcc-arm-none-eabi or Clang and LLD to build the stage-1 ARM helper." >&2
        return 1
    fi
    chmod +x -- "$output"
    mv -f -- "$output" "$board/provision/a6kcopy"
}

if [[ $mode != provision ]]; then
    command -v mkfs.vfat >/dev/null || { echo "Install dosfstools for mkfs.vfat." >&2; exit 1; }
    if [[ ! -d "$fwtool" ]]; then
        git clone --no-checkout https://github.com/ma1co/fwtool.py.git "$fwtool"
        git -C "$fwtool" checkout --detach "$fwtool_revision"
    fi
    if (( $# < 4 )); then
        # Read this exact revision even if a pre-existing cache has a different HEAD.
        if ! git -C "$fwtool" cat-file -e "$fwtool_revision^{commit}"; then
            git -C "$fwtool" fetch origin "$fwtool_revision"
        fi
        mkdir -- "$work/fwtool"
        git -C "$fwtool" archive "$fwtool_revision" fwtool | tar -x -C "$work/fwtool"
        fwtool="$work/fwtool"
    fi
    build_helper
    python3 -IB "$board/tools/mkdata.py" --fwtool "$fwtool" --nflasha5 "$devices/nflasha5" --out "$work/data"
    python3 -I "$board/tools/mknand_synth.py" --fw "$fw" --wbi "$work/data/wbi" "$work/synth.bin"
    python3 -I "$board/provision/mkinitramfs.py" "$work/loader.cpio" loader.sh
    mkdir -p -- "$board/data/wbi"
    mv -f -- "$work/data/wbi/"{map.tsv,ram.bin} "$board/data/wbi/"
    mv -f -- "$work/data/"{handoff_80021000.bin,submicro_frames.bin} "$board/data/"
    mv -f -- "$work/loader.cpio" "$board/provision/loader.cpio"
    mv -f -- "$work/synth.bin" "$state/synth.bin"
    hash_inputs > "$work/logical-inputs.sha256"
    mv -f -- "$work/logical-inputs.sha256" "$state/logical-inputs.sha256"
elif ! hash_inputs | cmp -s -- "$state/logical-inputs.sha256" -; then
    echo "The staged inputs differ or are missing. Rerun without --provision-only to build them." >&2
    exit 1
fi
[[ $mode != inputs ]] || { echo "Prepared $state/synth.bin and $board/provision/loader.cpio"; exit 0; }

# A separate working directory keeps the previous NAND and input manifest in place
# while the stock kernel programs its virtual NAND through Sony's own driver.
mkdir -p -- "$work/state"
cp -- "$board/provision.sh" "$work/provision.sh"
ln -s -- "$board/provision" "$work/provision"
echo "Programming virtual NAND. Guest output goes to $work/state/provision.log."
if ! A6K_QEMU="$qemu" bash "$work/provision.sh" "$state/synth.bin" "$work/state/synth.nand"; then
    if [[ -f "$work/state/provision.log" ]]; then cp -- "$work/state/provision.log" "$state/provision.log"; fi
    echo "Provisioning failed. See $state/provision.log." >&2
    exit 1
fi
cp -- "$work/state/provision.log" "$state/provision.log"
grep -aFq 'a6k-provision: nand.ko loaded rc=0' "$state/provision.log"
printf -v logical_length '0x%08x' "$(stat -c %s -- "$state/synth.bin")"
grep -aFq "a6kcopy: image length $logical_length" "$state/provision.log"
grep -aFq 'a6kcopy: done' "$state/provision.log"
grep -aFq 'a6k-provision: OK' "$state/provision.log"
mv -f -- "$work/state/synth.nand" "$state/synth.nand"
python3 -I "$board/tools/inputs.py" init --force --nand "$state/synth.nand" --base "$state/synth.nand" --fw "$fw"
python3 -I "$board/tools/inputs.py" check --nand
echo "Verified $state/synth.nand. $board/inputs.local.json now selects this image for run.sh."
