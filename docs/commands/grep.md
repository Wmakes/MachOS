# grep(1)

## Name

grep - Select lines using a literal pattern, with optional case folding and prefixes.

## Synopsis

```text
usage: grep [-FivcxnqlHhr] [-e PATTERN] [--] TEXT [FILE...]
  Literal text matching (ASCII case folding).
  -F, --fixed-strings  literal pattern
  -i, --ignore-case    ignore ASCII case
  -v, --invert-match   select nonmatching lines
  -x, --line-regexp    match the whole line
  -c, --count          counts per input
  -n, --line-number    prefix line numbers
  -q, --quiet          exit status only
  -l, --files-with-matches  print matching filenames
  -r, --recursive     descend into directories
  -e, --regexp        add a literal pattern
  -H, --with-filename / -h, --no-filename  filename prefixes
```

## Description

Patterns are literal text, including when supplied through `-e` or the `--regexp` spelling. Do not assume regular-expression syntax. Case-insensitive matching folds ASCII case. Exit status 0 means a match, 1 means no match, and 2 means an error.

## Examples

```sh
grep -n hostname /etc/system.conf
```

## See also

[Command index](index.md), [related guide](../shell.md), [implementation](../../userland/src/bin/grep.mach).
