# dmesg(1)

## Name

dmesg - Read or follow the kernel log.

## Synopsis

```text
usage: dmesg [-t] [-x] [-r] [-l LEVEL] [-w] [-c|-C]
```

## Description

Read the kernel log. `-t` omits timestamps, `-x` displays levels, `-r` prints raw records, `-l LEVEL` selects a severity threshold, and `-w` follows new messages. `-c` prints then clears; `-C` only clears. Clearing requires root.

## Examples

```sh
dmesg -t
dmesg -w
```

## See also

[Command index](index.md), [related guide](../troubleshooting.md), [implementation](../../userland/src/bin/dmesg.mach).
