# wget(1)

## Name

wget - wget fetches HTTP and verified HTTPS URLs, following at most five redirects.

## Synopsis

```text
usage: wget [-q] [--https-only] [--max-size BYTES] [-O FILE|-] http[s]://HOST[:PORT]/PATH
```

## Description

Download HTTP or verified HTTPS URLs. `-q` suppresses normal progress; `-O FILE` selects output and `-O -` writes to standard output. `--https-only` requires HTTPS, including redirects. `--max-size BYTES` limits the response body. Settings in wget.conf control read timeout, redirects, and quiet output. SSL_CERT_FILE can select a trusted CA bundle for the process.

## Examples

```sh
wget -O page.html https://example.com/
```

## See also

[Command index](index.md), [related guide](../networking.md), [implementation](../../userland/src/bin/wget.mach).
