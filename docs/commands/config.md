# config(8)

## Name

config - Inspect and edit persistent boot settings without replacing comments or unrelated keys.

## Synopsis

```text
usage: config [list | get KEY | set KEY VALUE | migrate]
  Settings live in /etc/system.conf, time.conf, login.conf, network.conf,
  se.conf, sh.conf, wget.conf and mpm.conf. List shows every supported key.
  Boot settings apply after reboot; program settings apply at next launch.
  migrate copies legacy machos.conf values without overwriting focused settings.
```

## Description

Read settings without modifying them using `list` or `get`. `set` validates supported keys and requires permission to write their system files. Boot settings apply after reboot; program settings apply at the next launch. `migrate` copies recognized legacy settings without replacing focused settings already present.

## Examples

```sh
config list
config get hostname
config set hostname workstation
```

## See also

[Command index](index.md), [related guide](../configuration.md), [implementation](../../userland/src/bin/config.mach).
