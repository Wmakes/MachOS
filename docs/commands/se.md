# se(1)

## Name

se - Run a command as root after administrator authentication.

## Synopsis

```text
se: superuser exec
usage: se [-k | -v | COMMAND [ARG...]]
  -k forget authentication; -v authenticate without running a command
```

## Description

Requires installation as a set-user-id root program. Members of admin authenticate with their own password. `-v` authenticates without running a command; `-k` forgets cached authentication. The command starts with a controlled root environment. The configured authentication lifetime is at most 300 seconds.

## Examples

```sh
se config list
se -k
```

## See also

[Command index](index.md), [related guide](../accounts.md), [implementation](../../userland/src/bin/se.mach).
