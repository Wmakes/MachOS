#!/bin/sh
# build MachOS, update the dev disk out/<profile>/disk.img, boot it under OVMF
# Arch: sudo pacman -S qemu-system-x86 edk2-ovmf mtools gptfdisk e2fsprogs
# usage: tools/run.sh [release] [--fresh] [--disk FILE]... [--gdb] [extra qemu args...]
#        tools/run.sh --boot IMAGE [--gdb] [extra qemu args...]
#   --fresh      start from a new, empty dev disk
#   --boot       boot an existing image or unmounted disk without rebuilding
#   --gdb        pause at startup with a GDB stub on port 1234
#   --disk FILE  attach FILE as one more disk (/dev/sdb, ...), making a blank
#                512 MiB one if it does not exist: `install /dev/sdb` inside
#                MachOS, then boot it with tools/run.sh --boot FILE
set -eu
cd "$(dirname "$0")/.."

PROFILE=debug
FRESH=""
DISKS=""
IMG=""
GDB=""
while [ $# -gt 0 ]; do
    case "$1" in
        release) PROFILE=release; shift ;;
        --fresh) FRESH=--fresh; shift ;;
        --gdb) GDB=yes; shift ;;
        --boot)
            [ $# -ge 2 ] && [ -n "$2" ] || { echo "run.sh: --boot needs an image or disk" >&2; exit 2; }
            IMG="$2"
            shift 2 ;;
        --disk)
            [ $# -ge 2 ] || { echo "run.sh: --disk needs a file" >&2; exit 2; }
            [ -e "$2" ] || truncate -s 512M "$2"
            DISKS="$DISKS -drive format=raw,file=$2"
            shift 2 ;;
        *) break ;;
    esac
done

OVMF_CODE="${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}"
OVMF_VARS="${OVMF_VARS:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}"
for f in "$OVMF_CODE" "$OVMF_VARS"; do
    [ -f "$f" ] || { echo "run.sh: missing $f" >&2; exit 1; }
done

if [ -n "$IMG" ]; then
    [ -z "$FRESH" ] || { echo "run.sh: --fresh cannot be used with --boot" >&2; exit 2; }
    [ -e "$IMG" ] || { echo "run.sh: $IMG does not exist" >&2; exit 1; }
    if [ ! -r "$IMG" ] || [ ! -w "$IMG" ]; then
        echo "run.sh: no read/write access to $IMG" >&2
        exit 1
    fi
    if [ -b "$IMG" ] && grep -q "^$IMG" /proc/mounts; then
        echo "run.sh: $IMG is mounted on the host; unmount it first" >&2
        exit 1
    fi
    if ! sgdisk -p "$IMG" 2>/dev/null | grep -q 'MachOS root'; then
        echo "run.sh: warning: no MachOS root partition on $IMG" >&2
    fi
    mkdir -p out
    VARS="out/boot-vars.fd"
else
    IMG="$(tools/mkimage.sh "$PROFILE" $FRESH)"
    VARS="out/$PROFILE/vars.fd"
fi

# OVMF keeps its NVRAM (boot entries etc.) in a writable copy of the vars file
[ -f "$VARS" ] || cp "$OVMF_VARS" "$VARS"
if [ -n "$GDB" ]; then
    set -- -s -S "$@"
fi

# shellcheck disable=SC2086 # DISKS is a list of qemu arguments
exec qemu-system-x86_64 -M q35 -cpu max -m 1G -smp 4 \
    -drive if=pflash,format=raw,readonly=on,file="$OVMF_CODE" \
    -drive if=pflash,format=raw,file="$VARS" \
    -drive format=raw,file="$IMG" $DISKS \
    -serial stdio "$@"
