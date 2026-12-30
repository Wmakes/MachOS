#!/bin/sh
# build the kernel and the userland, then make or update the dev disk
# out/<profile>/disk.img. it has the same layout `install` writes:
#   GPT, partition 1 = EFI system partition (FAT32, 64 MiB: only machboot; it
#                      reads its config, the kernel and the initrd from /boot)
#        partition 2 = MachOS root (ext2, 4 KiB blocks: root/ plus /bin)
# an existing disk is updated in place (EFI files replaced, /bin and /boot
# refreshed) so files created inside MachOS survive rebuilds; --fresh starts
# over. the initrd in /boot provides the RAM root for one-time rescue boots
# usage: tools/mkimage.sh [debug|release] [--fresh] [--rescue]   prints the image path
#   --rescue  request one boot from RAM with disks unmounted
set -eu
cd "$(dirname "$0")/.."

PROFILE=debug
FRESH=0
RESCUE=0
for a in "$@"; do
    case "$a" in
        debug|release) PROFILE="$a" ;;
        --fresh) FRESH=1 ;;
        --rescue) RESCUE=1 ;;
        *) echo "mkimage.sh: unknown argument $a" >&2; exit 2 ;;
    esac
done
OUT="out/$PROFILE"
KERNEL="kernel/out/kernel/$PROFILE/kernel.elf"
BIN="userland/out/machos/$PROFILE/bin"

# MachOS root partition type; kernel/src/fs/gpt.mach and the gpt tool agree
ROOT_TYPE=A9056588-C0B9-470F-AC01-A8528DCA9461
DISK_MB=256
ESP_START=2048      # sectors
ESP_SECTORS=131072  # 64 MiB
ROOT_START=133120
ROOT_MB=190

mkdir -p "$OUT"

# tests compile once per profile, but still assemble each requested disk afresh
if [ "${MACHOS_PREBUILT_PROFILE:-}" != "$PROFILE" ]; then
    tools/build.sh "$PROFILE" >&2
fi
MACHBOOT=machboot/out/uefi/release/BOOTX64.EFI
BIOS=machboot/out/bios/release/machboot-bios.img
[ -f "$KERNEL" ] && [ -d "$BIN" ] && [ -f "$MACHBOOT" ] && [ -f "$BIOS" ] || {
    echo "mkimage.sh: missing prebuilt artifacts; run tools/build.sh $PROFILE" >&2
    exit 1
}

# the root tree: root/ as is, every program in /bin, and what `install`
# puts on a new disk's EFI partition in /boot
ROOTFS="$OUT/rootfs"
rm -rf "$ROOTFS"
mkdir -p "$ROOTFS/bin" "$ROOTFS/boot" "$ROOTFS/boot/efi"
cp -r root/. "$ROOTFS/"
python3 tools/wiki.py --stock packages/stock.toml --output "$ROOTFS/usr/share/wiki"
cp "$BIN/"* "$ROOTFS/bin/"
cp "$KERNEL" "$ROOTFS/boot/kernel.elf"
cp "$MACHBOOT" "$ROOTFS/boot/BOOTX64.EFI"
mkdir -p "$ROOTFS/usr/lib/machboot"
cp "$BIOS" "$ROOTFS/usr/lib/machboot/bios.img"
chmod 0644 "$ROOTFS/usr/lib/machboot/bios.img"
# modes as MachOS should see them (tar and mke2fs -d keep them)
mkdir -p "$ROOTFS/root" "$ROOTFS/home"
chmod 0755 "$ROOTFS" "$ROOTFS/bin" "$ROOTFS/boot" "$ROOTFS/etc" "$ROOTFS/home"
chmod 0700 "$ROOTFS/root"
find "$ROOTFS/etc" -type d -exec chmod 0755 {} +
find "$ROOTFS/etc" -type f -exec chmod 0644 {} +
chmod 0644 "$ROOTFS/boot/"*.*
chmod 0755 "$ROOTFS/boot/efi"
chmod 0600 "$ROOTFS/etc/shadow"
chmod 0755 "$ROOTFS/bin/"*
chmod 4755 "$ROOTFS/bin/su" "$ROOTFS/bin/passwd" "$ROOTFS/bin/se"
VERSION=$(sed -n 's/^version = "\(.*\)"/\1/p' kernel/mach.toml | head -1)
python3 tools/mpm.py stock --root "$ROOTFS" --version "$VERSION" --output "$OUT/packages"
tar --format=ustar --sort=name --owner=0 --group=0 --numeric-owner --mtime=@0 -cf "$OUT/initrd.tar" -C "$ROOTFS" .
# the disk root also carries the initrd, for `install` to give new disks a
# RAM root (the initrd itself cannot contain itself)
cp "$OUT/initrd.tar" "$ROOTFS/boot/initrd.tar"
# The rescue snapshot cannot contain its own digest. Final disk records and
# package archives also own the completed initrd; the live snapshot owns kernel only.
python3 tools/mpm.py stock --root "$ROOTFS" --version "$VERSION" --output "$OUT/packages"

