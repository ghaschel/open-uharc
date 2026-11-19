#!/usr/bin/env python3
"""Compare empty/collection-group containers to saved original UHARC fixtures."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from parity_archive import compare_archives, parse_archive

ROOT = Path(__file__).resolve().parent.parent
FIXTURES = ROOT / "tests/fixtures/container"
BINARY = ROOT / "build/macos-arm64/uharc"


class LegacyContainerTests(unittest.TestCase):
    def check_case(self, case, options):
        manifest = json.loads((FIXTURES / "manifest.json").read_text())
        reference = (FIXTURES / (case["id"] + ".uha")).read_bytes()
        self.assertEqual(hashlib.sha256(reference).hexdigest(), case["archive_sha256"])
        env = {k: v for k, v in os.environ.items() if not k.startswith(("UHA_", "UHARC_"))}
        env.update(TZ="UTC", LC_ALL="C")
        with tempfile.TemporaryDirectory(prefix="uha-container-test-") as td:
            work = Path(td)
            inputs = work / "input"
            inputs.mkdir()
            for name, contents in case["files"].items():
                f = inputs / name
                f.parent.mkdir(parents=True, exist_ok=True)
                f.write_text(contents)
                f.chmod(0o644)
                os.utime(f, (manifest["fixed_mtime"], manifest["fixed_mtime"]))
            result = subprocess.run([str(BINARY), "a", "--metadata=off", "-d0", *options,
                                     "../archive.uha", *case["arguments"]],
                                    cwd=inputs, env=env, input=b"", capture_output=True, timeout=30)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            comparison = compare_archives(parse_archive(reference), parse_archive((work / "archive.uha").read_bytes()))
            self.assertTrue(comparison["normalized_archive_equal"],
                            {"header": comparison["header_differences"],
                             "regions": [n for n, r in comparison["regions"].items() if not r["equal"]]})
            result = subprocess.run([str(BINARY), "x", "-y", "-d0", "-t../output", "../archive.uha"],
                                    cwd=inputs, env=env, input=b"", capture_output=True, timeout=30)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            actual = {p.relative_to(work / "output").as_posix(): p.read_text()
                      for p in (work / "output").rglob("*") if p.is_file()}
            self.assertEqual(actual, case["files"])

    def test_empty_headers_match_original_for_every_mode(self):
        case = json.loads((FIXTURES / "manifest.json").read_text())["cases"][0]
        for mode in ("m0", "mr", "mw", "mz", "mx", "m1", "m2", "m3"):
            with self.subTest(mode=mode):
                self.check_case(case, ["-" + mode, "-p-"])

    def test_directory_tables_follow_collection_groups_and_member_sorting(self):
        for case in json.loads((FIXTURES / "manifest.json").read_text())["cases"][1:]:
            with self.subTest(case=case["id"]):
                self.check_case(case, case["options"])

    def test_full_paths_accept_current_directory_and_equivalent_file_arguments(self):
        for selection in ("file.txt", "./file.txt", "*", "."):
            for metadata in ("on", "off"):
                with self.subTest(selection=selection, metadata=metadata), tempfile.TemporaryDirectory(prefix="uha-full-path-") as td:
                    work = Path(td)
                    inputs = work / "input"
                    inputs.mkdir()
                    (inputs / "file.txt").write_bytes(b"current-directory member\n")
                    env = {k: v for k, v in os.environ.items() if not k.startswith(("UHA_", "UHARC_"))}
                    env.update(TZ="UTC", LC_ALL="C")
                    for arguments in (
                        ["a", "--metadata=" + metadata, "-d0", "-m0", "-pf", "../archive.uha", selection],
                        ["x", "-y", "-d0", "-t../output", "../archive.uha"],
                    ):
                        result = subprocess.run([str(BINARY), *arguments], cwd=inputs, env=env,
                                                input=b"", capture_output=True, timeout=30)
                        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
                    actual = {p.relative_to(work / "output").as_posix(): p.read_bytes()
                              for p in (work / "output").rglob("*") if p.is_file()}
                    expected_path = str(inputs.resolve() / "file.txt").lstrip("/")
                    self.assertEqual(actual, {expected_path: b"current-directory member\n"})


if __name__ == "__main__":
    if len(sys.argv) > 1:
        BINARY = Path(sys.argv.pop(1)).resolve()
    unittest.main()
