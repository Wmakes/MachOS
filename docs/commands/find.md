# find(1)

## Name

find - find [PATH...] [EXPRESSION]: walk paths and select matching entries.

## Synopsis

```text
usage: find [PATH...] [-name PATTERN] [-iname PATTERN] [-path PATTERN] [-type f|d] [-mindepth N] [-maxdepth N]
  -name, -iname  match the entry name (* and ?; -iname folds ASCII case)
  -path, -ipath  match the entire path
  -type           select files or directories
  -mindepth, -maxdepth  limit levels below each starting path
  -print          print matches (the default)
```

## Description

Walk paths and select entries. Name and path patterns support * and ?; quote patterns so the command receives them intact. `-iname` and `-ipath` fold ASCII case. Printing matching paths is the default action.

## Examples

```sh
find /etc -name '*.conf'
```

## See also

[Command index](index.md), [related guide](../storage.md), [implementation](../../userland/src/bin/find.mach).
