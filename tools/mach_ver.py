#!/usr/bin/env python3
"""Sync MachOS compiler ranges with .mach-version, preserving manifest formatting."""
import argparse
import re
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MACH_KEY = re.compile(r"""(?m)^[ \t]*mach[ \t]*=[ \t]*(["'])([^"'\r\n]+)\1[ \t]*(?:#.*)?$""")


def manifests(root):
    for path in sorted(root.rglob("mach.toml")):
        if {"deps", "dep", "out", ".git"}.intersection(path.relative_to(root).parts):
            continue
        if not path.is_symlink():
            yield path


def updated_text(path, text, version):
    # tools/test.py embeds the legacy updater's manifest in a Python string.
    if path.name == "test.py":
        matches = list(MACH_KEY.finditer(text))
    else:
        spec = tomllib.loads(text)["project"]["mach"]
        section = re.search(r"(?ms)^\[project\][^\n]*\n.*?(?=^[ \t]*\[|\Z)", text)
        if not section:
            raise ValueError(f"{path}: missing [project] section")
        matches = list(MACH_KEY.finditer(text, *section.span()))
        if len(matches) != 1 or matches[0][2] != spec:
            raise ValueError(f"{path}: expected one project compiler range")
    if len(matches) != 1:
        raise ValueError(f"{path}: expected one generated compiler range")
    start, end = matches[0].span(2)
    return text[:start] + version + text[end:]


def sync(root, check=False):
    pin = (root / ".mach-version").read_text().strip()
    if not re.fullmatch(r"(?:0|[1-9][0-9]*)(?:\.(?:0|[1-9][0-9]*)){2}", pin):
        raise ValueError(f"not an exact X.Y.Z version: {pin!r}")
    paths = list(manifests(root))
    if not paths:
        raise ValueError("no MachOS manifests found")
    paths.append(root / "tools/test.py")
    # Validate every input before writing any file.
    changes = {}
    for path in paths:
        text = path.read_text()
        updated = updated_text(path, text, "^" + pin)
        if updated != text:
            changes[path] = updated
    for path, updated in changes.items():
        if not check:
            path.write_text(updated)
        print(f"{'out of sync' if check else 'updated'}: {path.relative_to(root)}")
    return int(check and bool(changes))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--update", action="store_true", help="write the pinned compiler range")
    mode.add_argument("--check", action="store_true", help="report drift without writing files")
    args = parser.parse_args()
    try:
        raise SystemExit(sync(ROOT, args.check))
    except (OSError, ValueError, KeyError) as error:
        parser.error(str(error))
