# gpt(8)

## Name

gpt - Create the MachOS partition layout on a disk.

## Synopsis

```text
usage: gpt [--check] DISK
```

## Description

Replacing a partition table erases the existing layout. Root uses this tool during installation. `--check` validates whether the target can be used without creating the layout. The created layout has a 64 MiB EFI partition, an ext2 root partition of at most 32 GiB, and a reserved MachBoot BIOS boot partition. The protective MBR contains the native BIOS entry code. See the installation guide before using the writing form.

## Examples

```sh
gpt --check /dev/sdb
```

## See also

[Command index](index.md), [related guide](../installation.md), [implementation](../../userland/src/bin/gpt.mach).
