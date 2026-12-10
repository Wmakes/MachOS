# shutdown(8)

## Name

shutdown - Synchronize writes and power off or restart.

## Synopsis

```text
shutdown [-r]
```

## Description

Requires root. Synchronize pending writes and shut down; `-r` restarts instead. Use reboot for one-time rescue, verbose, or UEFI boot targets.

## Examples

```sh
shutdown
```

## See also

[Command index](index.md), [related guide](../boot.md), [implementation](../../userland/src/bin/shutdown.mach).
