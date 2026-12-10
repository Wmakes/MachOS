# adduser(8)

## Name

adduser - Create an account, home directory, and matching group.

## Synopsis

```text
usage: adduser [--admin|--optional-admin] [-R DIR] [NAME]
  A nonempty password is required. Root only.
```

## Description

Root only. `--admin` adds the account to the administrator group. `--optional-admin` prompts whether to create an administrator and can also prompt for the name. `-R DIR` creates the account in a system rooted at DIR, as used by the installer. A nonempty password and matching confirmation are required.

## Examples

```sh
adduser alice
adduser --admin operator
```

## See also

[Command index](index.md), [related guide](../accounts.md), [implementation](../../userland/src/bin/adduser.mach).
