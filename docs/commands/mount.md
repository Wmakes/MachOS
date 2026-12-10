# mount(8)

## Name

mount - Mount a filesystem or list current mounts.

## Synopsis

```text
usage: mount [DEV DIR]
```

## Description

Without arguments, list mounted filesystems. With DEV and DIR, mount a recognized ext2, FAT16/32, or exFAT filesystem at an existing directory. Mounting requires root. It does not format the device.

## Examples

```sh
mount
mount /dev/sdb1 /mnt/usb
```

## See also

[Command index](index.md), [related guide](../storage.md), [implementation](../../userland/src/bin/mount.mach).
