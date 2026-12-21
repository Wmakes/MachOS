# Offline help with wiki

`wiki` is MachOS's offline documentation reader. It is preinstalled with the system and works without networking. Its pages come from the same `docs/` sources as the repository documentation.

## Open a topic

```sh
wiki mpm
wiki installation
wiki configuration
wiki wiki
```

Use the command name for a command reference, or a guide's topic name. `wiki home` opens the documentation overview and `wiki commands` opens the command reference index.

## Browse topics

Run `wiki` without arguments for a selectable topic list. Type to filter names, titles, and summaries. Use Up and Down to select a result, or Page Up and Page Down to move by a screen and Enter to open it. Ctrl+U clears the filter. Ctrl+C quits; `q` also quits when the filter is empty.

For plain topic listings:

```sh
wiki --list
wiki --search package
```

Topic filters ignore ASCII letter case.

## Read and follow links

| Key | Action |
| --- | --- |
| Up / Down, `k` / `j` | Scroll one line. |
| Page Up / Page Down, `b` / Space | Scroll one screen. |
| Home / End, `g` / `G` | Go to the beginning or end. |
| Tab | Open the link picker. |
| Backspace / Left | Return to the previous page, or the topic list. |
| `q` / Ctrl+C | Quit the reader. |

In the link picker, use Up and Down to select a linked topic, Enter to open it, or Backspace to return to the page. The opening controls appear on selection screens.

Lines wrap to fit the terminal. Internal links open other installed pages. Links to sections open their containing page. External URLs are displayed as text, and repository implementation links are marked as source references rather than opening a browser.

## Use documentation in a pipeline

Redirecting output prints the rendered page as plain text:

```sh
wiki mpm > mpm-help.txt
wiki configuration | less
wiki --list | grep network
```

## Package and files

The removable `wiki` package owns `/bin/wiki`, the shared guides, and the core topic index. Each stock command package owns its command pages; optional packages can add their own pages. Installing or removing a package updates the topics `wiki` can browse without replacing the core index. If a topic is missing, check that its owning package is installed and its files are intact.

Run `wiki --help` for a short command summary.
