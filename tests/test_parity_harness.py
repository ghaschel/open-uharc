"""Regression checks for the comparator and harness failure/reporting behavior."""
import json
from pathlib import Path
import os
import subprocess
import sys
import tempfile
import threading
import unittest
from unittest.mock import patch
import zlib

from parity_archive import compare_archives, compare_bytes, parse_archive
import test_original_parity as harness


ROOT = Path(__file__).resolve().parent.parent


def change_header(raw, start, data):
    header = bytearray(raw[:39])
    for i in range(31):
        header[4 + i] ^= (raw[37] + i * i) & 255
    header[start:start + len(data)] = data
    check = zlib.crc32(header[4:35]) & 65535
    header[37:39] = check.to_bytes(2, "little")
    for i in range(31):
        header[4 + i] ^= ((check & 255) + i * i) & 255
    return bytes(header) + raw[39:]


class ComparatorTests(unittest.TestCase):
    def setUp(self):
        self.raw = (ROOT / "corpus/archives/hello.txt__m3.uha").read_bytes()
        self.archive = parse_archive(self.raw)

    def test_only_creation_fields_and_dependent_mask_are_normalized(self):
        other = parse_archive(change_header(self.raw, 4, b"\x01\x02\x03\x04"))
        result = compare_archives(self.archive, other)
        self.assertFalse(result["exact_archive_equal"])
        self.assertTrue(result["normalized_archive_equal"])
        self.assertFalse(result["header_differences"])

    def test_method_and_attribute_checksum_are_not_hidden(self):
        for offset, value, field in ((10, b"\x00", "order"),
                                      (35, (self.archive.header["attributes_checksum"] ^ 1).to_bytes(2, "little"), "attributes_checksum")):
            with self.subTest(field=field):
                other = parse_archive(change_header(self.raw, offset, value))
                result = compare_archives(self.archive, other)
                self.assertFalse(result["normalized_archive_equal"])
                self.assertTrue(result["payload_equal"])
                self.assertIn(field, result["header_differences"])

    def test_every_stored_region_is_compared(self):
        for name in ("payload", "crc_table", "names", "attributes"):
            with self.subTest(region=name):
                modified = bytearray(self.raw)
                offset = self.archive.offsets[name]
                modified[offset] ^= 1
                result = compare_archives(self.archive, parse_archive(bytes(modified)))
                self.assertFalse(result["normalized_archive_equal"])
                difference = result["regions"][name]
                self.assertEqual(difference["first_difference"], 0)
                self.assertEqual(difference["right_archive_offset"], offset)
                self.assertNotEqual(difference["left_sha256"], difference["right_sha256"])

    def test_region_offsets_remain_independent_when_payload_length_changes(self):
        end = self.archive.offsets["crc_table"]
        modified = self.raw[:end] + b"\x00" + self.raw[end:]
        modified = change_header(modified, 17, (self.archive.header["packed_bytes"] + 1).to_bytes(4, "little"))
        result = compare_archives(self.archive, parse_archive(modified))
        self.assertFalse(result["payload_equal"])
        self.assertEqual(result["regions"]["payload"]["first_difference"], end - 39)
        self.assertTrue(result["regions"]["names"]["equal"])
        self.assertEqual(result["regions"]["names"]["right_offset"], self.archive.offsets["names"] + 1)

    def test_password_protected_regions_are_not_excluded(self):
        raw = (ROOT / "corpus/archives/hello__m1_ph_pw.uha").read_bytes()
        archive = parse_archive(raw)
        self.assertEqual(archive.header["flags"] & 6, 6)
        changed = bytearray(raw)
        changed[39] ^= 1
        result = compare_archives(archive, parse_archive(bytes(changed)))
        self.assertFalse(result["payload_equal"])
        self.assertFalse(result["normalized_archive_equal"])

    def test_rejects_bad_checksum_lengths_and_native_extension(self):
        bad = bytearray(self.raw)
        bad[9] ^= 1
        for raw in (bytes(bad), self.raw[:-1], self.raw + b"extra", b"MZ" + self.raw,
                    change_header(self.raw, 8, bytes([self.archive.header["flags"] | 8])),
                    change_header(self.raw, 21, bytes(3))):
            with self.subTest(raw_length=len(raw)):
                with self.assertRaises(ValueError):
                    parse_archive(raw)

    def test_prefix_length_difference_and_empty_regions(self):
        self.assertEqual(compare_bytes(b"abc", b"abc!")["first_difference"], 3)
        self.assertTrue(compare_bytes(b"", b"")["equal"])
        self.assertFalse(compare_bytes(b"", b"!")["equal"])


