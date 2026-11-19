#!/usr/bin/env python3
"""Compare CLI collection regressions with retained original UHARC archives."""
import json
import os
import stat
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from parity_archive import compare_archives, parse_archive, sha256
from test_original_parity import expected_tree, summarize_tree

ROOT = Path(__file__).resolve().parent.parent
BINARY = ROOT / "build/macos-arm64/uharc"
FIXTURES = ROOT / "tests/fixtures/cli-selection"


class SelectionTests(unittest.TestCase):
    @unittest.skipUnless(os.name == "posix", "POSIX permissions")
    def test_legacy_directories_use_umask_without_changing_existing_modes(self):
        for mask in (0o022, 0o027):
            with self.subTest(mask=mask), tempfile.TemporaryDirectory() as td:
                root = Path(td); (root/"a/sub").mkdir(parents=True)
                (root/"a/sub/data").write_bytes(b"contents")
                (root/"output/a").mkdir(parents=True); (root/"output/a").chmod(0o711)
                for args in (["a", "-pr", "-m0", "--metadata=off", "archive.uha", "a/sub/data"],
                             ["x", "-y", "-toutput", "archive.uha"]):
                    result = subprocess.run([str(BINARY), *args], cwd=root, input=b"",
                                            capture_output=True, timeout=30, umask=mask)
                    self.assertEqual(result.returncode, 0, result.stdout+result.stderr)
                self.assertEqual(stat.S_IMODE((root/"output/a").stat().st_mode), 0o711)
                self.assertEqual(stat.S_IMODE((root/"output/a/sub").stat().st_mode), 0o755 & ~mask)

    def test_hidden_names_with_excluded_source_path(self):
        for pattern in (".settings", "./.settings", ".*", "./.*"):
            with self.subTest(pattern=pattern), tempfile.TemporaryDirectory() as td:
                root = Path(td)
                (root/".settings").write_bytes(b"keep my name")
                for args in (["a", "-pe", "-m0", "--metadata=off", "archive.uha", pattern],
                             ["x", "-y", "-toutput", "archive.uha"]):
                    result = subprocess.run([str(BINARY), *args], cwd=root, input=b"",
                                            capture_output=True, timeout=30)
                    self.assertEqual(result.returncode, 0, result.stdout+result.stderr)
                self.assertEqual({p.name:p.read_bytes() for p in (root/"output").iterdir()},
                                 {".settings": b"keep my name"})

    def test_redundant_directory_components_in_legacy_archive(self):
        for name in ("a/./sub/data", "a//sub/data", "./a/sub/data"):
            with self.subTest(name=name), tempfile.TemporaryDirectory() as td:
                root = Path(td); (root/"a/sub").mkdir(parents=True)
                (root/"a/sub/data").write_bytes(b"contents")
                for args in (["a", "-pr", "-m0", "--metadata=off", "archive.uha", name],
                             ["x", "-y", "-toutput", "archive.uha"]):
                    result = subprocess.run([str(BINARY), *args], cwd=root, input=b"",
                                            capture_output=True, timeout=30)
                    self.assertEqual(result.returncode, 0, result.stdout+result.stderr)
                self.assertEqual((root/"output/a/sub/data").read_bytes(), b"contents")

    def test_excluded_paths_reject_colliding_names(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            for name in ("a/same", "b/same"):
                p = root/name; p.parent.mkdir(); p.write_text(name)
            result = subprocess.run([str(BINARY), "a", "-pe", "archive.uha", "a/same", "b/same"],
                                    cwd=root, capture_output=True, input=b"", timeout=30)
            self.assertNotEqual(result.returncode, 0)
            self.assertFalse((root/"archive.uha").exists())

    def test_empty_directories_are_rooted_and_flat_extraction_omits_them(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            archive = FIXTURES / "empty-directory-on.uha"
            out = root/"out"; (out/"tree").mkdir(parents=True)
            outside = root/"outside"; outside.mkdir()
            (out/"tree/empty").symlink_to(outside, target_is_directory=True)
            result = subprocess.run([str(BINARY), "x", "-y", "-t"+str(out), str(archive)],
                                    capture_output=True, input=b"", timeout=30)
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(list(outside.iterdir()), [])
            flat = root/"flat"
            result = subprocess.run([str(BINARY), "e", "-y", "-t"+str(flat), str(archive)],
                                    capture_output=True, input=b"", timeout=30)
            self.assertEqual(result.returncode, 0, result.stdout+result.stderr)
            self.assertEqual([p.name for p in flat.iterdir()], ["file.txt"])

    def test_original_collection_fixtures(self):
        manifest = json.loads((FIXTURES / "manifest.json").read_text())
        env = {k:v for k,v in os.environ.items() if not k.startswith(("UHA_", "UHARC_"))}
        env.update(TZ="UTC", LC_ALL="C", LANG="C")
        for case in manifest["cases"]:
            with self.subTest(case=case["id"]), tempfile.TemporaryDirectory(prefix="uha-selection-") as td:
                root = Path(td); inputs = root / "inputs"; inputs.mkdir()
                expected = {}
                for directory in case.get("directories", []):
                    (inputs / directory).mkdir(parents=True, exist_ok=True)
                for name, source in case["files"].items():
                    data = (ROOT / source).read_bytes()
                    self.assertEqual(sha256(data), manifest["input_sha256"][source])
                    p = inputs / name; p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(data)
                    p.chmod(0o644); os.utime(p, (manifest["fixed_mtime"],)*2)
                    for dest, member in case["outputs"].items():
                        if member == name:
                            expected[dest] = {"bytes": len(data), "sha256": sha256(data)}
                ref = (FIXTURES / (case["id"]+".uha")).read_bytes()
                self.assertEqual(sha256(ref), case["archive_sha256"])
                for args in (["a", "--metadata=off", "-d0", *case["options"], "../archive.uha", *case["arguments"]],
                             ["x", "-y", "-d0", "-t../output", "../archive.uha"]):
                    r = subprocess.run([str(BINARY), *args], cwd=inputs, env=env, input=b"", capture_output=True, timeout=60)
                    self.assertEqual(r.returncode, 0, r.stdout+r.stderr)
                reference = parse_archive(ref)
                native = parse_archive((root/"archive.uha").read_bytes())
                comparison = compare_archives(reference, native)
                contract = case.get("comparison", "normalized")
                if contract == "posix-hidden-attribute":
                    # POSIX dotfiles map to DOS H in native; Wibo exposes A only.
                    # Pin the entire differing block, not an ignored region.
                    self.assertEqual(native.regions["attributes"].hex(), case["native_attributes_hex"])
                    self.assertEqual(set(comparison["header_differences"]), {"attributes_checksum"})
                    for region in ("payload", "crc_table", "names"):
                        self.assertTrue(comparison["regions"][region]["equal"])
                elif contract == "canonical-leading-dot":
                    # Native has always removed an initial './' in -pr names.
                    self.assertLessEqual(set(comparison["header_differences"]),
                                         {"names_unpacked_bytes", "names_packed_bytes", "contents_checksum"})
                    for region in ("payload", "crc_table", "attributes"):
                        self.assertTrue(comparison["regions"][region]["equal"])
                else:
                    self.assertEqual(contract, "normalized")
                    self.assertTrue(comparison["normalized_archive_equal"], comparison["header_differences"])
                tree = expected_tree(expected)
                tree["directories"] = case.get("expected_directories", tree["directories"])
                self.assertEqual(summarize_tree(root/"output"), tree)


if __name__ == "__main__":
    if len(sys.argv)>1:
        BINARY = Path(sys.argv.pop(1)).resolve()
    unittest.main()
