# Boot menu and reboot options

Machboot starts the default operating system directly. Hold **Space** during startup to open the boot menu. The live ISO uses the same behavior.

## Using the menu

Use the arrow keys to select an entry and **Enter** to boot it. Press **e** to edit the selected entry's kernel command line for this boot, **r** to restart, or **p** to power off.

In UEFI mode the menu can also offer other operating systems found on EFI partitions. BIOS mode offers MachOS kernel entries. Run `machboot` inside MachOS to list the entries and their numbers.

## Showing the menu automatically

Run these commands as root to always show the menu and boot the default entry after five seconds:

```sh
machboot show
machboot timeout 5
```

To return to booting directly, with Space available to open the menu:

```sh
machboot hide
```

To change the default entry, use its number from the `machboot` listing:

```sh
machboot default 1
```

These settings persist and take effect on the next boot.

## Countdown behavior

- `timeout 0` means no countdown: an open menu waits for a selection.
- A positive timeout boots the default entry after that many seconds.
- Pressing any key while the menu is counting down stops the countdown for that visit.
- Opening the menu with Space starts it with the countdown stopped, regardless of the configured timeout.
- A hidden menu boots directly unless Space is pressed; its timeout does not delay the normal boot.

For an always-visible menu that waits indefinitely:

```sh
machboot show
machboot timeout 0
```

## Configuration file

The `machboot` command edits `/boot/machboot.conf`. Root can also edit it directly with `edit /boot/machboot.conf`.

The stock configuration is:

```text
timeout 0
default 1
menu hidden

entry MachOS
    kernel /boot/kernel.elf
    initrd /boot/initrd.tar
    cmdline
```

Set `menu shown` to show the menu automatically, or `menu hidden` to open it only with Space. Entry numbers start at 1.

Under UEFI, automatic detection of other operating systems is enabled by default. Use `machboot dualboot off` to disable it, or `machboot dualboot on` to enable it again.

## One-time reboot options

These commands require root. A special boot target also requires the installed EFI partition to be mounted and writable at `/boot/efi`, with the updated Machboot installed.

| Command | Next boot |
| --- | --- |
| `reboot` | Follow the saved boot settings. |
| `reboot --rescue` | Boot MachOS from RAM, with the installed disks unmounted. |
| `reboot --verbose-boot` | Boot MachOS with all kernel messages visible, overriding the saved logging level for this boot. |
| `reboot --uefi` | Ask supported firmware to open its setup or boot-management interface. |

A special request is consumed before it is used. It does not change the saved default entry, menu settings, or kernel command line. Rescue and verbose requests start MachOS even if another operating system is the saved default.

In rescue mode, the shell uses a RAM filesystem so an installed filesystem can be inspected or repaired while unmounted. Changes to the RAM filesystem disappear after reboot. Run `reboot` to return to the saved boot settings.

UEFI setup requests depend on firmware support. `reboot --uefi` is rejected while running from BIOS. Rescue and verbose requests use the same FAT32 ESP file in either mode. If unsupported, Machboot reports that and continues with the normal boot settings.

Show the command's help with either:

```sh
reboot -h
reboot --help
```

Choose only one special target per invocation.

## Installed BIOS loader

Both firmware modes use GPT and the same ext2 root. Partition 3 reserves the
native BIOS bootstrap, while partition 1 holds the EFI application and one-use
requests. A BIOS boot loads its stable bootstrap from sector 34 and then checks
`/usr/lib/machboot/bios.img` on the root filesystem for a compatible, intact
Mach payload. The `machos-boot` package updates that file through the normal
system upgrade transaction. If the file is absent or invalid, the embedded
bootstrap can still boot the kernel. Existing UEFI installations receive the
payload as a package file, but need the native MBR and reserved BIOS partition
before they can boot in BIOS mode. A fresh installation creates both paths.
