# Getting started

Boot a MachOS live ISO or an installed system. Hold Space during startup if you need the [boot menu](boot.md).

## First login

Log in as `root` on a fresh live image. An account without a password requires you to set a nonempty password and repeat it. On an installed system, use the root password or administrator account chosen during installation.

A live session runs from RAM. Its files and settings disappear after reboot; use the [installer](installation.md) for a persistent system.

## Find your way around

```sh
pwd
ls
ls /bin
uname -a
whoami
```

Your home directory is `/root` for root, or `/home/NAME` for an ordinary account. Programs live in `/bin`, settings in `/etc`, and boot files in `/boot`. `/dev` contains device files; `/proc` provides running-system information.

## Read and edit files

```sh
less /etc/motd
edit notes.txt
```

In `less`, Space moves forward, `b` moves back, `/` searches, and `q` quits. In `edit`, Ctrl+G opens help, Ctrl+O writes the file, Ctrl+S saves, and Ctrl+X exits. See [edit](commands/edit.md) for more keys.

## Terminals and commands

Alt+F1 through Alt+F6 switch between enabled terminals. The default is six terminals. Arrow keys recall shell history; Tab completes names. Ctrl+C interrupts the foreground program, and Ctrl+Z stops it. See [shell job control](shell.md#job-control).

Run `wiki` for a searchable topic list, or `wiki mpm` to read about a command offline. See [offline help](help.md) for navigation.

Many commands accept `--help`, but some small utilities only print usage for invalid arguments. The [command reference](commands/index.md) provides syntax without having to experiment with a command.

For administration from an administrator account, use `se COMMAND`, for example `se config list`. See [accounts](accounts.md).

## Finish a session

Use `exit` to leave a shell, `reboot` to restart, or `shutdown` to power off. Reboot and shutdown require root; administrators can use `se reboot` or `se shutdown`.

See also: [installation](installation.md), [configuration](configuration.md), [command reference](commands/index.md).
