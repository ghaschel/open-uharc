"""Exact container regressions for dictionary, window and multimedia option parity."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from parity_archive import compare_archives, parse_archive
from parity_inputs import generate

ROOT = Path(__file__).resolve().parent.parent
FIXTURES = ROOT / "tests/fixtures/encoder-options"
BINARY = ROOT / "build/macos-arm64/uharc"


class EncoderOptionTests(unittest.TestCase):
    def test_original_encoder_option_fixtures(self):
        manifest = json.loads((FIXTURES / "manifest.json").read_text())
        default_data = (ROOT / manifest["input"]).read_bytes()
        self.assertEqual(hashlib.sha256(default_data).hexdigest(), manifest["input_sha256"])
        env = {k: v for k, v in os.environ.items() if not k.startswith(("UHA_", "UHARC_"))}
        env.update(TZ="UTC", LC_ALL="C")
        for case in manifest["cases"]:
            with self.subTest(case=case["id"]), tempfile.TemporaryDirectory(prefix="uha-dictionary-") as td:
                work = Path(td)
                data = generate(case["generator"]) if "generator" in case else default_data
                self.assertEqual(hashlib.sha256(data).hexdigest(), case.get("input_sha256", manifest["input_sha256"]))
                source = work / case.get("member", "mixed.bin")
                source.write_bytes(data)
                source.chmod(0o644)
                os.utime(source, (manifest["fixed_mtime"], manifest["fixed_mtime"]))
                reference = (FIXTURES / (case["id"] + ".uha")).read_bytes()
                self.assertEqual(hashlib.sha256(reference).hexdigest(), case["archive_sha256"])
                result = subprocess.run([str(BINARY), "a", "--metadata=off", "-d0", *case["options"], "archive.uha", source.name],
                                        cwd=work, env=env, input=b"", capture_output=True, timeout=30)
                self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
                actual = parse_archive((work / "archive.uha").read_bytes())
                self.assertEqual({k: actual.header[k] for k in case["expected_header"]}, case["expected_header"])
                self.assertTrue(compare_archives(parse_archive(reference), actual)["normalized_archive_equal"])


if __name__ == "__main__":
    if len(sys.argv) > 1:
        BINARY = Path(sys.argv.pop(1)).resolve()
    unittest.main()
