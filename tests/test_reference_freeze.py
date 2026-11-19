"""A reference freeze must fail closed on incomplete or stale evidence."""
import copy
import hashlib
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from freeze_reference import validate_exact_report, validate_identity, verify
import test_original_parity as harness
from test_full_path_compat import accepted_path_difference


class FreezeTests(unittest.TestCase):
    def test_supplementary_inputs_and_tools_affect_identity(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td); binary = root/"binary"; binary.write_bytes(b"exe")
            paths = ("tests/fixtures/cli-selection/manifest.json", "corpus/input/a",
                     "corpus/archives/a.uha", "tools/ghidra/organize_exports.py")
            for name in paths:
                p = root/name; p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(b"first")
            with patch.object(harness, "ROOT", root):
                before = harness.provenance(binary, binary, binary)
                for name in paths:
                    with self.subTest(name=name):
                        p = root/name; p.write_bytes(b"changed")
                        after = harness.provenance(binary, binary, binary)
                        self.assertNotEqual(before["source_tree_sha256"], after["source_tree_sha256"])
                        p.write_bytes(b"first")

    def test_full_path_requires_each_distinct_decoding_direction(self):
        row = self.valid()[0]["cases"][0]
        row["comparison"].update(regions={n:{"equal":True} for n in ("payload", "crc_table", "attributes")},
                                  header_differences={})
        self.assertTrue(accepted_path_difference(row))
        row["decoding"] = [row["decoding"][0]]*4
        self.assertFalse(accepted_path_difference(row))

    def test_identity_rejects_changed_oracle(self):
        report, _ = self.valid()
        report["provenance"]["executables"].update(original={"sha256":"original"}, runner={"sha256":"runner"})
        expected = copy.deepcopy(report["provenance"]["executables"])
        for key in ("original", "runner"):
            with self.subTest(key=key):
                changed = copy.deepcopy(report)
                changed["provenance"]["executables"][key]["sha256"] = "changed"
                with self.assertRaises(ValueError):
                    validate_identity(changed, "source", "binary", expected)

    def valid(self):
        manifest = {"cases": [{"id": "case"}]}
        report = {"completion": "complete", "manifest": {"sha256": "manifest",
                  "full_manifest_selected": True, "selected_cases": ["case"]},
                  "provenance": {"source_tree_sha256": "source", "executables": {"native": {"sha256": "binary"}}},
                  "cases": [{"id": "case", "status": "PASS",
                  "comparison": {"normalized_archive_equal": True},
                  "repeatability": {"normalized_archive_equal": True},
                  "header_expectations": {"native": {}, "original": {}, "original_repeat": {}},
                  "decoding": [{"encoder": e, "decoder": d, "passed": True}
                               for e in ("native", "original") for d in ("native", "original")]}]}
        return report, manifest

    def test_complete_evidence(self):
        r, m = self.valid()
        validate_exact_report(r, m, "manifest", "source", "binary")

    def test_incomplete_stale_and_false_positive_reports_fail(self):
        mutations = [lambda r: r.update(completion="running"),
                     lambda r: r["manifest"].update(full_manifest_selected=False),
                     lambda r: r["provenance"].update(source_tree_sha256="old"),
                     lambda r: r["provenance"]["executables"]["native"].update(sha256="old"),
                     lambda r: r["cases"].append(copy.deepcopy(r["cases"][0])),
                     lambda r: r["cases"][0]["comparison"].update(normalized_archive_equal=False),
                     lambda r: r["cases"][0]["repeatability"].update(normalized_archive_equal=False),
                     lambda r: r["cases"][0]["decoding"].pop(),
                     lambda r: r["cases"][0]["decoding"][0].update(passed=False),
                     lambda r: r["cases"][0]["decoding"][0].update(encoder="unknown"),
                     lambda r: r["cases"][0]["header_expectations"]["native"].update(order=3)]
        for mutation in mutations:
            with self.subTest(mutation=mutation):
                r, m = self.valid(); mutation(r)
                with self.assertRaises(ValueError):
                    validate_exact_report(r, m, "manifest", "source", "binary")

    def test_artifact_verification_rejects_changes_missing_files_and_escape(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td)/"bundle"; root.mkdir(); published=Path(td)/"published.json"
            files = ("uharc", "source.tar.gz", "references/gate/case.uha",
                     "reports/expanded.json", "reports/gate.json", "reports/corpus.json",
                     "reports/full_path.json", "reports/checks.json",
                     "logs/regular.log", "logs/sanitizers.log", "logs/clean_rebuild.log")
            for name in files:
                p=root/name; p.parent.mkdir(parents=True,exist_ok=True); p.write_bytes(b"reference")
            artifact=root/"uharc"
            index={"schema_version":1,"exact_cases":1,"references":{"gate/case":"references/gate/case.uha"},
                   "files":{name:hashlib.sha256(b"reference").hexdigest() for name in files}}
            text=json.dumps(index); (root/"baseline.json").write_text(text); published.write_text(text)
            verify(root, published)
            artifact.write_bytes(b"changed")
            with self.assertRaises(ValueError):verify(root, published)
            # Rehashing tampered bytes inside the bundle cannot change the
            # independently published identity supplied by the caller.
            forged=copy.deepcopy(index); forged["files"]["uharc"]=hashlib.sha256(b"changed").hexdigest()
            (root/"baseline.json").write_text(json.dumps(forged))
            with self.assertRaises(ValueError):verify(root, published)
            (root/"baseline.json").write_text(text)
            artifact.unlink()
            with self.assertRaises(ValueError):verify(root, published)
            for path in ("../escape", "/absolute"):
                index["files"]={path:"0"*64}; (root/"baseline.json").write_text(json.dumps(index))
                published.write_text(json.dumps(index))
                with self.assertRaises(ValueError):verify(root, published)


if __name__ == "__main__":
    unittest.main()
