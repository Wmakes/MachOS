# umount(8)

## Name

umount - Unmount a filesystem and flush its pending writes.

## Synopsis

```text
usage: umount DIR|DEV
```

## Description

Unmount by mount directory or device after flushing writes. Requires root. Close programs using the filesystem and leave directories within it before unmounting.

## Examples

```sh
umount /mnt/usb
```

## See also

[Command index](index.md), [related guide](../storage.md), [implementation](../../userland/src/bin/umount.mach).
