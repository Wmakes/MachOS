# gunzip(1)

## Name

gunzip - Decompress gzip data.

## Synopsis

```text
gunzip [-c] [-k] [FILE...]
```

## Description

With filenames, decompression replaces FILE.gz with FILE unless `-k` is used. `-c` writes to standard output and preserves the input. With no filename, read standard input and write standard output.

## Examples

```sh
gunzip -c notes.txt.gz
```

## See also

[Command index](index.md), [related guide](../storage.md), [implementation](../../userland/src/bin/gunzip.mach).
