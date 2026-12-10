# xargs(1)

## Name

xargs - Run a command with words read from standard input.

## Synopsis

```text
usage: xargs COMMAND [ARGS...]
```

## Description

Read whitespace-separated words from standard input and append them to the command arguments. Do not assume support for GNU xargs options or safe transport of arbitrary filenames containing whitespace.

## Examples

```sh
seq 1 3 | xargs echo
```

## See also

[Command index](index.md), [related guide](../shell.md), [implementation](../../userland/src/bin/xargs.mach).
