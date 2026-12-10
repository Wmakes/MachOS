# Configuration

Use `config` to inspect and change persistent settings. Reading settings does not require root; changing system files does.

```sh
config list
config get hostname
config set hostname workstation
config set keymap pl
config set timezone UTC0
```

Administrators can prefix changes with `se`, for example `se config set hostname workstation`.

## Files and syntax

Each setting is a line containing a key, whitespace, and its value. Lines starting with `#` are comments. Write multiword values as plain text in the file; quote them when passing them as a shell argument:

```sh
config set network '10.0.2.15/24 10.0.2.2 10.0.2.3'
```

`config set` validates known keys and values and preserves comments and unrelated settings. You can also use `edit /etc/system.conf`, for example. Avoid duplicate definitions: the last occurrence in a file wins.

## Supported settings

Defaults below are the shipped configuration. Files are under `/etc/`.

| Key | File | Default | Accepted values or meaning |
| --- | --- | --- | --- |
| `hostname` | `system.conf` | `machos` | 1–63 letters, digits, dots, underscores, or hyphens. |
| `locale` | `system.conf` | `C.UTF-8` | `C`, `POSIX`, `C.UTF-8`, or a UTF-8 locale such as `pl_PL.UTF-8`. A translation must be installed to display translated messages. |
| `keymap` | `system.conf` | `us` | `us`, `gb`, `uk`, `de`, or `pl`. |
| `timezone` | `time.conf` | `UTC0` | A POSIX TZ rule, rather than a zoneinfo name such as `Europe/Warsaw`. |
| `rtc` | `time.conf` | `utc` | `utc` or `local`: how to interpret the hardware clock. |
| `ntp` | `time.conf` | `off` | `off` or a server name/address, optionally with `:PORT`; queried at boot. |
| `ttys` | `login.conf` | `6` | Enabled terminals, 1–6. |
| `autologin` | `login.conf` | unset | Account name for automatic login on tty1 only. Leave unset for normal login. |
| `login.tries` | `login.conf` | `3` | 1–10 failed attempts before the login process restarts. |
| `login.banner` | `login.conf` | `yes` | `yes` or `no`. |
| `network` | `network.conf` | `dhcp` | `dhcp`, `off`, or `IP/PREFIX GATEWAY DNS`. |
| `se.timeout` | `se.conf` | `300` | Authentication lifetime in seconds, 0–300; 0 disables caching. |
| `sh.motd` | `sh.conf` | `yes` | Show `/etc/motd` in login shells: `yes` or `no`. |
| `wget.timeout` | `wget.conf` | `30000` | Socket read timeout in milliseconds, 100–600000. |
| `wget.redirects` | `wget.conf` | `5` | Maximum redirects, 0–20. |
| `wget.quiet` | `wget.conf` | `no` | Quiet downloads by default: `yes` or `no`. |
| `mpm.max_archive_mb` | `mpm.conf` | `64` | Archive size limit in MiB, 1–512. |
| `mpm.max_unpacked_mb` | `mpm.conf` | `128` | Unpacked payload limit in MiB, 1–512. |
| `mpm.repository` | `mpm.conf` | Official stable catalogue | An HTTPS catalogue URL; see [packages](packages.md). |

## When settings apply

Identity, keyboard, hardware-clock handling, terminal setup, and boot networking apply after reboot. Program settings such as download defaults, package limits, and administrator authentication lifetime are read when the relevant program runs. A configured locale is loaded for login sessions; existing sessions retain their environment.

For an immediate network change use `ip`; for an immediate clock change use `date` or `ntpdate`. Saving the corresponding configuration makes it apply at later boots. See [networking](networking.md).

## Locale and time

```sh
config set locale pl_PL.UTF-8
config set keymap pl
config set timezone UTC0
config set ntp off
```

Message lookup follows `LC_ALL`, then `LC_MESSAGES`, then `LANG`. For a command in the current shell, for example:

```sh
LANG=C.UTF-8 ls
```

A POSIX time-zone offset uses the POSIX sign convention: `EST5` means UTC−5. Use `UTC0` when you want UTC without daylight-saving rules. `date -u` shows UTC regardless of the configured local zone.

## Legacy configuration

Older installations may have `/etc/machos.conf`. A key in its focused file takes precedence; a missing key can still fall back to the legacy file.

```sh
config migrate
```

Migration copies recognized legacy values into the focused files without overwriting settings already present there. It does not remove the legacy file. An explicitly empty `autologin` value in `login.conf` overrides a legacy autologin setting:

```sh
config set autologin ''
```

Boot menu settings live separately in `/boot/machboot.conf` and are managed by `machboot`; see [boot configuration](boot.md).
