#!/usr/bin/env python3
"""Legacy DOS member timestamps use local civil time and two-second precision."""
from datetime import datetime
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent
BINARY = ROOT / "build/macos-arm64/uharc"


class LegacyTimestampTests(unittest.TestCase):
    def test_local_member_times_and_restored_epoch(self):
        # Literal civil times establish the contract independently of the codec.
        cases = [
            ("UTC", "2024-01-15T12:34:57+00:00", "15-Jan-2024  12:34:56"),
            ("UTC", "2024-07-15T12:34:57+00:00", "15-Jul-2024  12:34:56"),
            ("America/Sao_Paulo", "2024-01-15T12:34:57+00:00", "15-Jan-2024  09:34:56"),
            ("America/Sao_Paulo", "2024-07-15T12:34:57+00:00", "15-Jul-2024  09:34:56"),
            ("Europe/Berlin", "2024-01-15T12:34:57+00:00", "15-Jan-2024  13:34:56"),
            ("Europe/Berlin", "2024-07-15T12:34:57+00:00", "15-Jul-2024  14:34:56"),
            ("America/Sao_Paulo", "2024-01-01T01:00:01+00:00", "31-Dec-2023  22:00:00"),
        ]
        for zone, instant, expected in cases:
            with self.subTest(zone=zone, instant=instant), tempfile.TemporaryDirectory(prefix="uha-dos-time-") as tmp:
                work = Path(tmp)
                source = work / "file.bin"
                source.write_bytes(b"legacy timestamp\n")
                stamp = int(datetime.fromisoformat(instant).timestamp())
                os.utime(source, (stamp, stamp))
                env = {k: v for k, v in os.environ.items() if not k.startswith(("UHA_", "UHARC_"))}
                env.update(TZ=zone, LC_ALL="C")

                def run(*args):
                    result = subprocess.run([str(BINARY), *args], cwd=work, env=env,
                                            input=b"", capture_output=True, timeout=30)
                    self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
                    return result.stdout.decode()

                run("a", "--metadata=off", "-m0", "-p-", "archive.uha", "file.bin")
                listing = run("l", "-d2", "archive.uha")
                self.assertIn(expected, listing)
                run("x", "-y", "-toutput", "archive.uha")
                restored = work / "output/file.bin"
                self.assertEqual(restored.read_bytes(), source.read_bytes())
                self.assertEqual(int(restored.stat().st_mtime), stamp - 1)


if __name__ == "__main__":
    if len(sys.argv) > 1:
        BINARY = Path(sys.argv.pop(1)).resolve()
    unittest.main()
