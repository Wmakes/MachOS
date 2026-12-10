# login(1)

## Name

login - Authenticate an account and start its login shell.

## Synopsis

```text
login [-f USER]
```

## Description

Normally started by init for each enabled terminal. The selected account must authenticate; an account without a password must first set one. `-f USER` is root-only and is used for configured autologin.

## See also

[Command index](index.md), [related guide](../accounts.md), [implementation](../../userland/src/bin/login.mach).
