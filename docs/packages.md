# Packages and updates

`mpm` manages `.mpa` archives, installed package records, and a signed repository. Commands that install, remove, refresh, upgrade, or recover require root; administrators can prefix them with `se`.

## Discover packages

```sh
mpm list
mpm refresh
mpm list --available
mpm search edit
mpm info editors
```

`mpm list` shows installed packages. `refresh` downloads and verifies repository metadata; searches and available-package listings use the verified cache. `info` describes a package and checks recorded installed files when the package is installed. Edited configuration files can therefore appear as changed.

The repository catalogue URL is configured with `mpm.repository` in `/etc/mpm.conf`. The shipped URL is:

```text
https://raw.githubusercontent.com/Wmakes/machos-repository/main/stable.toml
```

## Install and remove

Use a package name shown by the repository:

```sh
mpm install PACKAGE
mpm remove PACKAGE
```

Replace `PACKAGE` with the actual name; an executable name and a package name need not match. Dependency and ownership checks apply. Protected system packages cannot be removed like ordinary optional packages.

A local signed archive needs its companion `.mpa.sig` file:

```sh
mpm info /path/to/package.mpa
mpm install /path/to/package.mpa
```

Trusted public keys live in `/etc/mpm/keys`. Do not replace these files merely to silence a verification failure; they determine who can publish software the system accepts.

`--allow-unsigned` explicitly permits unsigned local archives. It does not make an invalid signature valid. `--force` permits overwriting unowned files; it does not take files away from another package.

## Package documentation

`wiki` reads pages supplied by installed packages. Each stock command package owns the pages for its commands; the `wiki` package owns the shared guides and reader. Optional packages may include a rendered page (`/usr/share/wiki/NAME.txt`), its link list (`NAME.links`), and an index fragment (`/usr/share/wiki/index.d/PACKAGE.tsv`). MPM installs and removes those files with their package, so `wiki NAME` and the topic list follow what is installed.

The optional packages build script renders its Markdown wiki sources into those files. The stock groups still contain several commands; their separate wiki indexes let a command move into a smaller package without changing the wiki reader or shared index. When an optional package gains or changes documentation, bump its package version before publishing a new archive.

## Stock package groups

Each stock package has a wiki topic that describes its contents. The groups are [machos-base](packages/machos-base.md), [machos-kernel](packages/machos-kernel.md), [machos-firmware](packages/machos-firmware.md), [machos-boot](packages/machos-boot.md), [coreutils](packages/coreutils.md), [netutils](packages/netutils.md), [diskutils](packages/diskutils.md), [sysutils](packages/sysutils.md), [accounts](accounts.md), [editors](packages/editors.md), [installer](packages/installer.md), and [wiki](commands/wiki.md).

## Update the system

```sh
mpm refresh
mpm upgrade
```

For a system update, MPM installs the protected system packages together and updates the installed EFI loader. Follow the completion message and reboot into the new kernel. The running kernel's version, reported by `uname -r`, changes only after reboot.

## Configuration files

Local configuration changes are retained during package updates. An updated packaged version can be written alongside the existing file with the `.mpm-new` suffix. Compare and merge it with `edit` before removing the extra file.

Removal normally preserves locally changed configuration. `mpm remove --purge PACKAGE` requests removal of the package's configuration as well.

## Interrupted transactions

If MPM reports an interrupted transaction or incomplete rollback, keep `/var/lib/mpm/transaction` intact and run:

```sh
mpm recover
```

Read its result before retrying an upgrade. Recovery can need the installed EFI partition. Do not delete the journal or transaction directory to clear a lock.

Archive and unpacked-size bounds are configured with `mpm.max_archive_mb` and `mpm.max_unpacked_mb`; see [configuration](configuration.md).

See also: [mpm](commands/mpm.md), [networking](networking.md), [troubleshooting](troubleshooting.md).
