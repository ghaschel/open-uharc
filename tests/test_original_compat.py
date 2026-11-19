#!/usr/bin/env python3
"""Cross-test native UHARC against the historical executable using Wibo.

Checks both encoding directions and exact extracted file sets and SHA-256s.
Records archive sizes as a starting point for compression-ratio experiments.
The runner is only needed for the historical executable, never the native one.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parent.parent
MODES = ("m0", "m1", "m2", "m3", "mx", "mz", "mr", "mw")


def hashes(directory):
    return {
        p.relative_to(directory).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
        for p in sorted(directory.rglob("*")) if p.is_file()
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--original", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True, help="Path to Wibo")
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    binary, original, runner = (p.resolve() for p in (args.binary, args.original, args.runner))
    for p in (binary, original, runner):
        if not p.is_file():
            parser.error(f"Missing file: {p}")
    legacy = [str(runner), str(original)]
    if platform.system() == "Darwin" and platform.machine() == "arm64":
        legacy = ["/usr/bin/arch", "-x86_64"] + legacy
    native = [str(binary)]
    env = {k: v for k, v in os.environ.items() if k != "UHARC_OPT" and not k.startswith("UHA_")}
    env["TZ"] = "UTC"

    def run(command, cwd):
        started = time.perf_counter()
        result = subprocess.run(command, cwd=cwd, env=env, input=b"", capture_output=True, timeout=120)
        if result.returncode:
            detail = (result.stdout + result.stderr).decode(errors="replace")
            raise RuntimeError(f"Exit {result.returncode}: {' '.join(command)}\n{detail[-3000:]}")
        return time.perf_counter() - started

    cases = [(f"{shape}_{mode}", shape, [f"-{mode}"])
             for shape in ("single", "solid") for mode in MODES]
    cases += [
        ("solid_m3_password", "solid", ["-m3", "-pwtest42", "-ph+"]),
        ("solid_m3_small_dictionary", "solid", ["-m3", "-md64"]),
        ("solid_mx_no_multimedia", "solid", ["-mx", "-mm-"]),
    ]
    results = []
    with tempfile.TemporaryDirectory(prefix="uha_cross_") as tmp:
        work = Path(tmp)
        for name, shape, options in cases:
            row = {"case": name, "options": options, "status": "FAIL"}
            case = work / name
            inputs = case / "input"
            inputs.mkdir(parents=True)
            sources = [ROOT / "corpus/input/mixed.bin"] if shape == "single" else sorted((ROOT / "corpus/input").glob("*"))
            for source in sources:
                if source.is_file():
                    shutil.copy2(source, inputs / source.name)
            expected = hashes(inputs)
            if not expected:
                raise RuntimeError("Empty input fixture set")
            row["input_bytes"] = sum(p.stat().st_size for p in inputs.iterdir())
            row["input_files"] = len(expected)
            password = [o for o in options if o.startswith("-pw")]
            try:
                for label, encoder, decoder in (("native", native, legacy), ("original", legacy, native)):
                    archive = f"../{label}.uha"
                    row[f"{label}_encode_seconds"] = run(
                        encoder + ["a", *options, "-p-", "-y", "-d0", archive, *sorted(expected)], inputs)
                    arc_path = case / f"{label}.uha"
                    if not arc_path.is_file():
                        raise RuntimeError(f"Missing {label} archive")
                    row[f"{label}_archive_bytes"] = arc_path.stat().st_size
                    run(decoder + ["t", *password, "-d0", archive], inputs)
                    out = case / f"from_{label}"
                    out.mkdir()
                    run(decoder + ["e", *password, "-y", "-o+", "-d0", f"-t../from_{label}", archive], inputs)
                    actual = hashes(out)
                    if actual != expected:
                        missing = sorted(expected.keys() - actual.keys())
                        extra = sorted(actual.keys() - expected.keys())
                        changed = sorted(k for k in expected.keys() & actual.keys() if expected[k] != actual[k])
                        raise RuntimeError(f"{label} -> other decoder mismatch: missing={missing}, extra={extra}, changed={changed}")
                row["archive_delta_bytes"] = row["native_archive_bytes"] - row["original_archive_bytes"]
                row["status"] = "PASS"
                print(f"PASS {name}: native={row['native_archive_bytes']} original={row['original_archive_bytes']} bytes; both directions", flush=True)
            except (RuntimeError, subprocess.TimeoutExpired) as exc:
                row["error"] = str(exc)
                print(f"FAIL {name}: {exc}", flush=True)
            results.append(row)
    passed = sum(r["status"] == "PASS" for r in results)
    report = {
        "native_sha256": hashlib.sha256(binary.read_bytes()).hexdigest(),
        "original_sha256": hashlib.sha256(original.read_bytes()).hexdigest(),
        "platform": platform.platform(),
        "cases": results, "passed": passed, "total": len(results),
        "notes": "Timings are single runs; original runs through Wibo/Rosetta and are not native speed comparisons. Corpus is upstream's small reference corpus, not a broad compression benchmark.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"Compatibility: {passed}/{len(results)} cases passed ({2 * passed} encoding directions)")
    return 0 if passed == len(results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
