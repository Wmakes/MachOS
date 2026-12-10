# ntpdate(8)

## Name

ntpdate - Query an NTP server and optionally set the clock.

## Synopsis

```text
usage: ntpdate [-q] [-p PORT] SERVER[:PORT]
```

## Description

Query an NTPv4 server. Setting the clock requires root; `-q` queries without setting it. Use `-p PORT` or SERVER:PORT for a non-default server port. To query a server at boot, save the ntp setting through config.

## Examples

```sh
ntpdate -q SERVER
```

## See also

[Command index](index.md), [related guide](../networking.md), [implementation](../../userland/src/bin/ntpdate.mach).
