"""Pin portable generator bytes and reject accidental reference rewrites."""
import hashlib
import json
from pathlib import Path
import struct
import tempfile
import unittest

from parity_inputs import generate, write_pinned


class ParityInputTests(unittest.TestCase):
    def test_manifest_source_hash_order_is_stable(self):
        from parity_inputs import pin_source_hashes
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / "a").write_bytes(b"a")
            (root / "b").write_bytes(b"b")
            hashes = pin_source_hashes({"case": {"first": "b", "second": "a", "third": "b"}}, root)
            self.assertEqual(list(hashes), ["a", "b"])
            self.assertEqual(hashes["a"], hashlib.sha256(b"a").hexdigest())

    def test_solid_ties_include_identical_and_distinct_equal_length_contents(self):
        root = Path(__file__).resolve().parent.parent
        manifest = json.loads((root / "tests/fixtures/parity/expanded.json").read_text())
        for case in manifest["cases"]:
            if case["group"] != "solid-ties":
                continue
            with self.subTest(case=case["id"]):
                sources = [s for s in manifest["input_sets"][case["inputs"]].values()
                           if s in manifest["generated_inputs"] and manifest["generated_inputs"][s]["bytes"]]
                self.assertEqual(len({manifest["generated_inputs"][s]["bytes"] for s in sources}), 1)
                hashes = [manifest["input_sha256"][s] for s in sources]
                self.assertGreater(len(set(hashes)), 1, "Identical-only ties cannot expose swapped payloads")
                self.assertGreater(len(hashes), len(set(hashes)), "Keep identical members too")

    def test_cycle_and_repeat_have_exact_boundary_lengths(self):
        self.assertEqual(generate({"kind": "cycle", "size": 260}), bytes(range(256)) + b"\0\1\2\3")
        self.assertEqual(generate({"kind": "repeat", "size": 7, "hex": "414243"}), b"ABCABCA")
        self.assertEqual(generate({"kind": "repeat", "size": 0, "hex": "ff"}), b"")

    def test_noise_is_seeded_and_prefix_stable(self):
        spec = {"kind": "noise", "size": 63, "seed": 7}
        expected = hashlib.sha256(struct.pack("<QQ", 7, 0)).digest()
        expected += hashlib.sha256(struct.pack("<QQ", 7, 1)).digest()[:31]
        self.assertEqual(generate(spec), expected)
        self.assertEqual(generate({**spec, "size": 8}), expected[:8])
        self.assertNotEqual(generate({**spec, "seed": 8}), expected)

    def test_media_headers_and_near_misses(self):
        wav = generate({"kind": "wave", "frames": 1024, "channels": 2, "bits": 16})
        self.assertEqual(len(wav), 44 + 4096)
        self.assertEqual(wav[:4], b"RIFF")
        self.assertEqual(struct.unpack_from("<I", wav, 4)[0], len(wav) - 8)
        bmp = generate({"kind": "bmp", "width": 3, "height": 2})
        self.assertEqual(len(bmp), 54 + 24)
        self.assertEqual(struct.unpack_from("<I", bmp, 2)[0], len(bmp))
        near = generate({"kind": "wave", "frames": 1024, "channels": 2, "bits": 16, "near_miss": True})
        self.assertEqual(near[4:], wav[4:])
        self.assertNotEqual(near[:4], wav[:4])

    def test_invalid_parameters_fail(self):
        for spec in ({"kind": "unknown"}, {"kind": "noise", "size": -1},
                     {"kind": "repeat", "size": 1, "hex": ""},
                     {"kind": "wave", "frames": 1, "channels": 3, "bits": 16}):
            with self.subTest(spec=spec), self.assertRaises(ValueError):
                generate(spec)

    def test_existing_generated_input_cannot_be_silently_replaced(self):
        with tempfile.TemporaryDirectory() as td:
            path = Path(td) / "fixture.bin"
            write_pinned(path, b"expected")
            write_pinned(path, b"expected")
            path.write_bytes(b"corrupted")
            with self.assertRaises(ValueError):
                write_pinned(path, b"expected")
            self.assertEqual(path.read_bytes(), b"corrupted")


if __name__ == "__main__":
    unittest.main()