# mke2fs -d and debugfs write keep the host's user ids: give these paths
# (newline-separated, absolute inside the filesystem) to root
owned_by_root() {
    CMDS="$OUT/owner.cmds"
    echo "$2" | while read -r p; do
        [ -n "$p" ] || continue
        echo "sif \"$p\" uid 0"
        echo "sif \"$p\" gid 0"
    done > "$CMDS"
    echo 'sif / uid 0' >> "$CMDS"
    echo 'sif / gid 0' >> "$CMDS"
    debugfs -w -f "$CMDS" "$1" >/dev/null 2>&1
    rm -f "$CMDS"
}

# Test guests have disposable disks separate from the interactive dev image.
IMG="${MACHOS_IMAGE_ROOT:-out}/$PROFILE/disk.img"
mkdir -p "$(dirname "$IMG")"
ROOTIMG="$OUT/root.img"
if [ "$FRESH" = 1 ] || [ ! -f "$IMG" ] || ! sgdisk -p "$IMG" 2>/dev/null | grep -q 'MachOS root' \
   || ! sgdisk -i 2 "$IMG" 2>/dev/null | grep -q "First sector: $ROOT_START "; then
    rm -f "$IMG" "$ROOTIMG"
    dd if=/dev/zero of="$IMG" bs=1M count="$DISK_MB" 2>/dev/null
    sgdisk -a 1 -n "1:$ESP_START:+$((ESP_SECTORS / 2048))M" -t 1:ef00 -c 1:"EFI system" \
           -n "2:$ROOT_START:+${ROOT_MB}M" -t "2:$ROOT_TYPE" -c 2:"MachOS root" \
           -n 3:34:2047 -t 3:ef02 -c 3:"MachBoot BIOS" "$IMG" >/dev/null
    mke2fs -q -t ext2 -b 4096 -I 128 -O ^dir_index,^resize_inode,^ext_attr -L machos \
           -d "$ROOTFS" "$ROOTIMG" "${ROOT_MB}M" >&2
    owned_by_root "$ROOTIMG" "$(cd "$ROOTFS" && find . -mindepth 1 | sed 's|^\.||')"
    dd if="$ROOTIMG" of="$IMG" bs=512 seek="$ROOT_START" conv=notrunc 2>/dev/null
    rm -f "$ROOTIMG"
