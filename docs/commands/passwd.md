# passwd(1)

## Name

passwd - Change an account password.

## Synopsis

```text
passwd [-R DIR] [USER]
```

## Description

Users change their own password after supplying the current one; root can change another account. `-R DIR USER` sets a password in an offline installed system rooted at DIR and requires root. Empty new passwords are refused.

## Examples

```sh
passwd
```

## See also

[Command index](index.md), [related guide](../accounts.md), [implementation](../../userland/src/bin/passwd.mach).
