# fsck(8)

## Name

fsck - Check or repair an ext2 filesystem.

## Synopsis

```text
usage: fsck [-y] PART
```

## Description

Check an ext2 partition. `-y` writes repairs and requires an unmounted filesystem. Verify the partition before repairing it. Use a live ISO or `reboot --rescue` to work on an installed root filesystem. Exit statuses: 0 clean, 1 corrected errors, 4 remaining errors, 8 operational error.

## Examples

```sh
fsck /dev/sdb2
```

## See also

[Command index](index.md), [related guide](../storage.md), [implementation](../../userland/src/bin/fsck.mach).