else
    # refresh /bin and /boot inside the existing root partition
    dd if="$IMG" of="$ROOTIMG" bs=512 skip="$ROOT_START" count="$((ROOT_MB * 2048))" 2>/dev/null
    CMDS="$OUT/debugfs.cmds"
    : > "$CMDS"
    # (only when missing: debugfs's mkdir of an existing directory leaves the
    # bitmaps inconsistent)
    if debugfs -R "stat /boot" "$ROOTIMG" 2>&1 | grep -q "File not found"; then
        echo "mkdir /boot" >> "$CMDS"
    fi
    # machboot.conf is the system's own setting (`machboot` changes it): only
    # written when the disk has none
    KEEP_CONF=0
    if ! debugfs -R "stat /boot/machboot.conf" "$ROOTIMG" 2>&1 | grep -q "File not found"; then
        KEEP_CONF=1
    fi
    # Add resolver defaults to older dev images without replacing local policy.
    for n in hosts services system.conf time.conf login.conf network.conf se.conf sh.conf wget.conf mpm.conf; do
        case "$n" in *.conf) if ! debugfs -R "stat /etc/machos.conf" "$ROOTIMG" 2>&1 | grep -q "File not found"; then continue; fi ;; esac
        if debugfs -R "stat /etc/$n" "$ROOTIMG" 2>&1 | grep -q "File not found"; then
            echo "write $ROOTFS/etc/$n /etc/$n" >> "$CMDS"
        fi
    done
    # Development image refreshes also refresh stock ownership and bootstrap files.
    # Preserve third-party records and existing trust keys.
    for d in /var /var/lib /var/lib/mpm /var/lib/mpm/packages /var/lib/mpm/configs /etc/mpm /etc/mpm/keys; do
        if debugfs -R "stat $d" "$ROOTIMG" 2>&1 | grep -q "File not found"; then
            echo "mkdir $d" >> "$CMDS"
        fi
    done
    for f in "$ROOTFS/var/lib/mpm/packages/"*.toml "$ROOTFS/etc/mpm/os-version"; do
        rel=${f#"$ROOTFS"}
        echo "rm $rel" >> "$CMDS"
        echo "write $f $rel" >> "$CMDS"
    done
    if debugfs -R "stat /etc/mpm/keys/machos.pub" "$ROOTIMG" 2>&1 | grep -q "File not found"; then
        echo "write $ROOTFS/etc/mpm/keys/machos.pub /etc/mpm/keys/machos.pub" >> "$CMDS"
    fi
    if ! debugfs -R "stat /bin/update" "$ROOTIMG" 2>&1 | grep -q "File not found"; then
        echo "rm /bin/update" >> "$CMDS"
    fi
    # Keep files and notices in sync with the refreshed stock package records.
    STOCK_DIRS=$(cd "$ROOTFS" && find usr/lib/firmware usr/share/wiki usr/share/licenses -type d)
    for d in etc/ssl etc/ssl/certs usr usr/lib usr/lib/machboot usr/share $STOCK_DIRS; do
        if debugfs -R "stat /$d" "$ROOTIMG" 2>&1 | grep -q "File not found"; then
            echo "mkdir /$d" >> "$CMDS"
        fi
    done
    for d in bin boot etc/ssl/certs usr/lib/machboot $STOCK_DIRS; do
        for f in "$ROOTFS/$d"/*; do
            [ -f "$f" ] || continue
            n=$(basename "$f")
            if [ "$d/$n" = boot/machboot.conf ] && [ "$KEEP_CONF" = 1 ]; then continue; fi
            echo "rm /$d/$n" >> "$CMDS"
            echo "write $f /$d/$n" >> "$CMDS"
        done
    done
    debugfs -w -f "$CMDS" "$ROOTIMG" >/dev/null 2>&1
    owned_by_root "$ROOTIMG" "$(cd "$ROOTFS" && find bin boot etc/ssl etc/mpm var/lib/mpm usr/lib/machboot usr/lib/firmware usr/share/wiki usr/share/licenses -mindepth 1 | sed 's|^|/|')"
    dd if="$ROOTIMG" of="$IMG" bs=512 seek="$ROOT_START" conv=notrunc 2>/dev/null
    rm -f "$ROOTIMG" "$CMDS"
fi

# Reserve the bootstrap region on old development disks too; the root and
# EFI partition indices remain the same. Write only the MBR code, preserving
# the protective partition table and disk signature.
if ! sgdisk -i 3 "$IMG" 2>/dev/null | grep -q 'First sector: 34 '; then
    sgdisk -a 1 -n 3:34:2047 -t 3:ef02 -c 3:"MachBoot BIOS" "$IMG" >/dev/null
fi
dd if="$BIOS" of="$IMG" bs=1 count=440 conv=notrunc status=none
dd if="$BIOS" of="$IMG" bs=512 skip=1 seek=34 conv=notrunc status=none

# the EFI partition is always rebuilt
ESP="$OUT/esp.img"
rm -f "$ESP"
dd if=/dev/zero of="$ESP" bs=512 count="$ESP_SECTORS" 2>/dev/null
mformat -i "$ESP" -F -c 1 ::
mmd   -i "$ESP" ::/EFI ::/EFI/BOOT
mcopy -i "$ESP" "$MACHBOOT" ::/EFI/BOOT/BOOTX64.EFI
if [ "$RESCUE" = 1 ]; then
    printf 'machboot-next 1 rescue\n' > "$OUT/boot-request"
    mcopy -i "$ESP" "$OUT/boot-request" ::/EFI/BOOT/MACHNEXT
    rm -f "$OUT/boot-request"
fi
dd if="$ESP" of="$IMG" bs=512 seek="$ESP_START" conv=notrunc 2>/dev/null
rm -f "$ESP"
echo "$IMG"
