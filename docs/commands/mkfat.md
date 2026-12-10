# mkfat(8)

## Name

mkfat - Create a FAT32 filesystem and optionally copy files into it.

## Synopsis

```text
usage: mkfat PART [SRC:DEST ...]
```

## Description

Formatting replaces filesystem contents. Optional SRC:DEST pairs copy files into the new FAT32 filesystem; prefix a source with ? to copy it only if present. Directories along the destination path are created as needed. Use a verified unmounted target.

## See also

[Command index](index.md), [related guide](../installation.md), [implementation](../../userland/src/bin/mkfat.mach).
