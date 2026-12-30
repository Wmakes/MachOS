# Installation

MachOS boots through native Legacy BIOS or UEFI on x86-64 systems. Disable Secure Boot when using UEFI. The same ISO works as optical media and when written directly to a USB drive. BIOS boot requires extended INT 13h disk access and a CPU with RDSEED or RDRAND for the kernel’s existing entropy requirement. You need a live ISO and a separate target disk for installation. The installed system can use ATA/IDE disks, AHCI SATA disks, NVMe disks and supported USB storage. IDE and SATA ATAPI optical drives can read data CDs and DVDs.

**`install DISK` replaces the selected disk's partition table and filesystems. It does not preserve existing partitions or create a dual-boot partition layout. Back up the disk and identify it before confirming.**

## Boot live media

Use a MachOS ISO from the [project's releases](https://github.com/Wmakes/MachOS/releases) or build one with `tools/iso.sh`. A live ISO runs from memory; booting it does not install the system. Select the live media in the firmware boot menu, then log in as `root` and set a password if prompted.

### QEMU with a downloaded ISO

On the host, install QEMU and OVMF. Choose unused filenames for the writable disk and firmware variables so these preparation commands do not overwrite an existing VM:

```sh
qemu-img create -f raw machos-target.img 512M
cp /path/to/OVMF_VARS.fd machos-vars.fd
qemu-system-x86_64 -M q35 -cpu max -m 1G \
    -drive if=pflash,format=raw,readonly=on,file=/path/to/OVMF_CODE.fd \
    -drive if=pflash,format=raw,file=machos-vars.fd \
    -drive format=raw,file=machos-target.img \
    -cdrom /path/to/machos-VERSION.iso -boot d
```

Replace the firmware and ISO paths with real paths. Use matching OVMF code and variable images from the same firmware installation. The VM's only writable disk is normally `/dev/sda` in this example; inspect it inside MachOS before selecting an installation target.

After installation, shut down the guest and start it again with the same disk and variables, omitting `-cdrom ... -boot d` to boot the installed system.

### QEMU from a source checkout

For a disposable QEMU installation test from a source checkout:

```sh
# On the host, from the repository root:
tools/run.sh release --disk out/install-target.img
```

`--disk` creates a blank 512 MiB image if the path does not exist and attaches it as an additional disk. The development system normally boots from `/dev/sda`, leaving the new target as `/dev/sdb`; verify the devices inside MachOS rather than assuming this order. See [building and testing](development.md) for host requirements and firmware paths.

## Identify the target

Inside MachOS:

```sh
ls -l /dev
mount
```

Use a whole disk such as `/dev/sdb` or `/dev/nvme0n1`, not a partition such as `/dev/sdb2` or `/dev/nvme0n1p2`. Device names depend on the machine and attached devices. Existing target partitions must be unmounted. The installer checks the target before writing it.

## Install

As root, substituting the verified target disk:

```sh
install /dev/sdb
```

The installer:

1. Asks you to type `yes` before erasing the target.
2. Creates a GPT with a 64 MiB FAT32 EFI system partition (1), an ext2 root partition (2), and a reserved MachBoot BIOS bootstrap partition (3) before the EFI partition. The current root layout uses at most 32 GiB.
3. Installs Machboot and copies the system files onto the new root filesystem.
4. Requires a nonempty password for the installed root account.
5. Offers to create an administrator account with its own password.
6. Unmounts the installed root and synchronizes writes.

Wait for `MachOS is installed on ...` before rebooting. The live-session root password and installed root password are separate: choose the installed password when prompted.

## First installed boot

Restart and select the target disk in the firmware boot menu. Remove or deselect the live media so it does not boot again. Log in using an installed account.

For the QEMU target created above, shut down the development guest and boot the image on the host:

```sh
tools/run.sh --boot out/install-target.img
```

Check the installed system:

```sh
mount
uname -r
config list
```

The root should be mounted from the disk, and its EFI partition should appear at `/boot/efi`. Configure identity, time, and networking using [configuration](configuration.md). See [boot options](boot.md) for menu preferences.

## If installation fails

Keep the full error message and inspect `dmesg`, `mount`, and the target device name. A partially completed installation may have already erased the disk. Correct the cause before starting the installer again; it is not an in-place repair command.

See also: [install](commands/install.md), [storage](storage.md), [accounts](accounts.md), [troubleshooting](troubleshooting.md).
