# basename(1)

## Name

basename - Print path basenames, optionally removing suffixes and using NUL delimiters.

## Synopsis

```text
usage: basename [-az] [-s SUFFIX] [--] PATH...
  -a, --multiple  accept multiple paths
  -s, --suffix    remove suffix; implies -a
  -z, --zero      terminate with NUL
```

## Description

Print path basenames, optionally removing suffixes and using NUL delimiters.

## See also

[Command index](index.md), [related guide](../getting-started.md), [implementation](../../userland/src/bin/basename.mach).
