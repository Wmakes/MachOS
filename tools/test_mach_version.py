#!/usr/bin/env python3
"""Check that every Mach compiler range in the repo accepts the pinned version."""
import re
import tomllib
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PIN_FILE = ROOT / ".mach-version"
VERSION_RE = re.compile(r"^(\d+)\.(\d+)\.(\d+)$")


def parse_version(text):
    m = VERSION_RE.match(text.strip())
    if not m:
        raise ValueError(f"not an exact X.Y.Z version: {text!r}")
    return tuple(int(part) for part in m.groups())


def caret_bounds(spec):
    """Return (low, high) for a caret range like ^8, ^6.10 or ^8.11.1."""
    if not spec.startswith("^"):
        raise ValueError(f"unsupported range {spec!r}; only caret ranges are checked")
    parts = [int(p) for p in spec[1:].split(".")]
    if not 1 <= len(parts) <= 3 or any(p < 0 for p in parts):
        raise ValueError(f"malformed caret range {spec!r}")
    low = tuple(parts + [0] * (3 - len(parts)))
    # the leftmost non-zero component is the one that may not change
    index = next((i for i, p in enumerate(low) if p != 0), len(low) - 1)
    high = list(low[:index + 1])
    high[index] += 1
    high += [0] * (3 - len(high))
    return low, tuple(high)


def accepts(spec, version):
    low, high = caret_bounds(spec)
    return low <= version < high


def declared_ranges():
    """Yield (location, range) for every compiler range the repo declares."""
    # only manifests this repo owns: skip submodules (deps/), fetched copies (dep/) and build output (out/)
    skipped = {"deps", "dep", "out"}
    for manifest in sorted(ROOT.rglob("mach.toml")):
        if skipped & set(manifest.relative_to(ROOT).parts):
            continue
        data = tomllib.loads(manifest.read_text())
        spec = data.get("project", {}).get("mach")
        if spec is not None:
            yield str(manifest.relative_to(ROOT)), spec
    # the legacy updater manifest is generated inside tools/test.py
    text = (ROOT / "tools/test.py").read_text()
    for spec in re.findall(r'^mach = "([^"]+)"$', text, flags=re.MULTILINE):
        yield "tools/test.py (generated manifest)", spec


class MachVersionPin(unittest.TestCase):
    def setUp(self):
        self.pin = parse_version(PIN_FILE.read_text())

    def test_pin_is_exact_version(self):
        self.assertEqual(len(PIN_FILE.read_text().strip().splitlines()), 1)

    def test_every_declared_range_accepts_pin(self):
        ranges = list(declared_ranges())
        self.assertTrue(ranges, "no Mach ranges found")
        rejected = [f"{where}: {spec}" for where, spec in ranges
                    if not accepts(spec, self.pin)]
        self.assertFalse(rejected, "ranges exclude the pinned version "
                         f"{PIN_FILE.read_text().strip()}:\n" + "\n".join(rejected))

    def test_caret_bounds(self):
        self.assertTrue(accepts("^8", (8, 19, 2)))
        self.assertFalse(accepts("^8", (9, 0, 0)))
        self.assertTrue(accepts("^8.11.1", (8, 19, 2)))
        self.assertFalse(accepts("^8.11.1", (8, 11, 0)))
        self.assertTrue(accepts("^6.10", (6, 10, 1)))
        self.assertFalse(accepts("^6.10", (6, 9, 9)))
        self.assertFalse(accepts("^6.10", (7, 0, 0)))
        self.assertFalse(accepts("^0.2.3", (0, 3, 0)))

    def test_unsupported_range_is_an_error(self):
        with self.assertRaises(ValueError):
            accepts(">=8", (8, 19, 2))


if __name__ == "__main__":
    unittest.main()
