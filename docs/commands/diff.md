# diff(1)

## Name

diff - Compare two text files.

## Synopsis

```text
usage: diff A B
```

## Description

Compare text files and print differing lines under @@ headers. The current implementation supports files up to 1000 lines. Exit status 0 means identical, 1 means different.

## Examples

```sh
diff old.txt new.txt
```

## See also

[Command index](index.md), [related guide](../storage.md), [implementation](../../userland/src/bin/diff.mach).
