# sh(1)

## Name

sh - Interpret commands and shell scripts.

## Synopsis

```text
sh [FILE]
sh -c 'COMMANDS'
```

## Description

The interactive shell provides quoting, variables, command substitution, pipelines, redirection, history, completion, and job control. Builtins are documented in the shell guide. Its syntax is specific to MachOS; do not assume Bash or all POSIX shell features.

## Examples

```sh
sh -c 'echo hello; uname -r'
```

## See also

[Command index](index.md), [related guide](../shell.md), [implementation](../../userland/src/bin/sh.mach).
