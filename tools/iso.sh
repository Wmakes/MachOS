#!/bin/sh
# make the hybrid live ISO: MachBoot and a FAT image with the kernel and the
# initrd as the ISO's EFI boot image. it boots on its own from a CD, a USB
# stick (dd it there) or Ventoy, runs MachOS from memory, and can `install`
# it onto a disk
# usage: tools/iso.sh [OUT.iso]   (default out/machos.iso)
set -eu
cd "$(dirname "$0")/.."
ISO="${1:-out/machos.iso}"
tools/mkimage.sh release >/dev/null
MACHBOOT=machboot/out/uefi/release/BOOTX64.EFI
T=out/iso
rm -rf "$T"
mkdir -p "$T"
cat > out/live.conf <<CONF
# the live ISO's menu
timeout 0
default 1
menu hidden

entry MachOS live
    help    runs from memory: nothing on the disks is touched
    kernel  /boot/kernel.elf
    initrd  /boot/initrd.tar
    cmdline live

CONF
# the EFI boot image: big enough for everything, rounded up
SIZE=$(( ( $(stat -c %s kernel/out/kernel/release/kernel.elf) + $(stat -c %s out/release/initrd.tar) + $(stat -c %s "$MACHBOOT") ) / 1048576 + 4 ))
dd if=/dev/zero of="$T/efiboot.img" bs=1M count="$SIZE" status=none
mformat -i "$T/efiboot.img" ::
mmd   -i "$T/efiboot.img" ::/EFI ::/EFI/BOOT ::/boot
mcopy -i "$T/efiboot.img" "$MACHBOOT" ::/EFI/BOOT/BOOTX64.EFI
mcopy -i "$T/efiboot.img" out/live.conf ::/boot/machboot.conf
mcopy -i "$T/efiboot.img" kernel/out/kernel/release/kernel.elf ::/boot/kernel.elf
mcopy -i "$T/efiboot.img" out/release/initrd.tar ::/boot/initrd.tar
# BIOS reads the ISO9660 tree directly, and UEFI reads the FAT boot image.
BIOS=machboot/out/bios/release
mkdir -p "$T/boot"
cp out/live.conf "$T/boot/machboot.conf"
cp kernel/out/kernel/release/kernel.elf "$T/boot/kernel.elf"
cp out/release/initrd.tar "$T/boot/initrd.tar"
cp "$BIOS/biosboot.img" "$T/biosboot.img"
xorriso -as mkisofs -R -J -V MACHOS -iso-level 3 \
    -b biosboot.img -no-emul-boot -boot-load-size 4 -boot-info-table \
    -eltorito-alt-boot -e efiboot.img -no-emul-boot \
    -efi-boot-part --efi-boot-image --protective-msdos-label \
    -o "$ISO" "$T" >/dev/null 2>&1
# The USB MBR reads the same BIOS payload, in 512-byte sectors. The optical
# image's first 2048 bytes are its own El Torito entry sector.
LBA=$(xorriso -indev "$ISO" -report_el_torito plain 2>/dev/null | awk '/El Torito boot img.*BIOS/ {print $NF; exit}')
test -n "$LBA"
python3 - machboot/out/bios/release/mbr.bin "$T/usb-mbr.bin" "$(( (LBA + 1) * 4 ))" <<'PY'
import pathlib, struct, sys
code = bytearray(pathlib.Path(sys.argv[1]).read_bytes())
struct.pack_into('<IB', code, 3, int(sys.argv[3]), 1)
pathlib.Path(sys.argv[2]).write_bytes(code)
PY
dd if="$T/usb-mbr.bin" of="$ISO" bs=1 conv=notrunc status=none
rm -rf "$T" out/live.conf
echo "$ISO"
