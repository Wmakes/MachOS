# init(8)

## Name

init - Start and supervise login sessions at boot.

## Synopsis

```text
init
```

## Description

The kernel launches this program as PID 1. It applies boot configuration and keeps login sessions on enabled terminals. It is an internal boot program, not a command to start additional system initialization manually.

## See also

[Command index](index.md), [related guide](../configuration.md), [implementation](../../userland/src/bin/init.mach).
