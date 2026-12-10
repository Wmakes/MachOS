# mkext2(8)

## Name

mkext2 - Create an ext2 filesystem on a partition.

## Synopsis

```text
usage: mkext2 PART
```

## Description

Formatting replaces filesystem contents. Pass a partition device, not a mounted directory. The current formatter creates ext2 with 4 KiB blocks and 128-byte inodes. The installer coordinates formatting for a new MachOS system.

## See also

[Command index](index.md), [related guide](../installation.md), [implementation](../../userland/src/bin/mkext2.mach).
