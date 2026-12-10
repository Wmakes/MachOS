# Accounts and administration

MachOS keeps account names and home directories in `/etc/passwd`, groups in `/etc/group`, and password hashes in `/etc/shadow`. Prefer account commands to editing these files by hand.

## Create an account

As root:

```sh
adduser alice
adduser --admin operator
```

Each account requires a nonempty password, a matching confirmation, and a unique name. Names use lowercase letters, digits, `_`, and `-`; a digit cannot be the first character. An account receives its own group, a home under `/home`, and `/bin/sh`.

The installer can create an administrator account as part of installation.

## Passwords and identity

```sh
passwd
whoami
id
```

`passwd` changes your own password and asks for the current one. Root can change another user's password with `passwd alice`. Password entry is not echoed.

## Administrator access

Membership in the `admin` group allows a user to run root commands through `se`. The administrator authenticates with their own password.

```sh
se config set hostname workstation
se mpm refresh
se -v
se -k
```

`se -v` authenticates without running a command; `se -k` forgets cached authentication. The lifetime is controlled by `se.timeout`, with a maximum of 300 seconds. `se` starts the command with a controlled root environment; caller-specific variables are not inherited.

Root can grant or revoke administrator membership:

```sh
usermod --admin alice
usermod --no-admin alice
```

## Switch users

```sh
su alice
su
```

`su` starts a shell as the selected account; the default is root. It asks for the target account's password unless the caller is root. Use `exit` to return to the previous shell.

## Login settings

`/etc/login.conf` controls terminal count, login attempts, banners, and optional tty1 autologin. Autologin skips the normal password prompt for that terminal. Use normal login when the account should require authentication. See [configuration](configuration.md).

For normal logout, type `exit`. `init` starts a new login session on the terminal.
