# tail(1)

## Name

tail - Print the last lines or bytes of files or standard input.

## Synopsis

```text
tail [-n COUNT | -c COUNT] [-qv] [--] [FILE...]
  -n, --lines  select lines (default 10); -N is also accepted
  -c, --bytes  select bytes (up to 4 MiB)
  -q, --quiet  suppress file headers
  -v, --verbose  always print headers
  -            read standard input
```

## Description

Print the last lines or bytes of files or standard input.

## See also

[Command index](index.md), [related guide](../getting-started.md), [implementation](../../userland/src/bin/tail.mach).
