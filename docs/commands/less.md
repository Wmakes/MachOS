# less(1)

## Name

less - Read text one screen at a time.

## Synopsis

```text
less [FILE]
```

## Description

Space, f, or Page Down advances a page; b or Page Up moves back. Enter, j, and Down advance a line; k and Up move back. g or Home goes to the top, G or End to the bottom. `/TEXT` searches, n repeats, and q quits. When output is not a terminal, input is copied through.

## Examples

```sh
less /etc/motd
```

## See also

[Command index](index.md), [related guide](../getting-started.md), [implementation](../../userland/src/bin/less.mach).
