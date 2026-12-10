# cat(1)

## Name

cat - Copy files or standard input, optionally numbering and displaying line endings.

## Synopsis

```text
usage: cat [-nbsET] [--] [FILE...]
  -n, --number           number all lines
  -b, --number-nonblank  number nonempty lines
  -s, --squeeze-blank    collapse repeated empty lines
  -E, --show-ends        display $ at line endings
  -T, --show-tabs        display tabs as ^I
  -                     read standard input
```

## Description

Copy files or standard input, optionally numbering and displaying line endings.

## See also

[Command index](index.md), [related guide](../getting-started.md), [implementation](../../userland/src/bin/cat.mach).
