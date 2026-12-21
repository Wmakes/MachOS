# machboot(8)

## Name

machboot - Manage persistent boot menu settings and installed MachBoot.

## Synopsis

```text
machboot [list | default N | timeout SECONDS | hide | show | dualboot on|off]
machboot cmdline N [TEXT...]
machboot add NAME [KERNEL [INITRD [CMDLINE...]]]
machboot remove N
machboot ensure NAME KERNEL [INITRD]
machboot edit
machboot update
machboot install PARTITION
```

## Description

Settings are stored in /boot/machboot.conf. Changes require root. `hide` selects direct boot with Space available to open the menu; `show` always opens it. A timeout of 0 waits indefinitely in an open menu. `update` copies the EFI application to the installed EFI partition. The BIOS Mach payload is loaded from `/usr/lib/machboot/bios.img` and is managed by the `machos-boot` package. EFI chainloading is available in UEFI mode. `install PARTITION` formats that EFI partition and erases its contents.

## Examples

```sh
machboot
machboot show
machboot timeout 5
```

## See also

[Command index](index.md), [related guide](../boot.md), [implementation](../../userland/src/bin/machboot.mach).
