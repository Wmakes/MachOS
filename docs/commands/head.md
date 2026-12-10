# head(1)

## Name

head - Print the first lines or bytes of files or standard input.

## Synopsis

```text
head [-n COUNT | -c COUNT] [-qv] [--] [FILE...]
  -n, --lines  select lines (default 10); -N is also accepted
  -c, --bytes  select bytes
  -q, --quiet  suppress file headers
  -v, --verbose  always print headers
  -            read standard input
```

## Description

Print the first lines or bytes of files or standard input.

## See also

[Command index](index.md), [related guide](../getting-started.md), [implementation](../../userland/src/bin/head.mach).
