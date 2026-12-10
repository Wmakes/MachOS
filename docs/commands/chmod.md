# chmod(1)

## Name

chmod - Change file permissions using octal or symbolic modes.

## Synopsis

```text
usage: chmod MODE FILE...
```

## Description

Use an octal mode such as `644` or `755`, or symbolic changes of the form `[ugoa]*[+-=][rwxst]*`. Separate multiple symbolic changes with commas, for example `u+x,go-w`. Permission to change a file is checked by the system.

## Examples

```sh
chmod u+x script.sh
chmod 600 private.txt
```

## See also

[Command index](index.md), [related guide](../getting-started.md), [implementation](../../userland/src/bin/chmod.mach).
