#!/usr/bin/env python3
"""Freeze or verify the validated macOS C reference; no Git commit is implied."""
import argparse
from datetime import datetime, timezone
import gzip
import hashlib
import io
import json
from pathlib import Path
import shutil
import tarfile
import tempfile

from parity_archive import NORMALIZED_FIELDS
from test_original_parity import ROOT, provenance
from test_full_path_compat import accepted_path_difference


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def validate_identity(report, source, binary, executables=None):
    p = report["provenance"]
    require(p["source_tree_sha256"] == source, "Report describes different source")
    require(p["executables"]["native"]["sha256"] == binary, "Report describes a different binary")
    if executables is not None:
        for key in ("original", "runner"):
            require(p["executables"][key]["sha256"] == executables[key]["sha256"], "Oracle changed")


def validate_exact_report(report, manifest, manifest_hash, source, binary):
    require(report["completion"] == "complete", "Incomplete report")
    validate_identity(report, source, binary)
    ids = [c["id"] for c in manifest["cases"]]
    require(ids and len(ids) == len(set(ids)), "Invalid manifest case set")
    require(report["manifest"]["sha256"] == manifest_hash, "Changed manifest")
    require(report["manifest"]["full_manifest_selected"], "Partial selection")
    require(report["manifest"]["selected_cases"] == ids, "Wrong selected case set")
    require([r["id"] for r in report["cases"]] == ids, "Missing, duplicate or reordered cases")
    directions = {(e, d) for e in ("native", "original") for d in ("native", "original")}
    for r in report["cases"]:
        require(r["status"] == "PASS" and r["comparison"]["normalized_archive_equal"]
                and r["repeatability"]["normalized_archive_equal"], "Unmatched/unstable archive: " + r["id"])
        require(not any(r["header_expectations"].values()), "Unexercised header option")
        require(len(r["decoding"]) == 4 and all(d["passed"] for d in r["decoding"])
                and {(d["encoder"], d["decoder"]) for d in r["decoding"]} == directions,
                "Missing or failing decoding direction")


def checked_path(root, relative):
    p = Path(relative)
    require(not p.is_absolute() and p.parts and not any(x in (".", "..") for x in p.parts), "Unsafe artifact path")
    result = root / p
    require(result.resolve().is_relative_to(root.resolve()), "Artifact escapes baseline")
    return result


def verify(root, published_index):
    raw = (root / "baseline.json").read_bytes()
    require(raw == published_index.read_bytes(), "Baseline differs from independently published index")
    index = json.loads(raw)
    require(index["schema_version"] == 1 and index["files"], "Invalid baseline index")
    required = {"uharc", "source.tar.gz"}
    required.update("reports/"+name+".json" for name in ("expanded", "gate", "corpus", "full_path", "checks"))
    required.update("logs/"+name+".log" for name in ("regular", "sanitizers", "clean_rebuild"))
    require(required <= index["files"].keys(), "Incomplete baseline inventory")
    require(index["exact_cases"] > 0 and len(index["references"]) == index["exact_cases"] and
            len(set(index["references"].values())) == index["exact_cases"], "Incomplete reference set")
    require(set(index["references"].values()) <= index["files"].keys(), "Unhashed reference archive")
    for name, expected in index["files"].items():
        p = checked_path(root, name)
        require(p.is_file() and not p.is_symlink() and digest(p) == expected, "Changed/missing artifact: " + name)
    return index


def snapshot(path, names):
    # Stable metadata makes the snapshot reproducible; source identity is also
    # retained independently as per-file hashes in the comparison reports.
    hashes = {}
    with path.open("wb") as raw, gzip.GzipFile(fileobj=raw, mode="wb", filename="", mtime=0) as gz:
        with tarfile.open(fileobj=gz, mode="w") as tar:
            for name in sorted(names):
                p = ROOT / name
                require(p.is_file() and not p.is_symlink(), "Snapshot requires regular files: " + name)
                data = p.read_bytes(); info = tarfile.TarInfo(name)
                hashes[name] = hashlib.sha256(data).hexdigest()
                info.size = len(data); info.mode = 0o755 if p.stat().st_mode & 0o111 else 0o644
                tar.addfile(info, io.BytesIO(data))
    return hashes


def copy_verified(source, target, expected):
    shutil.copyfile(source, target)
    require(digest(target) == expected, "Artifact changed during copy: " + str(source))


