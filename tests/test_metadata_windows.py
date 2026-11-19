#!/usr/bin/env python3
"""Windows NTFS metadata integration tests; requires a native Windows runtime.

Usage: python tests/test_metadata_windows.py path/to/uharc.exe
Symlink tests skip only when the fixture cannot obtain symlink privilege.
Junction traversal protection does not require that privilege.
"""
import ctypes
from ctypes import wintypes
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

BINARY = str(Path(sys.argv.pop(1)).resolve()) if len(sys.argv) > 1 else None

if os.name == 'nt':
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    security = ctypes.WinDLL('advapi32', use_last_error=True)
    kernel.GetFileAttributesW.argtypes = [wintypes.LPCWSTR]
    kernel.GetFileAttributesW.restype = wintypes.DWORD
    kernel.SetFileAttributesW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD]
    kernel.SetFileAttributesW.restype = wintypes.BOOL
    kernel.CreateFileW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD,
                                  ctypes.c_void_p, wintypes.DWORD, wintypes.DWORD,
                                  wintypes.HANDLE]
    kernel.CreateFileW.restype = wintypes.HANDLE
    kernel.CloseHandle.argtypes = [wintypes.HANDLE]
    kernel.LocalFree.argtypes = [ctypes.c_void_p]
    kernel.LocalFree.restype = ctypes.c_void_p
    security.GetNamedSecurityInfoW.argtypes = [wintypes.LPCWSTR, ctypes.c_int,
        wintypes.DWORD, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p,
        ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
    security.GetNamedSecurityInfoW.restype = wintypes.DWORD
    security.ConvertSecurityDescriptorToStringSecurityDescriptorW.argtypes = [
        ctypes.c_void_p, wintypes.DWORD, wintypes.DWORD,
        ctypes.POINTER(wintypes.LPWSTR), ctypes.c_void_p]
    security.ConvertSecurityDescriptorToStringSecurityDescriptorW.restype = wintypes.BOOL
    security.ConvertStringSecurityDescriptorToSecurityDescriptorW.argtypes = [
        wintypes.LPCWSTR, wintypes.DWORD, ctypes.POINTER(ctypes.c_void_p), ctypes.c_void_p]
    security.ConvertStringSecurityDescriptorToSecurityDescriptorW.restype = wintypes.BOOL
    security.GetSecurityDescriptorDacl.argtypes = [ctypes.c_void_p,
        ctypes.POINTER(wintypes.BOOL), ctypes.POINTER(ctypes.c_void_p),
        ctypes.POINTER(wintypes.BOOL)]
    security.GetSecurityDescriptorDacl.restype = wintypes.BOOL
    security.SetNamedSecurityInfoW.argtypes = [wintypes.LPWSTR, ctypes.c_int,
        wintypes.DWORD, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p]
    security.SetNamedSecurityInfoW.restype = wintypes.DWORD


def descriptor(path):
    value = ctypes.c_void_p()
    result = security.GetNamedSecurityInfoW(str(path), 1, 7, None, None, None, None,
                                            ctypes.byref(value))
    if result:
        raise ctypes.WinError(result)
    text = wintypes.LPWSTR()
    try:
        if not security.ConvertSecurityDescriptorToStringSecurityDescriptorW(
                value, 1, 7, ctypes.byref(text), None):
            raise ctypes.WinError(ctypes.get_last_error())
        return text.value
    finally:
        if text:
            kernel.LocalFree(ctypes.cast(text, ctypes.c_void_p))
        kernel.LocalFree(value)


def protect_dacl(path):
    """Freeze the file's existing DACL without relying on machine-specific SIDs."""
    current = descriptor(path)
    dacl_start = current.index('D:')
    # Replace only the DACL protection flags; retain every original ACE.
    ace_start = current.index('(', dacl_start)
    sddl = current[:dacl_start] + 'D:P' + current[ace_start:]
    value, dacl = ctypes.c_void_p(), ctypes.c_void_p()
    present, defaulted = wintypes.BOOL(), wintypes.BOOL()
    if not security.ConvertStringSecurityDescriptorToSecurityDescriptorW(
            sddl, 1, ctypes.byref(value), None):
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        if not security.GetSecurityDescriptorDacl(value, ctypes.byref(present),
                ctypes.byref(dacl), ctypes.byref(defaulted)):
            raise ctypes.WinError(ctypes.get_last_error())
        result = security.SetNamedSecurityInfoW(str(path), 1, 4 | 0x80000000,
                                                None, None, dacl, None)
        if result:
            raise ctypes.WinError(result)
    finally:
        kernel.LocalFree(value)


@unittest.skipUnless(os.name == 'nt', 'requires native Windows filesystem APIs')
class WindowsMetadata(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix='uha-windows-metadata-')
        self.root = Path(self.tmp.name)
        self.env = {k: v for k, v in os.environ.items()
                    if not k.startswith(('UHA_', 'UHARC_'))}

    def tearDown(self):
        # Clearing readonly is confined to this disposable test fixture.
        for directory, dirs, files in os.walk(self.root, followlinks=False):
            for name in files + dirs:
                path = Path(directory) / name
                if not path.is_symlink():
                    kernel.SetFileAttributesW(str(path), 0x80)
        self.tmp.cleanup()

    def cli(self, *args, ok=True):
        result = subprocess.run([BINARY, *args], cwd=self.root, env=self.env,
                                input=b'', capture_output=True, timeout=120)
        if ok:
            self.assertEqual(result.returncode, 0, (args, result.stdout, result.stderr))
        else:
            self.assertNotEqual(result.returncode, 0, (args, result.stdout, result.stderr))
        return result

    def fixture(self):
        source = self.root / 'source'
        source.mkdir()
        (source / 'file').write_bytes(b'main payload\0\xff')
        return source

    def archive(self):
        self.cli('a', '-m0', '-r+', 'test.uha', 'source')

    def test_unicode_attributes_timestamps_security_and_streams(self):
        source = self.fixture()
        original = source / 'ação-東京-😀'
        (source / 'file').rename(original)
        streams = {'binary': bytes(range(256)), 'empty': b'',
                   'Zone.Identifier': b'[ZoneTransfer]\r\nZoneId=3\r\n'}
        for name, data in streams.items():
            Path(str(original) + ':' + name).write_bytes(data)
        (source / 'empty-directory').mkdir()
        Path(str(source / 'empty-directory') + ':directory-data').write_bytes(b'directory stream')
        protect_dacl(original)
        before_security = descriptor(original)
        os.utime(original, ns=(1600000000123456700, 1600000000987654300))
        before = original.stat()
        attributes = 0x1 | 0x2 | 0x4 | 0x2000  # Explicitly clear archive bit.
        self.assertTrue(kernel.SetFileAttributesW(str(original), attributes))
        self.archive()
        self.cli('x', '-tout', 'test.uha')
        restored = self.root / 'out' / 'source' / original.name
        after = restored.stat()
        self.assertEqual(after.st_mtime_ns, before.st_mtime_ns)
        self.assertEqual(after.st_atime_ns, before.st_atime_ns)
        self.assertEqual(after.st_birthtime_ns, before.st_birthtime_ns)
        self.assertEqual(kernel.GetFileAttributesW(str(restored)) & 0x2027, attributes)
        self.assertEqual(descriptor(restored), before_security)
        self.assertEqual(restored.read_bytes(), b'main payload\0\xff')
        for name, data in streams.items():
            self.assertEqual(Path(str(restored) + ':' + name).read_bytes(), data)
        directory = restored.parent / 'empty-directory'
        self.assertTrue(directory.is_dir())
        self.assertEqual(Path(str(directory) + ':directory-data').read_bytes(), b'directory stream')

    def test_hardlinks_preserved_and_existing_external_hardlink_untouched(self):
        source = self.fixture()
        os.link(source / 'file', source / 'same-file')
        self.archive()
        external = self.root / 'external'
        external.write_bytes(b'unchanged external inode')
        destination = self.root / 'out' / 'source'
        destination.mkdir(parents=True)
        os.link(external, destination / 'file')
        self.cli('x', '-o+', '-tout', 'test.uha')
        self.assertEqual(external.read_bytes(), b'unchanged external inode')
        self.assertTrue(os.path.samefile(destination / 'file', destination / 'same-file'))
        self.assertFalse(os.path.samefile(external, destination / 'file'))

    def test_failed_replacement_preserves_old_file_and_cleans_temporary(self):
        self.fixture()
        self.archive()
        destination = self.root / 'out' / 'source'
        destination.mkdir(parents=True)
        previous = destination / 'file'
        previous.write_bytes(b'previous destination must survive')
        self.assertTrue(kernel.SetFileAttributesW(str(previous), 0x1))
        self.cli('x', '-o+', '-tout', 'test.uha', ok=False)
        self.assertEqual(previous.read_bytes(), b'previous destination must survive')
        self.assertEqual(list(destination.glob('.uha-tmp-*')), [])

    def test_failed_link_replacement_preserves_old_file(self):
        source = self.fixture()
        try:
            os.symlink('../../outside', source / 'link')
        except OSError as error:
            if getattr(error, 'winerror', None) in (5, 1314):
                self.skipTest(f'symlink privilege unavailable: {error.winerror}')
            raise
        self.archive()
        destination = self.root / 'out' / 'source'
        destination.mkdir(parents=True)
        previous = destination / 'link'
        previous.write_bytes(b'previous link destination must survive')
        self.cli('x', '-o+', '-tout', 'test.uha', ok=False)
        self.assertEqual(previous.read_bytes(), b'previous link destination must survive')
        self.assertEqual(list(destination.glob('.uha-tmp-*')), [])

    def test_symlinks_preserve_relative_targets_and_do_not_recurse(self):
        source = self.fixture()
        try:
            os.symlink('file', source / 'link')
            os.symlink('missing', source / 'dangling')
            os.symlink('.', source / 'cycle', target_is_directory=True)
        except OSError as error:
            if getattr(error, 'winerror', None) in (5, 1314):
                self.skipTest(f'symlink privilege unavailable: {error.winerror}')
            raise
        self.archive()
        self.cli('x', '-tout', 'test.uha')
        destination = self.root / 'out' / 'source'
        for name, target in [('link', 'file'), ('dangling', 'missing'), ('cycle', '.')]:
            self.assertTrue((destination / name).is_symlink())
            self.assertEqual(os.readlink(destination / name), target)

    def junction(self, link, target):
        result = subprocess.run(['cmd', '/c', 'mklink', '/J', str(link), str(target)],
                                capture_output=True, timeout=20)
        self.assertEqual(result.returncode, 0, (result.stdout, result.stderr))

    def test_existing_junction_parent_cannot_redirect_output(self):
        self.fixture()
        self.archive()
        outside = self.root / 'outside'
        outside.mkdir()
        (self.root / 'out').mkdir()
        junction = self.root / 'out' / 'source'
        self.junction(junction, outside)
        try:
            self.cli('x', '-o+', '-tout', 'test.uha', ok=False)
            self.assertEqual(list(outside.iterdir()), [])
        finally:
            os.rmdir(junction)

    def test_source_junction_is_rejected_without_traversal(self):
        source = self.fixture()
        outside = self.root / 'outside'
        outside.mkdir()
        (outside / 'secret').write_bytes(b'not selected')
        junction = source / 'junction'
        self.junction(junction, outside)
        try:
            self.cli('a', '-m0', '-r+', 'test.uha', 'source', ok=False)
            self.assertFalse((self.root / 'test.uha').exists())
        finally:
            os.rmdir(junction)


if __name__ == '__main__':
    unittest.main()
