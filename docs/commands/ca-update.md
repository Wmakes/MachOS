# ca-update(8)

## Name

ca-update - Download and validate a CA bundle before replacing the system trust store.

## Synopsis

```text
usage: ca-update [--provider mozilla | --url HTTPS_URL]
```

## Description

Download and validate a replacement CA bundle using verified HTTPS. The default provider is mozilla. `--url HTTPS_URL` selects an explicit trusted source. A failed download or invalid bundle leaves the existing bundle intact. The bundle is stored at /etc/ssl/certs/ca-certificates.crt and its source is recorded in /etc/ssl/certs/SOURCE.

## Examples

```sh
ca-update --provider mozilla
```

## See also

[Command index](index.md), [related guide](../networking.md), [implementation](../../userland/src/bin/ca-update.mach).
