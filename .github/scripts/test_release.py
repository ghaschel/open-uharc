"""Behavior checks for distribution validation, independent of the Rust packager."""
import hashlib
import struct
import tempfile
import unittest
from unittest.mock import patch
import zipfile
from pathlib import Path
import release

class BundleTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        (self.root / 'docs').mkdir()
        self.documents = {'README.md': b'readme\n', 'FORMAT.md': b'format\n', 'THIRD-PARTY-NOTICES.md': b'notices\n'}
        for name, data in self.documents.items():
            (self.root / ('docs/format.md' if name == 'FORMAT.md' else name)).write_bytes(data)
        pe = bytearray(512)
        pe[:2] = b'MZ'
        struct.pack_into('<I', pe, 60, 128)
        pe[128:134] = b'PE\0\0\x64\x86'
        struct.pack_into('<H', pe, 148, 240)
        struct.pack_into('<H', pe, 152, 0x20b)
        self.binary = bytes(pe)

    def bundle(self, extra=None, binary=None, docs=None):
        path = self.root / 'uharc-v0.1.1-windows-x86_64.zip'
        with zipfile.ZipFile(path, 'w') as archive:
            archive.writestr('uharc.exe', self.binary if binary is None else binary)
            for name, data in (self.documents if docs is None else docs).items():
                archive.writestr(name, data)
            for name, data in (extra or {}).items():
                archive.writestr(name, data)
        return path

    def test_verified_windows_bundle_has_exact_members_and_identity(self):
        path = self.bundle()
        result = release.verify_bundle(path, 'x86_64-pc-windows-msvc', self.root, '0.1.1')
        self.assertEqual(result, {'binary_sha256': hashlib.sha256(self.binary).hexdigest(), 'archive_sha256': hashlib.sha256(path.read_bytes()).hexdigest(), 'members': ['FORMAT.md', 'README.md', 'THIRD-PARTY-NOTICES.md', 'uharc.exe'], 'imports': []})

    def test_unexpected_or_traversing_member_is_rejected(self):
        for name in ['unexpected.dll', '../escape']:
            with self.subTest(name=name), self.assertRaises(ValueError):
                release.verify_bundle(self.bundle({name: b'x'}), 'x86_64-pc-windows-msvc', self.root, '0.1.1')

    def test_wrong_machine_or_document_is_rejected(self):
        wrong = bytearray(self.binary)
        wrong[132:134] = b'\x4c\x01'
        with self.assertRaises(ValueError):
            release.verify_bundle(self.bundle(binary=wrong), 'x86_64-pc-windows-msvc', self.root, '0.1.1')
        with self.assertRaises(ValueError):
            release.verify_bundle(self.bundle(docs={**self.documents, 'README.md': b'stale'}), 'x86_64-pc-windows-msvc', self.root, '0.1.1')

    def test_redistributable_crt_dependency_is_rejected(self):
        pe = bytearray(self.binary) + bytearray(512)
        struct.pack_into('<H', pe, 134, 1)
        struct.pack_into('<I', pe, 272, 0x1000)
        struct.pack_into('<IIII', pe, 400, 512, 0x1000, 512, 512)
        struct.pack_into('<IIIII', pe, 512, 0, 0, 0, 0x1040, 0)
        pe[576:593] = b'VCRUNTIME140.dll\0'
        with self.assertRaisesRegex(ValueError, 'redistributable CRT'):
            release.verify_bundle(self.bundle(binary=pe), 'x86_64-pc-windows-msvc', self.root, '0.1.1')

    def test_wrong_version_is_rejected(self):
        with self.assertRaises(ValueError):
            release.verify_bundle(self.bundle(), 'x86_64-pc-windows-msvc', self.root, '0.2.0')

class PublicationTests(unittest.TestCase):
    def test_public_retry_does_not_reset_latest(self):
        with patch.object(release, 'run') as command:
            release.publish_visibility('v0.1.1', is_draft=False)
        command.assert_not_called()

    def test_verified_draft_becomes_public(self):
        with patch.object(release, 'run') as command:
            release.publish_visibility('v0.2.0', is_draft=True)
        command.assert_called_once_with(['gh', 'release', 'edit', 'v0.2.0', '--draft=false', '--latest'])

if __name__ == '__main__':
    unittest.main()
