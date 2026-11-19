#!/usr/bin/env python3
"""Portable archive metadata integration and extraction safety regressions."""
import os
import ctypes
from pathlib import Path
import stat
import subprocess
import sys
import tempfile
import unittest
from metadata_test_support import successful_metadata_result

BINARY = str(Path(sys.argv.pop(1)).resolve()) if len(sys.argv) > 1 else None


class MetadataCLI(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix='uha-metadata-cli-')
        self.root = Path(self.tmp.name)
        self.env = {k: v for k, v in os.environ.items()
                    if not k.startswith(('UHA_', 'UHARC_'))}

    def tearDown(self):
        self.tmp.cleanup()

    def run_cli(self, *args, ok=True):
        result = subprocess.run([BINARY, *args], cwd=self.root, env=self.env,
                                input=b'', capture_output=True, timeout=90)
        if ok:
            self.assertTrue(successful_metadata_result(result), (args, result.stdout, result.stderr))
        else:
            self.assertNotEqual(result.returncode, 0, args)
        return result

    def fixture(self):
        app = self.root / 'Demo.app'
        (app / 'Contents' / 'Empty').mkdir(parents=True)
        program = app / 'Contents' / 'Demo'
        program.write_bytes(b'#!/bin/sh\nexit 0\n')
        if os.name != 'nt':
            program.chmod(0o751)
        os.utime(program, ns=(1600000000123456789, 1600000000987654321))
        return app, program

    def test_files_modes_times_and_empty_directories(self):
        app, program = self.fixture()
        before = program.stat()
        self.run_cli('a', '-m0', '-r+', 'test.uha', 'Demo.app')
        self.run_cli('t', 'test.uha')
        self.run_cli('x', '-tout', 'test.uha')
        target = self.root / 'out' / 'Demo.app' / 'Contents' / 'Demo'
        self.assertEqual(program.read_bytes(), target.read_bytes())
        if os.name != 'nt':
            self.assertEqual(stat.S_IMODE(target.stat().st_mode), 0o751)
        self.assertEqual(target.stat().st_mtime_ns, before.st_mtime_ns)
        self.assertTrue((target.parent / 'Empty').is_dir())

    @unittest.skipIf(os.name == 'nt', 'Windows link privilege tested separately')
    def test_links_are_not_followed(self):
        app, program = self.fixture()
        os.link(program, app / 'hardlink')
        os.symlink('Contents/Demo', app / 'launcher')
        os.symlink('missing', app / 'dangling')
        os.symlink('.', app / 'cycle')
        self.run_cli('a', '-m0', '-r+', 'test.uha', 'Demo.app')
        self.run_cli('x', '-tout', 'test.uha')
        target = self.root / 'out' / 'Demo.app'
        for name, value in [('launcher', 'Contents/Demo'), ('dangling', 'missing'), ('cycle', '.')]:
            self.assertTrue((target / name).is_symlink())
            self.assertEqual(os.readlink(target / name), value)
        self.assertEqual((target / 'hardlink').stat().st_ino,
                         (target / 'Contents' / 'Demo').stat().st_ino)

    def test_metadata_only_archive(self):
        (self.root / 'empty' / 'nested').mkdir(parents=True)
        self.run_cli('a', '-m0', '-r+', 'empty.uha', 'empty')
        self.run_cli('t', 'empty.uha')
        self.run_cli('x', '-tout', 'empty.uha')
        self.assertTrue((self.root / 'out' / 'empty' / 'nested').is_dir())

    def test_trailer_damage_fails_before_writing(self):
        self.fixture()
        self.run_cli('a', '-m0', '-r+', 'test.uha', 'Demo.app')
        data = (self.root / 'test.uha').read_bytes()
        for name, body in [('short', data[:-1]), ('damage', data[:-1] + bytes([data[-1] ^ 1]))]:
            (self.root / (name + '.uha')).write_bytes(body)
            self.run_cli('x', '-t' + name, name + '.uha', ok=False)
            self.assertFalse((self.root / name).exists())

    def test_password_with_plain_legacy_header(self):
        self.fixture()
        self.run_cli('a', '-m0', '-r+', '-pwsecret', '-ph-', 'test.uha', 'Demo.app')
        self.run_cli('t', '-pwwrong', 'test.uha', ok=False)
        self.run_cli('x', '-pwsecret', '-tout', 'test.uha')
        self.assertTrue((self.root / 'out' / 'Demo.app' / 'Contents' / 'Empty').is_dir())

    @unittest.skipIf(os.name == 'nt', 'Windows reparse safety tested separately')
    def test_existing_symlink_parent_cannot_redirect_output(self):
        self.fixture()
        self.run_cli('a', '-m0', '-r+', 'test.uha', 'Demo.app')
        (self.root / 'outside').mkdir()
        (self.root / 'out').mkdir()
        os.symlink('../outside', self.root / 'out' / 'Demo.app')
        self.run_cli('x', '-o+', '-tout', 'test.uha', ok=False)
        self.assertEqual(list((self.root / 'outside').iterdir()), [])

    @unittest.skipIf(os.name == 'nt', 'Windows hardlink safety tested separately')
    def test_overwrite_does_not_truncate_external_hardlink(self):
        self.fixture()
        self.run_cli('a', '-m0', '-r+', 'test.uha', 'Demo.app')
        external = self.root / 'outside'
        external.write_bytes(b'keep me')
        destination = self.root / 'out' / 'Demo.app' / 'Contents'
        destination.mkdir(parents=True)
        os.link(external, destination / 'Demo')
        self.run_cli('x', '-o+', '-tout', 'test.uha')
        self.assertEqual(external.read_bytes(), b'keep me')

    @unittest.skipIf(os.name == 'nt', 'Windows hardlink safety tested separately')
    def test_filtered_hardlink_materializes_its_own_contents(self):
        (self.root / 'input').mkdir()
        (self.root / 'input' / 'original').write_bytes(b'archived bytes')
        os.link(self.root / 'input' / 'original', self.root / 'input' / 'alias')
        self.run_cli('a', '-m0', '-r+', 'test.uha', 'input')
        self.run_cli('x', '-tout', 'test.uha', 'alias')
        self.assertEqual((self.root / 'out' / 'input' / 'alias').read_bytes(), b'archived bytes')
        self.assertFalse((self.root / 'out' / 'input' / 'original').exists())

    @unittest.skipIf(os.name == 'nt', 'Windows hardlink safety tested separately')
    def test_skipped_hardlink_target_is_never_used(self):
        (self.root / 'input').mkdir()
        for name in ('one',):
            (self.root / 'input' / name).write_bytes(b'archive')
        os.link(self.root / 'input' / 'one', self.root / 'input' / 'two')
        self.run_cli('a', '-m0', '-pr', 'test.uha', 'input/one', 'input/two')
        (self.root / 'out' / 'input').mkdir(parents=True)
        (self.root / 'out' / 'input' / 'one').write_bytes(b'unrelated')
        self.run_cli('x', '-o-', '-tout', 'test.uha')
        self.assertEqual((self.root / 'out' / 'input' / 'one').read_bytes(), b'unrelated')
        self.assertEqual((self.root / 'out' / 'input' / 'two').read_bytes(), b'archive')
        self.assertNotEqual((self.root / 'out' / 'input' / 'one').stat().st_ino,
                            (self.root / 'out' / 'input' / 'two').stat().st_ino)

    def test_move_rejects_output_as_source_without_deleting_input(self):
        (self.root / 'backup.uha').write_bytes(b'previous archive')
        (self.root / 'document').write_bytes(b'keep source')
        self.run_cli('m', '-m0', '-y', 'backup.uha', 'document', 'backup.uha', ok=False)
        self.assertEqual((self.root / 'backup.uha').read_bytes(), b'previous archive')
        self.assertEqual((self.root / 'document').read_bytes(), b'keep source')

    @unittest.skipIf(os.name == 'nt', 'Windows symlink privilege tested separately')
    def test_flat_creation_refuses_to_break_symbolic_links(self):
        (self.root / 'input').mkdir()
        (self.root / 'input' / 'target').write_bytes(b'bytes')
        os.symlink('input/target', self.root / 'link')
        self.run_cli('a', '-m0', '-p-', 'test.uha', 'link', 'input/target', ok=False)
        self.assertFalse((self.root / 'test.uha').exists())

    def test_legacy_mode_has_no_extension(self):
        (self.root / 'file').write_bytes(b'legacy payload')
        self.run_cli('a', '-m0', '--metadata=off', 'test.uha', 'file')
        self.assertNotIn(b'UHAMETA\0', (self.root / 'test.uha').read_bytes())
        self.run_cli('x', '-tout', 'test.uha')
        self.assertEqual((self.root / 'out' / 'file').read_bytes(), b'legacy payload')

    def test_metadata_with_every_codec(self):
        (self.root / 'file').write_bytes(b'codec metadata test\0' * 100)
        for mode in ('-m0', '-mr', '-mw', '-mz', '-mx', '-m1', '-m2', '-m3'):
            with self.subTest(mode=mode):
                archive = mode[1:] + '.uha'
                self.run_cli('a', mode, archive, 'file')
                self.run_cli('t', archive)
                self.run_cli('x', '-t' + mode[1:], archive)
                self.assertEqual((self.root / mode[1:] / 'file').read_bytes(),
                                 (self.root / 'file').read_bytes())

    @unittest.skipUnless(sys.platform == 'darwin' or sys.platform.startswith('linux'),
                         'Native xattrs need macOS or Linux')
    def test_binary_and_empty_extended_attributes(self):
        source = self.root / 'file'
        source.write_bytes(b'file data')
        attributes = {'user.uharc.binary': b'\x00\xff\x01extended data', 'user.uharc.empty': b''}
        if sys.platform == 'darwin':
            attributes['com.apple.ResourceFork'] = b'resource fork\x00\xff'
            lib = ctypes.CDLL(None, use_errno=True)
            lib.setxattr.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_void_p,
                                     ctypes.c_size_t, ctypes.c_uint32, ctypes.c_int]
            lib.getxattr.argtypes = lib.setxattr.argtypes
            lib.getxattr.restype = ctypes.c_ssize_t
            def set_attr(path, name, value):
                buf = ctypes.create_string_buffer(value)
                self.assertEqual(lib.setxattr(os.fsencode(path), name.encode(), buf, len(value), 0, 0), 0)
            def get_attr(path, name):
                n = lib.getxattr(os.fsencode(path), name.encode(), None, 0, 0, 0)
                self.assertGreaterEqual(n, 0)
                buf = ctypes.create_string_buffer(n or 1)
                self.assertEqual(lib.getxattr(os.fsencode(path), name.encode(), buf, n, 0, 0), n)
                return buf.raw[:n]
        else:
            set_attr, get_attr = os.setxattr, os.getxattr
        for name, value in attributes.items():
            set_attr(source, name, value)
        self.run_cli('a', '-m0', 'test.uha', 'file')
        self.run_cli('x', '-tout', 'test.uha')
        for name, value in attributes.items():
            self.assertEqual(get_attr(self.root / 'out' / 'file', name), value)


if __name__ == '__main__':
    unittest.main()
