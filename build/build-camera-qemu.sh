#!/usr/bin/env bash
# Build the camera's QEMU board on Linux. Install the compiler, Ninja, Git,
# pkg-config, Python 3 with venv, GLib, Pixman, zlib and libfdt development
# packages first. Python 3.9 and 3.10 also require tomli (python3-tomli on
# Ubuntu). The build supports a local VNC display and QMP screenshots.
set -euo pipefail

repo=$(cd "$(dirname "$0")/.." && pwd)
cache=${A6K_BUILD_CACHE:-"$repo/.gocache/a6000-system"}
upstream="$cache/upstream"
overlay_commit=397cf29fbb9f26719e746aa5bb384d2c47fe715c
qemu_commit=005c61c0ef6f6ae615283440b4bb7be51b2c6ddd
export A6400_QEMU_DIR=${A6400_QEMU_DIR:-"${XDG_CACHE_HOME:-$HOME/.cache}/a6000-system/qemu-11.1.3"}

mkdir -p "$cache/bin" "$(dirname "$A6400_QEMU_DIR")"
if [[ ! -d "$upstream/.git" ]]; then
    git clone --filter=blob:none --no-checkout https://github.com/AlphaPrism-dev/emulators.git "$upstream"
    git -C "$upstream" sparse-checkout set emulators/a6000 emulators/qemu-a6400 tools
    git -C "$upstream" checkout --detach "$overlay_commit"
fi
if [[ $(git -C "$upstream" rev-parse HEAD) != "$overlay_commit" ]]; then
    echo "The board checkout at $upstream must be at $overlay_commit." >&2
    exit 1
fi
if [[ ! -d "$A6400_QEMU_DIR" ]]; then
    git clone --depth 1 --branch v11.1.3 https://github.com/qemu/qemu.git "$A6400_QEMU_DIR"
fi
if [[ $(git -C "$A6400_QEMU_DIR" rev-parse HEAD) != "$qemu_commit" ]]; then
    echo "The QEMU source at $A6400_QEMU_DIR must be at $qemu_commit." >&2
    exit 1
fi
bash "$upstream/emulators/a6000/setup-qemu.sh"
cd "$A6400_QEMU_DIR/build"
../configure --target-list=arm-softmmu --without-default-features \
    --enable-tcg --enable-pixman --enable-vnc --enable-fdt=system --disable-werror
ninja qemu-system-arm
./qemu-system-arm -machine help | grep -w sony-a6000
install -m 0755 qemu-system-arm "$cache/bin/qemu-system-arm"
printf 'Built %s\n' "$cache/bin/qemu-system-arm"
