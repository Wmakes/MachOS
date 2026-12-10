# edit(1)

## Name

edit - Edit a text file in the terminal.

## Synopsis

```text
edit [FILE]
```

## Description

Type to insert text. Ctrl+G opens help, Ctrl+O writes a file, Ctrl+S saves, and Ctrl+X exits with a save prompt for changed text. Ctrl+W searches forward; Ctrl+Q searches backward; Alt+W repeats the last search. Ctrl+K cuts a line and Ctrl+U pastes. Alt+U undoes and Alt+E redoes. Alt shortcuts can also be entered as Esc followed by the key. The current editor buffer limit is 1 MiB.

## Examples

```sh
edit notes.txt
```

## See also

[Command index](index.md), [related guide](../getting-started.md), [implementation](../../userland/src/bin/edit.mach).
