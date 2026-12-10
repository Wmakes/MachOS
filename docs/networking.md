# Networking

## Inspect the current connection

```sh
ip
ip stats
ip neigh
host example.com
ping -c 4 10.0.2.2
```

`ip` shows the current IPv4 address, gateway, and DNS server. `host` checks `/etc/hosts` before DNS. `ip neigh` lists known hardware addresses. Network availability depends on the Ethernet device supported by the current build.

## DHCP and static addressing

As root, request an address now:

```sh
ip dhcp
```

To request DHCP at later boots:

```sh
config set network dhcp
```

For a QEMU user-network example, set the current address and save it separately:

```sh
ip set 10.0.2.15/24 10.0.2.2 10.0.2.3
config set network '10.0.2.15/24 10.0.2.2 10.0.2.3'
```

Use your network's actual address, gateway, and DNS server on other networks. `ip off` disables the current address; `config set network off` applies that choice at boot.

## Name resolution

Static host entries live in `/etc/hosts`:

```text
192.0.2.10 example-host
```

The example address is a documentation placeholder. Use the actual host's address when editing your file. Current resolver state can be inspected with `cat /proc/net/resolv.conf`.

## Downloads and trusted certificates

```sh
wget -O page.html https://example.com/
```

HTTPS downloads validate certificates against the installed CA bundle. Keep the system clock correct: an incorrect clock can make an otherwise valid certificate appear expired or not yet valid.

The system bundle is `/etc/ssl/certs/ca-certificates.crt`. Root can update it with `ca-update`; a downloaded bundle is validated before replacement. `ca-update --url HTTPS_URL` selects another HTTPS bundle source. An explicitly selected source changes which certificate authorities the system trusts.

For a single process, `SSL_CERT_FILE` selects another bundle:

```sh
SSL_CERT_FILE=/path/to/trusted-ca.pem wget -O page.html https://example.com/
```

See [wget](commands/wget.md) for download limits and [configuration](configuration.md) for timeout and redirect defaults.

## Time synchronization

As root, `ntpdate SERVER` queries a server and updates the system clock. `ntpdate -q SERVER` queries without setting it. Set `ntp` in `time.conf` through `config` to query a selected server during boot; the shipped setting is `off`.

See also: [ip](commands/ip.md), [host](commands/host.md), [ping](commands/ping.md), [ca-update](commands/ca-update.md), [troubleshooting](troubleshooting.md).