class HarnessTests(unittest.TestCase):
    def test_parallel_cases_are_bounded_and_results_stay_ordered(self):
        lock = threading.Lock(); started = threading.Event(); active = 0; peak = 0
        def work(value):
            nonlocal active, peak
            with lock:
                active += 1; peak = max(peak, active)
                if active == 3:started.set()
            if not started.wait(5):raise RuntimeError("Cases did not run independently")
            with lock:active -= 1
            return value
        self.assertEqual(list(harness.ordered_map(work, range(9), 3)), list(range(9)))
        self.assertEqual(peak, 3)
        for jobs in (0, -1, 9):
            with self.assertRaises(ValueError):list(harness.ordered_map(work, [], jobs))

    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.work = Path(self.temporary.name)

    def manifest(self):
        return json.loads(harness.DEFAULT_MANIFEST.read_text())

    def load(self, value, patterns=()):
        path = self.work / "cases.json"
        path.write_text(json.dumps(value))
        return harness.load_cases(path, patterns)

    def test_full_matrix_and_explicit_subset_are_distinguished(self):
        manifest, cases = self.load(self.manifest())
        self.assertEqual(len(cases), 32)
        _, subset = self.load(manifest, ["solid-m3", "empty-*"])
        self.assertEqual(len(subset), 9)
        self.assertEqual(len({c["id"] for c in subset}), 9)

    def test_missing_cases_and_empty_manifest_are_errors(self):
        with self.assertRaises(ValueError):
            self.load(self.manifest(), ["solid-m3", "typo-no-match"])
        manifest = self.manifest()
        manifest["cases"] = []
        with self.assertRaises(ValueError):
            self.load(manifest)

    def test_changed_reference_input_is_not_silently_accepted(self):
        manifest = self.manifest()
        manifest["input_sha256"]["corpus/input/mixed.bin"] = "0" * 64
        with self.assertRaisesRegex(ValueError, "pinned hash"):
            self.load(manifest)

    def test_missing_inputs_duplicate_ids_and_unsafe_members_are_errors(self):
        for failure in ("missing", "duplicate", "unsafe", "empty-inputs", "bad-options", "collision"):
            with self.subTest(failure=failure):
                manifest = self.manifest()
                if failure == "missing":
                    manifest["input_sets"]["single"] = {"missing.txt": "corpus/input/missing-fixture.txt"}
                elif failure == "duplicate":
                    manifest["cases"].append(manifest["cases"][0])
                elif failure == "unsafe":
                    manifest["input_sets"]["single"] = {"../escape.txt": "corpus/input/hello.txt"}
                elif failure == "empty-inputs":
                    manifest["input_sets"]["single"] = {}
                elif failure == "bad-options":
                    manifest["cases"][0]["options"].append("--metadata=on")
                else:
                    manifest["input_sets"]["single"] = {"a/same.txt": "corpus/input/hello.txt", "b/same.txt": "corpus/input/code.c"}
                with self.assertRaises(ValueError):
                    self.load(manifest)

    def test_command_failure_and_timeout_are_recorded(self):
        commands = []
        with self.assertRaises(RuntimeError):
            harness.execute([sys.executable, "-c", "print('diagnostic'); raise SystemExit(7)"],
                            self.work, os.environ, 5, commands)
        self.assertEqual(commands[0]["exit_code"], 7)
        self.assertIn("diagnostic", commands[0]["stdout_tail"])
        with patch.object(harness.subprocess, "run", side_effect=subprocess.TimeoutExpired(["fake"], 1, output=b"partial")):
            with self.assertRaises(RuntimeError):
                harness.execute(["fake"], self.work, os.environ, 1, commands)
        self.assertTrue(commands[1]["timeout"])
        self.assertEqual(commands[1]["stdout_tail"], "partial")

    def test_cli_path_spelling_preserves_logical_input_paths(self):
        self.assertEqual(harness.cli_path("beta/empty.dat", False), "beta/empty.dat")
        self.assertEqual(harness.cli_path("beta/empty.dat", True), "beta\\empty.dat")
        self.assertEqual(harness.cli_path("../archive.uha", True), "..\\archive.uha")

    def test_selection_expectations_are_explicit_and_independent(self):
        manifest = self.manifest()
        case = manifest["cases"][0]
        case.update(options=["-m3", "-pe", "-r+"], arguments=["@selection.lst"],
                    listfiles={"selection.lst": ["*.txt", "!skip.txt"]},
                    outputs={"hello.txt": "hello.txt"})
        manifest["input_sets"][case["inputs"]] = {
            "hello.txt": "corpus/input/hello.txt", "skip.txt": "corpus/input/code.c"}
        manifest["cases"] = [case]
        _, cases = self.load(manifest)
        self.assertEqual([m[2] for m in cases[0]["members"]], ["hello.txt", None])
        for change in ({"outputs": {}}, {"outputs": {"bad": "absent.txt"}},
                       {"arguments": ["-delete"]}, {"arguments": ["../outside/*"]},
                       {"arguments": ["@missing.lst"]},
                       {"listfiles": {"hello.txt": ["hello.txt"]}},
                       {"listfiles": {"selection.lst": ["@nested.lst"]}}):
            with self.subTest(change=change), self.assertRaises(ValueError):
                bad = json.loads(json.dumps(manifest))
                bad["cases"][0].update(change)
                self.load(bad)

    def test_custom_selection_without_explicit_outputs_is_rejected(self):
        manifest = self.manifest()
        manifest["cases"][0]["arguments"] = ["*"]
        with self.assertRaisesRegex(ValueError, "outputs"):
            self.load(manifest)

    def test_directory_expectations_include_empty_ancestors(self):
        self.assertEqual(harness.expected_tree({}, ["tree/empty/nested"]),
                         {"files": {}, "directories": ["tree", "tree/empty", "tree/empty/nested"], "other_entries": []})
        manifest = self.manifest()
        manifest["cases"][0]["directories"] = ["../escape"]
        with self.assertRaises(ValueError):
            self.load(manifest)

    def test_tree_check_detects_extra_files_directories_and_links(self):
        (self.work / "file.txt").write_bytes(b"example")
        tree = harness.summarize_tree(self.work)
        self.assertEqual(tree, harness.expected_tree(tree["files"]))
        (self.work / "extra").mkdir()
        (self.work / "alias").symlink_to("file.txt")
        (self.work / "additional.txt").write_text("unexpected")
        actual = harness.summarize_tree(self.work)
        self.assertNotEqual(tree, actual)
        self.assertEqual(actual["other_entries"], ["alias"])
        self.assertEqual(actual["directories"], ["extra"])

    def test_failure_cannot_count_as_a_passing_case(self):
        _, cases = self.load(self.manifest(), ["single-m3"])
        row = harness.check_case(cases[0], self.work / "case", ["missing-native"],
                                 ["missing-original"], os.environ, 1720000000, 1)
        self.assertEqual(row["status"], "ERROR")
        summary = harness.summarize([row])
        self.assertEqual(summary["PASS"], 0)
        self.assertEqual(summary["ERROR"], 1)
        self.assertEqual(summary["decode_checks_run"], 0)

    def run_controlled_case(self, *, native_differs=False, original_unstable=False, decoder_fails=False, expected_header=None):
        source = ROOT / "corpus/input/hello.txt"
        raw = (ROOT / "corpus/archives/hello.txt__m3.uha").read_bytes()
        case = {"id": "controlled", "group": "unit", "options": ["-m3", "-p-"],
                "members": [("hello.txt", source, "hello.txt", harness.sha256(source.read_bytes()))]}
        if expected_header is not None:
            case["expected_header"] = expected_header
        original_runs, extractions = 0, []

        def command(argv, cwd, env, timeout, commands):
            nonlocal original_runs
            if argv[1] == "a":
                output = raw
                if argv[0] == "original":
                    original_runs += 1
                    if original_unstable and original_runs == 2:
                        output = raw[:39] + bytes([raw[39] ^ 1]) + raw[40:]
                elif native_differs:
                    output = change_header(raw, 10, b"\x00")
                (cwd.parent / "archive.uha").write_bytes(output)
            elif argv[1] == "x":
                extractions.append(argv)
                if decoder_fails and len(extractions) == 1:
                    raise RuntimeError("simulated extraction failure")
                target = cwd / next(a[2:].replace("\\", "/") for a in argv if a.startswith("-t"))
                (target / "hello.txt").write_bytes(source.read_bytes())

        with patch.object(harness, "execute", side_effect=command):
            row = harness.check_case(case, self.work / "controlled", ["native"], ["original"], os.environ, 1720000000, 1)
        self.assertEqual(len(extractions), 4)
        return row

    def test_equal_encoders_and_all_decoders_produce_pass(self):
        row = self.run_controlled_case()
        self.assertEqual(row["status"], "PASS", row)

    def test_equal_bytes_do_not_prove_the_requested_dictionary_was_exercised(self):
        row = self.run_controlled_case(expected_header={"order": 87})
        self.assertEqual(row["status"], "ERROR", row)
        self.assertIn("Expected header", row["error"])
        self.assertTrue(row["comparison"]["normalized_archive_equal"])

    def test_expected_effective_header_is_recorded(self):
        row = self.run_controlled_case(expected_header={"family": 1, "order": 72})
        self.assertEqual(row["status"], "PASS", row)
        self.assertEqual(row["expected_header"], {"family": 1, "order": 72})

    def test_invalid_expected_header_is_rejected(self):
        for expectation in ({"creation_time": 0}, {"order": "87"}, {"order": -1}, {"typo": 1}):
            manifest = self.manifest()
            manifest["cases"][0]["expected_header"] = expectation
            with self.subTest(expectation=expectation), self.assertRaises(ValueError):
                self.load(manifest)

    def test_semantic_difference_fails_even_when_decoding_succeeds(self):
        row = self.run_controlled_case(native_differs=True)
        self.assertEqual(row["status"], "DIFFERENT", row)
        self.assertTrue(all(d["passed"] for d in row["decoding"]))

    def test_unstable_original_cannot_be_a_pass(self):
        row = self.run_controlled_case(original_unstable=True)
        self.assertEqual(row["status"], "UNSTABLE", row)
        self.assertTrue(row["comparison"]["normalized_archive_equal"])

    def test_decoder_failure_remains_an_error_even_when_bytes_match(self):
        row = self.run_controlled_case(decoder_fails=True)
        self.assertEqual(row["status"], "ERROR", row)
        self.assertTrue(row["comparison"]["normalized_archive_equal"])


if __name__ == "__main__":
    unittest.main()
