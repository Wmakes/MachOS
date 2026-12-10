# Shell

`sh` is the command interpreter used for interactive sessions and shell scripts.

```sh
sh
sh script.sh
sh -c 'echo hello; uname -r'
```

## Words, quoting, and variables

Separate command arguments with spaces. Single quotes preserve literal text; double quotes allow variable expansion while keeping a value in one argument. Backslashes escape characters. `#` introduces a comment.

```sh
NAME=world
echo "hello $NAME"
echo '$NAME stays literal here'
export NAME
unset NAME
```

`NAME=value` sets a shell variable. `export` makes it available to child programs. `NAME=value command` sets a value for that command. `set` prints current variables; it is not a Bash option-management command.

Useful expansions include `$HOME`, `${NAME}`, `~`, `$(command)`, `$?` for the last exit status, and `$$` for the shell's process ID. Scripts can use `$0`–`$9` and `$#` for their arguments.

## Pipelines and redirection

```sh
cat /etc/motd | grep MachOS
ls /bin | sort > commands.txt
printf 'another line\n' >> notes.txt
wc -l < notes.txt
some-command > output.txt 2> errors.txt
some-command > combined.txt 2>&1
```

`>` creates or replaces a file; `>>` appends. `<` supplies standard input. Redirections support descriptors 0–9, descriptor duplication such as `2>&1`, and closing a descriptor with `N>&-`.

Run commands in sequence or based on status:

```sh
mkdir work; cd work
test -f notes.txt && cat notes.txt
test -f notes.txt || echo 'notes.txt is missing'
```

A zero exit status means success. `&&` runs the next command after success; `||` runs it after failure. The shell reports 127 for a command it cannot find and 126 when it finds a command but cannot execute it.

## Job control

```sh
sleep 30 &
jobs
fg
```

Append `&` to start a background job. Ctrl+Z stops the foreground job; `bg [N]` resumes a job in the background, and `fg [N]` brings it to the foreground. `wait` waits for jobs. Ctrl+C interrupts the foreground job.

## Builtins

| Builtin | Purpose |
| --- | --- |
| `cd [DIR]` | Change directory; use the home directory when omitted. |
| `pwd` | Print the current directory. |
| `exit [STATUS]` | Leave the shell with a status. |
| `exec [--] COMMAND [ARG...]` | Replace the shell with a program. |
| `jobs` | List jobs tracked by this shell. |
| `fg [N]`, `bg [N]`, `wait` | Manage or wait for jobs. |
| `export [NAME[=VALUE]...]` | Export variables, or list exports. |
| `unset NAME...` | Remove variables. |
| `set` | List shell and environment variables. |
| `history` | Show command history. |
| `time COMMAND...` | Run a command and report elapsed time. |

These builtins belong to the shell; they are not separate files under `/bin`.

## Scripts and interactive editing

Use `#!/bin/sh` as the first line of a shell script. Run it with `sh script.sh`, or mark it executable with `chmod u+x script.sh` and run `./script.sh`.

The shell implements the forms described here. Do not assume Bash syntax, shell functions, or POSIX control structures are available merely because a script runs under another Unix shell.

At an interactive prompt, arrow keys recall commands and Tab completes names. Login shells display `/etc/motd` when `sh.motd` is enabled.

See also: [command reference](commands/index.md), [edit](commands/edit.md), [test](commands/test.md), [printf](commands/printf.md).
