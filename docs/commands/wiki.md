# wiki(1)

## Name

wiki - Browse and search installed offline documentation.

## Synopsis

```text
wiki [TOPIC]
wiki --list
wiki --search TEXT
wiki --help
```

## Description

Without arguments, open a selectable list of topics. Type to filter the list and press Enter to read the selected topic. With a topic such as `mpm` or `installation`, open that page directly. When standard input or output is not a terminal, print plain text instead of entering the interactive reader.

Use arrows or Page Up and Page Down to scroll, Tab to open the link picker, and Backspace to go back. In a picker, use arrows to select a topic and Enter to open it. `q` or Ctrl+C quits.

## Options

- `--list`: print all topic names and summaries.
- `--search TEXT`: print topics whose names, titles, or summaries contain TEXT, ignoring ASCII case.
- `--help`: print command help.

## Examples

```sh
wiki
wiki mpm
wiki installation
wiki --search network
wiki mpm | less
```

## Files

`/usr/share/wiki/index.tsv` lists shared guides from the `wiki` package. `/usr/share/wiki/index.d/` holds one index fragment per package; each package also owns its rendered topic pages and link lists under `/usr/share/wiki`.

## Exit status

0 on success, 1 for an unknown topic or missing/unreadable documentation, 2 for invalid command arguments.

## See also

[Offline help](../help.md), [command index](index.md), [packages](../packages.md).
