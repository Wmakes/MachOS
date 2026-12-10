# Troubleshooting

## Collect useful information

```sh
uname -a
dmesg -t
mount
df -h
free -h
ps
ip
```

Record the exact command, error, release or commit, firmware or VM configuration, and whether the problem also happens on a fresh image. Save logs to persistent storage if working from a live or rescue session.

`dmesg -w` follows kernel messages; `events` follows device, mount, process, and other system events. Ctrl+C stops either. `top` shows per-core and process activity.

## Boot and firmware

Use UEFI firmware. For a VM, verify that the OVMF code and variable files belong to a matching firmware installation. Host paths can differ; development scripts accept `OVMF_CODE` and `OVMF_VARS` overrides.

Hold Space to open Machboot's menu. A shown menu with timeout 0 is waiting for a selection; it is not necessarily stuck. Press Enter to boot. Use `reboot --verbose-boot` from a working installed system for one boot with all kernel messages visible.

If the installed root cannot be read, use live media to inspect the disk. See [storage](storage.md) before attempting a repair.

## Login and permissions

Use the installed account password, not a password set only in an earlier live session. A new account requires a nonempty password before it can be used.

A permission error can mean a command needs root. Administrators can use `se COMMAND`; an ordinary account must first be granted administrator membership by root. `id` shows identity and groups.

If `se` reports that it is not installed set-user-id root, inspect `ls -l /bin/se`. Repair installation permissions from a trusted root session rather than making arbitrary programs set-user-id.

## Networking and HTTPS

Inspect `ip`, `ip stats`, `ip neigh`, and `/proc/net/resolv.conf`. Try an address and then a hostname to distinguish connection trouble from name-resolution trouble. Saved `network` settings apply at boot; `ip dhcp` or `ip set` changes the running system.

For certificate errors, check `date -u`, the CA bundle path, and any `SSL_CERT_FILE` override. `ca-update` needs a working, verified HTTPS connection; it does not bypass certificate checks to bootstrap an untrusted source.

## Package failures

Use `mpm refresh` before searching a newly configured repository. Record the full verification or download error. Check networking, clock, free space, and the configured repository URL.

When a transaction is interrupted, use `mpm recover` and retain its journal. See [packages](packages.md).

## Filesystem problems

An unclean-shutdown warning means the previous session did not finish cleanly. Use normal `shutdown` or `reboot` instead of terminating a VM or removing power. Repairing the installed ext2 root requires it to be unmounted; a live ISO or `reboot --rescue` provides that environment.

`fsck` operates on a partition, not a mount directory or a whole partitioned disk. Confirm the target and understand that `-y` writes repairs.

For source builds and test logs, see [building and testing](development.md).
