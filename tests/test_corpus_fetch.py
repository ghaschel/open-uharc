"""Corpus preparation refuses partial, changed, unexpected or unsafe inputs."""
import hashlib
from pathlib import Path
import tempfile
import unittest
import zipfile

from fetch_parity_corpus import prepare_corpus


class CorpusTests(unittest.TestCase):
    def test_pinned_archive_and_members_and_existing_files(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td); archive = root / "input.zip"
            with zipfile.ZipFile(archive, "w") as z:
                z.writestr("text", b"original input")
            data = b"original input"
            lock = {"archive_bytes": archive.stat().st_size,
                    "archive_sha256": hashlib.sha256(archive.read_bytes()).hexdigest(),
                    "members": {"text": {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest(),
                                         "publisher_md5": hashlib.md5(data).hexdigest()}}}
            out = root / "out"
            prepare_corpus(lock, archive, out)
            self.assertEqual((out / "text").read_bytes(), data)
            (out / "text").write_bytes(b"tampered")
            with self.assertRaises(ValueError):
                prepare_corpus(lock, archive, out)
            self.assertEqual((out / "text").read_bytes(), b"tampered")
            archive.write_bytes(archive.read_bytes()[:-1])
            with self.assertRaises(ValueError):
                prepare_corpus(lock, archive, out)

    def test_unsafe_and_unexpected_archive_members_are_rejected(self):
        for name in ("../escape", "/absolute", "dir/nested", "text"):
            with self.subTest(name=name), tempfile.TemporaryDirectory() as td:
                root = Path(td); archive = root / "input.zip"
                with zipfile.ZipFile(archive, "w") as z:
                    z.writestr(name, b"x")
                lock = {"archive_bytes": archive.stat().st_size,
                        "archive_sha256": hashlib.sha256(archive.read_bytes()).hexdigest(),
                        "members": {name: {"bytes": 1, "sha256": "0" * 64, "publisher_md5": "0" * 32}}}
                with self.assertRaises(ValueError):
                    prepare_corpus(lock, archive, root / "out")
                self.assertFalse((root / "out").exists())


if __name__ == "__main__":
    unittest.main()
