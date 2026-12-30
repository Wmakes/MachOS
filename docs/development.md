# Building and testing

These commands run on the development host, from the repository root. They are not commands to run inside MachOS.

## Requirements

Use the Mach version required by the project manifests and initialize the pinned dependency checkouts with `tools/deps.sh`. Image assembly and testing use Python 3, QEMU, matching OVMF code/variable images, `sgdisk`, `mke2fs`, `debugfs`, `mformat`, `mcopy`, `xorriso`, and binutils (`readelf`, `objcopy`).

Some selected tests need additional tools: package tests use Minisign, HTTPS fixtures use Python's `cryptography` package, and screenshot checks use Pillow. The native C/C++ toolchain has its own instructions in [libc/PORTING.md](../libc/PORTING.md). The workflow lists the CI environment in [check.yml](../.github/workflows/check.yml).

## Build and boot

```sh
tools/deps.sh
tools/build.sh release
tools/run.sh release
```

`tools/build.sh` compiles the kernel, userland, and Machboot. Image assembly runs `tools/wiki.py` to compile the `docs/` pages. Stock command pages are assigned to the packages that own their commands; the `wiki` package keeps shared guides. Edit the Markdown sources rather than generated files. `tools/run.sh` assembles or refreshes a development disk and boots it in QEMU. `tools/run.sh release --fresh` creates a fresh development disk, discarding changes made inside that image.

The normal development image is `out/release/disk.img` for a release build, or `out/debug/disk.img` for a debug build. Component binaries also have their own output directories.

Firmware paths can be overridden on the host:

```sh
OVMF_CODE=/path/to/OVMF_CODE.fd OVMF_VARS=/path/to/OVMF_VARS.fd tools/run.sh release
```

Use matching code and variable images.

## Live ISO and installed images

```sh
tools/iso.sh out/machos-local.iso
tools/run.sh --boot out/install-target.img
```

The ISO script builds one hybrid release live image with both SeaBIOS and OVMF boot paths. `tools/headless.py --firmware bios --boot IMAGE` runs SeaBIOS; `--media cdrom` or `--media usb` selects optical or USB media. `tools/run.sh --boot IMAGE` boots an existing image without rebuilding its contents. See [installation](installation.md) for a disposable target-disk example.

## Tests

```sh
python3 tools/test.py --host
python3 tools/test.py --host cabundle wiki
python3 tools/test.py -p release machboot-config machboot-config-boots
python3 tools/test.py -p release bios-smp bios-live-cd bios-live-usb bios-live-install bios-installed-boot bios-installed-rescue bios-installed-reboot bios-installed-verbose bios-installed-uefi
python3 tools/test.py -p release
```

Use `--host` for the `deps`, `cabundle`, `wiki` and `scripts` checks. The dependency checks build an isolated checkout. With no names, `--host` runs all four groups.

Named tests run focused scenarios; no names selects the full suite. The runner builds the selected profile, boots QEMU guests, drives their serial consoles, and checks output. Some scenarios require an earlier scenario's disk, so select related setup and follow-up tests together.

Logs and JSON results are saved under `out/headless/`. Test disks are separate from the interactive development disk. Tests that install or repair filesystems use disposable images.

The optional [upstream POSIX suite](posix-testing.md) cross-builds C interface
checks and runs them in a guest through `tools/posix.py`. It has its own
reports and configurable limits.

Documentation-only changes need checks for links, formatting, and command accuracy rather than a full OS test run.

## Debugging tools

- `tools/run.sh --gdb`: boot paused with a GDB stub on port 1234.
- `tools/mount.sh [IMAGE]` mounts the disk and `tools/mount.sh --unmount [IMAGE]` detaches it.
- `tools/put.sh FILE [DEST] [IMAGE]`: copy a file into an offline disk image.
- `tools/headless.py --help`: inspect the serial test driver's options.

Use [CONTRIBUTING.md](../CONTRIBUTING.md) for contribution conventions.
