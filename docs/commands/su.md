# su(1)

## Name

su - Start a shell as another account.

## Synopsis

```text
su [USER]
```

## Description

Start the target account's shell; root is the default target. Non-root callers authenticate with the target password. Root does not need the target password. Use exit to return to the previous shell.

## Examples

```sh
su alice
```

## See also

[Command index](index.md), [related guide](../accounts.md), [implementation](../../userland/src/bin/su.mach).
