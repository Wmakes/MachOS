# Files and storage

## Files, directories, and permissions

```sh
pwd
ls -lah
mkdir -p work/notes
cp notes.txt work/notes/
mv old-name.txt new-name.txt
stat notes.txt
chmod u+x script.sh
```

Root can change ownership with `chown USER[:GROUP] FILE...`. `rm` removes files; `rm -r` removes a directory and its contents. `cp -r` copies directory trees. See the [command reference](commands/index.md) for each command's supported flags.

## Device names and mount points

ATA/IDE, SATA and USB disks appear under `/dev/sda`, `/dev/sdb`, and so on. NVMe disks appear as `/dev/nvme0n1`. Optical CD/DVD drives use `/dev/sr0`, `/dev/sr1`, and so on. Partitions append a number, with `p` before the number for NVMe:

```sh
partname /dev/sda 2
partname /dev/nvme0n1 2
```

These print `/dev/sda2` and `/dev/nvme0n1p2` respectively. A disk and its partitions are different devices.

MachOS's installed root is ext2. Mounting also supports FAT16/32, exFAT and read-only ISO9660, detected from the device contents. ISO9660 uses Rock Ridge names and symbolic links when present, or Joliet Unicode names. The installed EFI system partition is mounted at `/boot/efi`.

## Mount removable storage

As root, after identifying the correct partition:

```sh
mkdir -p /mnt/usb
mount /dev/sdb1 /mnt/usb
ls /mnt/usb
mount
umount /mnt/usb
```

`mount` without arguments lists current mounts. `umount` accepts a mount directory or device and flushes pending writes. Leave the mounted directory and close programs using it before unmounting. Use `sync` to flush writes without unmounting; use `shutdown` for a clean power-off.

`df -h` shows filesystem capacity. `du -sh PATH` reports apparent file sizes, which can differ from allocated disk space.

## Optical discs

Insert a data CD or DVD into an IDE or SATA ATAPI drive, then mount it:

```sh
mkdir -p /mnt/cdrom
mount /dev/sr0 /mnt/cdrom
ls /mnt/cdrom
umount /mnt/cdrom
```

Optical media is read-only. Unmount a disc before ejecting or changing it.
The driver detects a disc inserted after boot when it is opened or mounted.
The ISO9660 driver supports long names, Unicode names and Rock Ridge symbolic
links. Multisession, interleaved, multi-extent files, UDF and disc burning are
outside the current support.

## Archives and compression

```sh
tar -cf notes.tar notes
tar -tf notes.tar
gzip -k notes.tar
gunzip -c notes.tar.gz | tar -tf -
```

`tar` creates, lists, and extracts ustar archives. Extract with `tar -xf ARCHIVE` in the intended destination directory. `gzip` and `gunzip` replace their input files by default; `-k` keeps inputs and `-c` writes to standard output.

## Filesystem checks

`fsck PART` checks an ext2 filesystem. `fsck -y PART` repairs it and requires the filesystem to be unmounted. Repair writes to the selected partition, so verify its identity first. For the installed root, use a live ISO or the one-time `reboot --rescue` mode; see [boot options](boot.md).

Exit statuses are 0 for clean, 1 for corrected errors, 4 for remaining errors, and 8 for an operational error.

## Formatting and partitioning

`gpt`, `mkext2`, and `mkfat` replace partition tables or filesystem contents. They are separate from mounting and are not needed to read an existing USB filesystem. The [installer](installation.md) coordinates these tools when creating a MachOS installation.

See also: [mount](commands/mount.md), [umount](commands/umount.md), [fsck](commands/fsck.md), [gpt](commands/gpt.md).
