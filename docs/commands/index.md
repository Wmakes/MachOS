# Command reference

Pages describe MachOS commands, whose options may differ from Linux utilities with the same names. `[ARG]` means optional, `...` means repeatable, and `A|B` means alternatives. Examples containing placeholders such as PACKAGE, SERVER, or DISK require substitution.

Section 1 contains user commands; section 8 contains administration commands. Shell builtins such as `cd` and `jobs` are covered in the [shell guide](../shell.md). Some commands have no help switch; use their reference page rather than trying options on a disk-writing command.

| Command | Section | Purpose |
| --- | --- | --- |
| [adduser](adduser.md) | 8 | Create an account, home directory, and matching group. |
| [basename](basename.md) | 1 | Print path basenames, optionally removing suffixes and using NUL delimiters. |
| [ca-update](ca-update.md) | 8 | Download and validate a CA bundle before replacing the system trust store. |
| [cat](cat.md) | 1 | Copy files or standard input, optionally numbering and displaying line endings. |
| [chmod](chmod.md) | 1 | Change file permissions using octal or symbolic modes. |
| [chown](chown.md) | 1 | Change file owner and group. |
| [clear](clear.md) | 1 | clear: clear the screen |
| [config](config.md) | 8 | Inspect and edit persistent boot settings without replacing comments or unrelated keys. |
| [confirm](confirm.md) | 1 | confirm PROMPT: print PROMPT, read a line; succeed only if it is "yes" |
| [cp](cp.md) | 1 | Copy files and directory trees, optionally retaining existing destinations. |
| [date](date.md) | 1 | Display or set the system clock. |
| [df](df.md) | 1 | Report mounted filesystem space in selectable units. |
| [diff](diff.md) | 1 | Compare two text files. |
| [dirname](dirname.md) | 1 | Print parent directories for paths, optionally using NUL delimiters. |
| [dmesg](dmesg.md) | 1 | Read or follow the kernel log. |
| [du](du.md) | 1 | Report apparent sizes of files and directories in selectable units. |
| [echo](echo.md) | 1 | Print arguments separated by spaces. |
| [edit](edit.md) | 1 | Edit a text file in the terminal. |
| [env](env.md) | 1 | Print or replace the environment and run commands with the selected PATH. |
| [events](events.md) | 1 | Follow system events. |
| [false](false.md) | 1 | Return failure. |
| [find](find.md) | 1 | find [PATH...] [EXPRESSION]: walk paths and select matching entries. |
| [free](free.md) | 1 | Report memory use in bytes, KiB, MiB or readable IEC sizes. |
| [fsck](fsck.md) | 8 | Check or repair an ext2 filesystem. |
| [gpt](gpt.md) | 8 | Create the MachOS partition layout on a disk. |
| [grep](grep.md) | 1 | Select lines using a literal pattern, with optional case folding and prefixes. |
| [gunzip](gunzip.md) | 1 | Decompress gzip data. |
| [gzip](gzip.md) | 1 | Compress data in gzip format. |
| [hd](hd.md) | 1 | Display a hexadecimal dump. |
| [head](head.md) | 1 | Print the first lines or bytes of files or standard input. |
| [hello](hello.md) | 1 | Print a small demonstration message. |
| [host](host.md) | 1 | Resolve hostnames to IPv4 addresses. |
| [id](id.md) | 1 | Display user and group identity. |
| [init](init.md) | 8 | Start and supervise login sessions at boot. |
| [install](install.md) | 8 | Install MachOS onto a whole disk. |
| [ip](ip.md) | 8 | Inspect or change the current IPv4 configuration. |
| [kill](kill.md) | 1 | Send a signal to processes or process groups. |
| [less](less.md) | 1 | Read text one screen at a time. |
| [login](login.md) | 1 | Authenticate an account and start its login shell. |
| [ls](ls.md) | 1 | List paths with optional details, hidden names, sizes and color. |
| [machboot](machboot.md) | 8 | Manage persistent boot menu settings and installed MachBoot. |
| [mkdir](mkdir.md) | 1 | Make directories, optionally creating missing parents. |
| [mkext2](mkext2.md) | 8 | Create an ext2 filesystem on a partition. |
| [mkfat](mkfat.md) | 8 | Create a FAT32 filesystem and optionally copy files into it. |
| [mount](mount.md) | 8 | Mount a filesystem or list current mounts. |
| [mpm](mpm.md) | 8 | Manage packages and signed repository updates. |
| [mv](mv.md) | 1 | Move files and directories, preserving source names when moving into a directory. |
| [nc](nc.md) | 1 | Send and receive TCP or UDP data. |
| [ntpdate](ntpdate.md) | 8 | Query an NTP server and optionally set the clock. |
| [partname](partname.md) | 1 | Construct a partition device name. |
| [passwd](passwd.md) | 1 | Change an account password. |
| [ping](ping.md) | 1 | Send IPv4 echo requests. |
| [poweroff](poweroff.md) | 8 | Synchronize writes and power off. |
| [printf](printf.md) | 1 | Print formatted text. |
| [ps](ps.md) | 1 | List current processes. |
| [reboot](reboot.md) | 8 | Restart normally or request a one-time boot target. |
| [rm](rm.md) | 1 | Remove files and directory trees, with optional force and verbose modes. |
| [se](se.md) | 1 | Run a command as root after administrator authentication. |
| [seq](seq.md) | 1 | Print integer sequences with a signed step and optional separator. |
| [sh](sh.md) | 1 | Interpret commands and shell scripts. |
| [sha256sum](sha256sum.md) | 1 | Calculate SHA-256 digests. |
| [shutdown](shutdown.md) | 8 | Synchronize writes and power off or restart. |
| [sleep](sleep.md) | 1 | Wait for one or more durations, with optional fractions and s/m/h/d suffixes. |
| [sort](sort.md) | 1 | Sort lines with selectable ordering, comparison and output options. |
| [stat](stat.md) | 1 | Display file kind, size, and last-change information. |
| [su](su.md) | 1 | Start a shell as another account. |
| [sync](sync.md) | 1 | Flush pending filesystem writes. |
| [tail](tail.md) | 1 | Print the last lines or bytes of files or standard input. |
| [tar](tar.md) | 1 | Create, list, or extract ustar archives. |
| [tee](tee.md) | 1 | Copy standard input to standard output and files, optionally appending. |
| [test](test.md) | 1 | Test a file or string expression. |
| [top](top.md) | 1 | Display per-core load and process activity. |
| [touch](touch.md) | 1 | Create missing empty files. |
| [tr](tr.md) | 1 | Translate or delete characters. |
| [true](true.md) | 1 | Return success. |
| [tty](tty.md) | 1 | Print the terminal attached to standard input. |
| [umount](umount.md) | 8 | Unmount a filesystem and flush its pending writes. |
| [uname](uname.md) | 1 | Report system identity and release information from the running kernel. |
| [uptime](uptime.md) | 1 | Display time since boot and the process count. |
| [usermod](usermod.md) | 8 | Grant or revoke administrator membership. |
| [wc](wc.md) | 1 | Count newlines, words and bytes from files or standard input. |
| [wget](wget.md) | 1 | wget fetches HTTP and verified HTTPS URLs, following at most five redirects. |
| [which](which.md) | 1 | Find command names through PATH. |
| [whoami](whoami.md) | 1 | Display the effective account name. |
| [wiki](wiki.md) | 1 | Browse and search installed offline documentation. |
| [xargs](xargs.md) | 1 | Run a command with words read from standard input. |
