#!/usr/bin/env python3
"""Bounded malformed-container and damaged-stream checks across all encoders."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from parity_archive import parse_archive

BINARY = Path(sys.argv.pop(1)).resolve() if len(sys.argv)>1 else Path("build/macos-arm64/uharc").resolve()


class CorruptionTests(unittest.TestCase):
    def test_truncation_and_payload_damage_fail_without_crashing(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root/"data").write_bytes((b"Repeated structured text\n"*97 + bytes(range(256)))*8)
            for mode in ("m0", "mr", "mw", "mz", "mx", "m1", "m2", "m3"):
                good = root/(mode+".uha")
                subprocess.run([str(BINARY), "a", "-y", "--metadata=off", "-d0", "-p-", "-"+mode,
                                str(good), "data"], cwd=root, capture_output=True, check=True, timeout=30)
                raw = good.read_bytes(); parsed = parse_archive(raw)
                payload_size = len(parsed.regions["payload"])
                damaged = bytearray(raw); damaged[39+payload_size//2] ^= 0xff
                variants = [raw[:n] for n in (0, 3, 38, 39, 39+payload_size-1, len(raw)-1)] + [damaged]
                for n, data in enumerate(variants):
                    with self.subTest(mode=mode, variant=n):
                        path=root/"bad.uha"; path.write_bytes(data)
                        r=subprocess.run([str(BINARY), "t", "-d0", str(path)], capture_output=True, timeout=15)
                        self.assertGreater(r.returncode, 0, r.stdout+r.stderr)
                        self.assertNotIn(b"Sanitizer", r.stderr)
                        self.assertNotIn(b"runtime error:", r.stderr)


if __name__ == "__main__":
    unittest.main()
