# install(8)

## Name

install - Install MachOS onto a whole disk.

## Synopsis

```text
install DISK
```

## Description

Root only. Replace the selected disk's partition table and filesystems, install the system and EFI loader, require a root password, and optionally create an administrator. The installer asks for confirmation before erasing the target. It does not preserve existing partitions.

Use a verified whole disk such as `/dev/sdb` or `/dev/nvme0n1`, with its existing partitions unmounted. See the full installation guide before running it. Calling install without a target only prints usage.

## See also

[Installation](../installation.md), [accounts](../accounts.md), [command index](index.md), [implementation](../../root/bin/install).
