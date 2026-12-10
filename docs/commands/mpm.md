# mpm(8)

## Name

mpm - Manage packages and signed repository updates.

## Synopsis

```text
mpm install [--allow-unsigned] [--force] NAME|FILE.mpa...
mpm remove [--purge] NAME...
mpm refresh
mpm search [TEXT]
mpm upgrade
mpm list [--available]
mpm info NAME|FILE.mpa
mpm recover
```

## Description

Mutation and recovery require root. Repository metadata and package signatures are verified before installation. Local archives use a companion FILE.mpa.sig and trusted keys under /etc/mpm/keys. `--force` allows replacing unowned files; `--allow-unsigned` explicitly permits unsigned local archives. `--purge` requests configuration removal. See the package guide before recovering an interrupted transaction.

## Examples

```sh
mpm list
mpm refresh
mpm list --available
mpm upgrade
```

## See also

[Command index](index.md), [related guide](../packages.md), [implementation](../../userland/src/bin/mpm.mach).