def freeze(args):
    require(not args.output.exists() and not args.index.exists(), "Choose new baseline/index destinations")
    p = provenance(args.binary.resolve(), args.original.resolve(), args.runner.resolve())
    source = p["source_tree_sha256"]; binary = p["executables"]["native"]["sha256"]
    reports = {}; report_bytes = {}
    for suite in ("expanded", "gate", "corpus"):
        path = ROOT / f"tests/fixtures/parity/{suite}.json"
        manifest = json.loads(path.read_text())
        report_bytes[suite] = getattr(args, suite).read_bytes()
        report = json.loads(report_bytes[suite])
        validate_exact_report(report, manifest, digest(path), source, binary)
        for key in ("original", "runner"):
            require(report["provenance"]["executables"][key]["sha256"] == p["executables"][key]["sha256"], "Oracle changed")
        require(p["executables"]["original"]["sha256"] in manifest["original_sha256"] and
                p["executables"]["runner"]["sha256"] == manifest["runner_sha256"], "Unpinned oracle")
        for row in report["cases"]:
            require(digest(Path(row["saved_reference"])) == row["archives"]["original"]["sha256"], "Reference archive changed")
        reports[suite] = report
    report_bytes["full_path"] = args.full_path.read_bytes()
    full = json.loads(report_bytes["full_path"]); validate_identity(full, source, binary, p["executables"])
    expected_full = {f"full-{m}-{s}" for m in ("m0", "mr", "mw", "mz", "mx", "m1", "m2", "m3") for s in ("explicit", "recursive")}
    require(full["completion"] == "complete" and len(full["cases"]) == 16 and
            {r["id"] for r in full["cases"]} == expected_full and
            all(accepted_path_difference(r) for r in full["cases"]), "Full-path interoperability failed")
    report_bytes["checks"] = args.checks.read_bytes()
    checks = json.loads(report_bytes["checks"]); validate_identity(checks, source, binary, p["executables"])
    require(checks["completion"] == "complete" and {r["name"] for r in checks["checks"]} ==
            {"regular", "sanitizers", "clean_rebuild"} and len(checks["checks"]) == 3 and
            all(r["exit_code"] == 0 for r in checks["checks"]), "Required checks did not pass")
    require(checks["rebuilt_binary_sha256"] == binary, "Clean rebuild differs")
    for row in checks["checks"]:
        require(digest(Path(row["log"])) == row["log_sha256"], "Check log changed")

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".freeze-", dir=args.output.parent) as td:
        dest = Path(td) / "reference"; dest.mkdir()
        copy_verified(args.binary, dest / "uharc", binary)
        (dest/"uharc").chmod(0o755)
        names = set(p["source_files"])
        for folder in ("tests/fixtures", "corpus/input", "corpus/archives", "tools/packaging"):
            names.update(f.relative_to(ROOT).as_posix() for f in (ROOT/folder).rglob("*") if f.is_file())
        names.update(("README.md", "THIRD-PARTY-NOTICES.md", "research/ghidra/exports/uharc-unpacked-decomp.c"))
        snapshot_hashes = snapshot(dest / "source.tar.gz", names)
        require(all(snapshot_hashes[name] == value for name, value in p["source_files"].items()),
                "Source changed while snapshotting")
        refs = {}
        for suite, report in reports.items():
            for row in report["cases"]:
                name = f"references/{suite}/{row['id']}.uha"
                target = checked_path(dest, name); target.parent.mkdir(parents=True, exist_ok=True)
                copy_verified(row["saved_reference"], target, row["archives"]["original"]["sha256"])
                refs[f"{suite}/{row['id']}"] = name
        (dest/"reports").mkdir()
        for name in ("expanded", "gate", "corpus", "full_path", "checks"):
            (dest/"reports"/(name+".json")).write_bytes(report_bytes[name])
        (dest/"logs").mkdir()
        for row in checks["checks"]:
            copy_verified(row["log"], dest/"logs"/(row["name"]+".log"), row["log_sha256"])
        index = {"schema_version": 1, "created_utc": datetime.now(timezone.utc).isoformat(),
                 "scope": "macOS ARM64 C reference; finite parity gate; Windows/Linux native testing deferred",
                 "git_revision": p["git_revision"], "provenance": p,
                 "normalization": list(NORMALIZED_FIELDS),
                 "exact_cases": sum(len(r["cases"]) for r in reports.values()),
                 "full_path_interoperability_cases": 16, "references": refs,
                 "source_snapshot_files": snapshot_hashes,
                 "files": {f.relative_to(dest).as_posix(): digest(f) for f in sorted(dest.rglob("*")) if f.is_file()}}
        require(all(index["source_snapshot_files"][name] == value for name, value in p["source_files"].items()),
                "Source changed while freezing")
        text = json.dumps(index, indent=2)+"\n"
        (dest/"baseline.json").write_text(text)
        trusted = Path(td)/"published.json"; trusted.write_text(text)
        verify(dest, trusted)
        dest.rename(args.output)
        args.index.parent.mkdir(parents=True, exist_ok=True); args.index.write_text(text)
    print(f"Frozen {index['exact_cases']} exact cases + 16 full-path cases: {args.output}")


def main():
    parser = argparse.ArgumentParser(description=__doc__); sub = parser.add_subparsers(dest="command", required=True)
    v = sub.add_parser("verify"); v.add_argument("baseline", type=Path)
    v.add_argument("--index", type=Path, required=True, help="Separately published trusted index")
    f = sub.add_parser("create")
    for name in ("binary", "original", "runner", "expanded", "gate", "corpus", "full-path", "checks", "output", "index"):
        f.add_argument("--"+name, type=Path, required=True)
    args = parser.parse_args()
    try:
        if args.command == "verify":
            index = verify(args.baseline, args.index); print(f"Verified {len(index['files'])} reference artifacts")
        else:
            freeze(args)
    except (ValueError, KeyError, OSError, TypeError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
