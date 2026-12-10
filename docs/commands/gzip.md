# gzip(1)

## Name

gzip - Compress data in gzip format.

## Synopsis

```text
gzip [-d] [-c] [-k] [FILE...]
```

## Description

With filenames, compression replaces each original with FILE.gz unless `-k` is used. `-c` writes to standard output and preserves the original. With no filename, read standard input and write standard output. `-d` decompresses.

## Examples

```sh
gzip -k notes.txt
gzip -c notes.txt > notes.txt.gz
```

## See also

[Command index](index.md), [related guide](../storage.md), [implementation](../../userland/src/bin/gzip.mach).
