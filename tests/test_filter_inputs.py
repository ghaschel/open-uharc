"""Verify that parity media fixtures activate or bypass the intended filters."""
import ctypes
import os
from pathlib import Path
import shlex
import subprocess
import tempfile
import unittest

from parity_inputs import generate

ROOT = Path(__file__).resolve().parent.parent


class FilterInputTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temporary = tempfile.TemporaryDirectory(prefix="uha-filter-inputs-")
        cls.addClassCleanup(cls.temporary.cleanup)
        output = Path(cls.temporary.name) / "filter.so"
        command = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run([*command, "-shared", "-fPIC", "-std=c99", str(ROOT / "src/filter.c"), "-o", str(output)],
                       check=True, capture_output=True, timeout=60)
        cls.library = ctypes.CDLL(str(output))
        for name in ("uha_apply_forward_multimedia", "uha_restore_multimedia"):
            function = getattr(cls.library, name)
            function.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
            function.restype = None
        for name in ("uha_apply_forward_filter", "uha_restore_filter"):
            function = getattr(cls.library, name)
            function.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_int]
            function.restype = ctypes.c_int

    def test_media_signatures_change_bytes_and_near_misses_bypass(self):
        for spec in (
            {"kind": "wave", "frames": 8192, "channels": 1, "bits": 8},
            {"kind": "wave", "frames": 8192, "channels": 2, "bits": 16},
            {"kind": "bmp", "width": 65, "height": 65},
        ):
            for near in (False, True):
                with self.subTest(spec=spec, near=near):
                    data = generate({**spec, "near_miss": near})
                    buffer = ctypes.create_string_buffer(data, len(data))
                    self.library.uha_apply_forward_multimedia(buffer, len(data))
                    self.assertEqual(buffer.raw == data, near)
                    self.library.uha_restore_multimedia(buffer, len(data))
                    self.assertEqual(buffer.raw, data)

    def test_executable_addresses_change_and_restore_in_both_byte_orders(self):
        for near in (False, True):
            for swap in (0, 1):
                with self.subTest(near=near, swap=swap):
                    data = generate({"kind": "x86", "size": 16384, "near_miss": near})
                    buffer = ctypes.create_string_buffer(data, len(data))
                    matched = self.library.uha_apply_forward_filter(buffer, len(data), swap)
                    self.assertEqual(matched, 0 if near else 1)
                    self.assertEqual(buffer.raw == data, near)
                    self.library.uha_restore_filter(buffer, len(data), swap)
                    self.assertEqual(buffer.raw, data)


if __name__ == "__main__":
    unittest.main()
