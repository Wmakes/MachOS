# env(1)

## Name

env - Print or replace the environment and run commands with the selected PATH.

## Synopsis

```text
usage: env [-i0] [-u NAME] [-C DIR] [NAME=VALUE...] [COMMAND [ARG...]]
  -i, --ignore-environment  start empty
  -u, --unset               remove variable
  -C, --chdir               change directory before running
  -0, --null                NUL-delimit printed entries
```

## Description

Print or replace the environment and run commands with the selected PATH.

## See also

[Command index](index.md), [related guide](../getting-started.md), [implementation](../../userland/src/bin/env.mach).
