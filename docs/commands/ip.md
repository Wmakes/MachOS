# ip(8)

## Name

ip - Inspect or change the current IPv4 configuration.

## Synopsis

```text
usage: ip [stats | neigh | dhcp | off | set IP/PREFIX GATEWAY [DNS]]
```

## Description

Show current state without arguments; `stats` reads packet statistics and `neigh` shows known hardware addresses. Changes require root and apply to the running system. Save the `network` setting separately for future boots. The current command configures IPv4.

## Examples

```sh
ip
ip stats
ip dhcp
```

## See also

[Command index](index.md), [related guide](../networking.md), [implementation](../../userland/src/bin/ip.mach).
