# reboot(8)

## Name

reboot - Restart normally or request a one-time boot target.

## Synopsis

```text
usage: reboot [--rescue | --verbose-boot | --uefi]
```

## Description

Requires root. `--rescue` requests one RAM boot with installed disks unmounted; `--verbose-boot` requests all kernel messages for one boot; `--uefi` requests a firmware interface when running under UEFI and supported by that firmware. BIOS mode rejects it. Special targets require the installed EFI partition to be writable and the updated loader installed. Use `-h` or `--help` to display help. Select only one special target.

## Examples

```sh
reboot --help
```

## See also

[Command index](index.md), [related guide](../boot.md), [implementation](../../userland/src/bin/reboot.mach).
