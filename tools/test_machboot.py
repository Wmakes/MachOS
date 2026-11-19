#!/usr/bin/env python3
"""A failed EFI link must stop image builds even if an old binary exists."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent


class BootloaderLink(unittest.TestCase):
    def test_link_failure_does_not_report_stale_binary_as_success(self):
        with tempfile.TemporaryDirectory() as temp:
            project = Path(temp)
            (project / "tools").mkdir()
            shutil.copy2(ROOT / "tools/machboot.sh", project / "tools/machboot.sh")
            output = project / "machboot/out/uefi/release"
            (output / "obj").mkdir(parents=True)
            (output / "obj/boot.o").touch()
            (output / "BOOTX64.EFI").write_bytes(b"old binary")
            commands = project / "bin"
            commands.mkdir()
            for name, body in (("mach", "exit 0"),
                               ("lld-link", "echo 'undefined symbol: boot' >&2\nexit 42")):
                executable = commands / name
                executable.write_text("#!/bin/sh\n" + body + "\n")
                executable.chmod(0o755)
            env = dict(os.environ, PATH=str(commands) + os.pathsep + os.environ["PATH"])
            result = subprocess.run(["sh", "tools/machboot.sh"], cwd=project, env=env,
                                    capture_output=True, text=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(result.stdout, "")
            self.assertIn("undefined symbol: boot", result.stderr)


if __name__ == "__main__":
    unittest.main()
