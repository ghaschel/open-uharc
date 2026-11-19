#!/usr/bin/env python3
"""Compare original/native encoder bytes and cross-decode a pinned case manifest.

Exit 0: every selected case passed. Exit 1: differences, unstable references or
execution failures. Exit 2: invalid configuration (including an empty selection).
The original executable and Wibo remain external dependencies.
"""
import argparse
from collections import deque
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime, timezone
import fnmatch
import json
from itertools import islice
import math
import os
from pathlib import Path, PurePosixPath
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import time

from parity_archive import HEADER_FIELDS, NORMALIZED_FIELDS, compare_archives, parse_archive, sha256


ROOT = Path(__file__).resolve().parent.parent
DEFAULT_MANIFEST = ROOT / "tests/fixtures/parity/cases.json"
OPTION = re.compile(r"-(?:m[0123rxzw]|md(?:[0-9]+|[+-])|mm[+-]|ph[+-]|pw[A-Za-z0-9]+|p-|pr|pe|r[+-]|ed[+-]|b[0-9]+)\Z")


def safe_member(name):
    p = PurePosixPath(name)
    if (not name or p.is_absolute() or str(p) != name or
            any(part in (".", "..") or part.startswith(("-", "@", "!")) for part in p.parts) or
            any(c in name for c in "\\:*?[]\x00\r\n")):
        raise ValueError(f"Unsafe or nonliteral input member: {name!r}")
    return name


def validate_selection(case, members):
    """Validate selection commands without inferring their expected result."""
    lists = case.get("listfiles", {})
    for key in ("directories", "output_directories"):
        values = case.get(key, [])
        if not isinstance(values, list):
            raise ValueError(f"{key} must be a list")
        for value in values:
            safe_member(value)
            if key == "directories" and value in members:
                raise ValueError("Directory collides with a staged file")
    if not isinstance(lists, dict):
        raise ValueError("listfiles must be an object")
    for name, items in lists.items():
        safe_member(name)
        if name in members or not isinstance(items, list) or not items:
            raise ValueError("Invalid or colliding listfile")
    def argument(value, allow_list):
        if not isinstance(value, str) or not value:
            raise ValueError("Empty selection argument")
        if value.startswith("@"):
            if not allow_list or value[1:] not in lists:
                raise ValueError("Missing or nested listfile")
            return
        pattern = value[1:] if value.startswith("!") else value
        # CLI masks may contain * and ?, but cannot escape the staging tree.
        safe_member(pattern.replace("*", "star").replace("?", "q"))
    for items in lists.values():
        for value in items:
            argument(value, False)
    if "arguments" in case:
        if not isinstance(case["arguments"], list) or not case["arguments"]:
            raise ValueError("arguments must be a nonempty list")
        for value in case["arguments"]:
            argument(value, True)
    if "arguments" in case or "-pe" in case["options"]:
        if not isinstance(case.get("outputs"), dict) or not case["outputs"]:
            raise ValueError("Custom selections require explicit nonempty outputs")
    outputs = case.get("outputs")
    if outputs is not None:
        if not isinstance(outputs, dict) or not outputs or len(set(outputs.values())) != len(outputs):
            raise ValueError("Invalid outputs mapping")
        for destination, source in outputs.items():
            safe_member(destination)
            if source not in members:
                raise ValueError("Expected output refers to an unstaged member")
    return {source: destination for destination, source in outputs.items()} if outputs is not None else None


def load_cases(path, patterns):
    manifest = json.loads(path.read_text())
    if manifest.get("version") != 1 or not manifest.get("cases"):
        raise ValueError("Expected a nonempty version-1 parity manifest")
    if not isinstance(manifest.get("fixed_mtime"), int):
        raise ValueError("Manifest requires fixed_mtime")
    cases, seen, checked_inputs = [], set(), {}
    for case in manifest["cases"]:
        name = case["id"]
        if not re.fullmatch(r"[a-z0-9][a-z0-9_-]*", name) or name in seen:
            raise ValueError(f"Invalid or duplicate case ID: {name}")
        seen.add(name)
        expected_header = case.get("expected_header", {})
        if not isinstance(expected_header, dict):
            raise ValueError(f"Expected header must be an object: {name}")
        for field, value in expected_header.items():
            if (field not in HEADER_FIELDS or field in NORMALIZED_FIELDS or
                    type(value) is not int or not 0 <= value < (1 << (8 * HEADER_FIELDS[field][1]))):
                raise ValueError(f"Invalid expected header field in {name}: {field}")
        options = case["options"]
        if not isinstance(options, list) or not all(OPTION.fullmatch(o) for o in options):
            raise ValueError(f"Unsupported parity options in {name}")
        if sum(o in ("-p-", "-pr", "-pe") for o in options) != 1:
            raise ValueError(f"Specify exactly one supported path mode (-p-/-pr/-pe): {name}")
        if sum(o in ("-m0", "-m1", "-m2", "-m3", "-mx", "-mz", "-mr", "-mw") for o in options) != 1:
            raise ValueError(f"Specify exactly one codec mode: {name}")
        passwords = [o for o in options if o.startswith("-pw")]
        if len(passwords) > 1:
            raise ValueError(f"Multiple passwords in {name}")
        members = manifest["input_sets"][case["inputs"]]
        if not members:
            raise ValueError(f"Empty input set: {name}")
        selected = validate_selection(case, members)
        mapped, outputs = [], set()
        for member, source in members.items():
            safe_member(member)
            source_path = (ROOT / safe_member(source)).resolve()
            if not source_path.is_relative_to(ROOT) or not source_path.is_file():
                raise ValueError(f"Missing or external fixture: {source}")
            if source not in checked_inputs:
                checked_inputs[source] = sha256(source_path.read_bytes())
            if checked_inputs[source] != manifest["input_sha256"].get(source):
                raise ValueError(f"Input fixture does not match its pinned hash: {source}")
            output = (selected.get(member) if selected is not None else
                      PurePosixPath(member).name if "-p-" in options else member)
            if output is not None and output in outputs:
                raise ValueError(f"Colliding output members in {name}: {output}")
            if output is not None:
                outputs.add(output)
            mapped.append((member, source_path, output, manifest["input_sha256"][source]))
        if case.get("reverse_order", False):
            mapped.reverse()
        cases.append({**case, "members": mapped})
    for pattern in patterns:
        if not any(fnmatch.fnmatchcase(c["id"], pattern) for c in cases):
            raise ValueError(f"Case selector matched nothing: {pattern}")
    selected = [c for c in cases if not patterns or any(fnmatch.fnmatchcase(c["id"], p) for p in patterns)]
    if not selected:
        raise ValueError("No parity cases selected")
    return manifest, selected


def summarize_tree(directory):
    files, directories, other = {}, [], []
    for p in sorted(directory.rglob("*")):
        name = p.relative_to(directory).as_posix()
        if p.is_symlink():
            other.append(name)
        elif p.is_file():
            raw = p.read_bytes()
            files[name] = {"bytes": len(raw), "sha256": sha256(raw)}
        elif p.is_dir():
            directories.append(name)
        else:
            other.append(name)
    return {"files": files, "directories": directories, "other_entries": other}


def expected_tree(files, extra_directories=()):
    dirs = {str(p) for name in files for p in PurePosixPath(name).parents if str(p) != "."}
    for directory in extra_directories:
        dirs.add(directory)
        dirs.update(str(p) for p in PurePosixPath(directory).parents if str(p) != ".")
    return {"files": files, "directories": sorted(dirs), "other_entries": []}


def text_tail(value):
    if isinstance(value, bytes):
        value = value.decode("utf-8", errors="replace")
    return (value or "")[-4000:]


def cli_path(path, original):
    """Spell the same logical relative path for each executable's native CLI."""
    return path.replace("/", "\\") if original else path


def execute(command, cwd, env, timeout, commands):
    row = {"argv": list(map(str, command)), "cwd": str(cwd)}
    commands.append(row)
    start = time.monotonic()
    try:
        result = subprocess.run(command, cwd=cwd, env=env, input=b"", capture_output=True, timeout=timeout)
    except subprocess.TimeoutExpired as error:
        row.update(timeout=True, stdout_tail=text_tail(error.stdout), stderr_tail=text_tail(error.stderr))
        raise RuntimeError(f"Command timed out after {timeout}s: {command}") from error
    finally:
        row["seconds"] = time.monotonic() - start
    row.update(exit_code=result.returncode, stdout_tail=text_tail(result.stdout),
               stderr_tail=text_tail(result.stderr))
    if result.returncode:
        raise RuntimeError(f"Command exited {result.returncode}: {command}; {text_tail(result.stdout + result.stderr)}")
    return result


def check_case(case, directory, native, original, env, fixed_mtime, timeout):
    directory.mkdir()
    inputs = directory / "input"
    inputs.mkdir()
    row = {"id": case["id"], "group": case["group"], "options": case["options"],
           "status": "ERROR", "commands": [], "inputs": [], "decoding": []}
    row["expected_header"] = case.get("expected_header", {})
    row["coverage"] = case.get("coverage", {})
    try:
        expected_files = {}
        for name in case.get("directories", []):
            (inputs / name).mkdir(parents=True, exist_ok=True)
        for member, source, output, expected_hash in case["members"]:
            target = inputs / member
            target.parent.mkdir(parents=True, exist_ok=True)
            data = source.read_bytes()
            if sha256(data) != expected_hash:
                raise ValueError(f"Input changed after manifest validation: {source}")
            target.write_bytes(data)
            target.chmod(0o644)
            os.utime(target, (fixed_mtime, fixed_mtime))
            entry = {"bytes": len(data), "sha256": sha256(data)}
            if output is not None:
                expected_files[output] = entry
            row["inputs"].append({"member": member, "source": source.relative_to(ROOT).as_posix(),
                                  "expected_output": output, "mode": "0644", "mtime": fixed_mtime, **entry})
        expected = expected_tree(expected_files, case.get("output_directories", []))
        row["expected_tree"] = expected
        members = [m[0] for m in case["members"]]
        arguments = case.get("arguments", members)
        row["arguments"] = arguments
        row["listfiles"] = case.get("listfiles", {})
        password = [o for o in case["options"] if o.startswith("-pw")]
        parsed = {}
        row["archives"] = {}
        # Use one pinned logical list rendered identically for both programs.
        # Both collectors accept Windows separators in listfile tokens.
        for name, items in row["listfiles"].items():
            target = inputs / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(("\r\n".join('"' + cli_path(v, True) + '"' for v in items) + "\r\n").encode())
        for label, encoder in (("original", original), ("original_repeat", original), ("native", native)):
            # Same cwd and output name for all three invocations, with fixed input metadata.
            for member in members:
                os.utime(inputs / member, (fixed_mtime, fixed_mtime))
            flags = ["--metadata=off"] if label == "native" else []
            is_original = label != "native"
            command = [*encoder, "a", "-y", "-d0", *flags, *case["options"],
                       cli_path("../archive.uha", is_original),
                       *(cli_path(member, is_original) for member in arguments)]
            execute(command, inputs, env, timeout, row["commands"])
            archive = directory / "archive.uha"
            if not archive.is_file():
                raise ValueError(f"{label} did not produce an archive")
            raw = archive.read_bytes()
            archive.rename(directory / (label + ".uha"))
            parsed[label] = parse_archive(raw)
            header = parsed[label].header
            if header["members"] != len(expected_files) or header["unpacked_bytes"] != sum(f["bytes"] for f in expected_files.values()):
                raise ValueError(f"{label} header does not describe the full expected input set")
            row["archives"][label] = {"bytes": len(raw), "sha256": sha256(raw), "header": header}
        row["repeatability"] = compare_archives(parsed["original"], parsed["original_repeat"])
        row["comparison"] = compare_archives(parsed["original"], parsed["native"])
        row["header_expectations"] = {
            label: {field: {"expected": value, "actual": archive.header[field]}
                    for field, value in row["expected_header"].items() if archive.header[field] != value}
            for label, archive in parsed.items()}
        # Run all four directions even when encoder bytes differ.
        for encoder in ("original", "native"):
            for decoder, executable in (("original", original), ("native", native)):
                destination = directory / f"extract-{encoder}-with-{decoder}"
                destination.mkdir()
                result = {"encoder": encoder, "decoder": decoder, "passed": False}
                row["decoding"].append(result)
                try:
                    archive_argument = cli_path("../" + encoder + ".uha", decoder == "original")
                    target_argument = "-t" + cli_path("../" + destination.name, decoder == "original")
                    execute([*executable, "t", "-d0", *password, archive_argument],
                            inputs, env, timeout, row["commands"])
                    execute([*executable, "x", "-y", "-o+", "-d0", *password,
                             target_argument, archive_argument],
                            inputs, env, timeout, row["commands"])
                    actual = summarize_tree(destination)
                    result["passed"] = actual == expected
                    if not result["passed"]:
                        result["actual_tree"] = actual
                except (OSError, RuntimeError) as error:
                    result["error"] = str(error)
                finally:
                    shutil.rmtree(destination)
        for entry in row["inputs"]:
            target = inputs / entry["member"]
            if sha256(target.read_bytes()) != entry["sha256"] or target.stat().st_mtime != fixed_mtime:
                raise ValueError(f"An encoder/decoder modified input {entry['member']}")
        if any(row["header_expectations"].values()):
            row["error"] = "Expected header settings were not exercised: " + str(row["header_expectations"])
        elif not all(d["passed"] for d in row["decoding"]):
            failed = [f"{d['encoder']} -> {d['decoder']}" for d in row["decoding"] if not d["passed"]]
            row["error"] = "Decoder integrity/extraction checks failed: " + ", ".join(failed)
        elif not row["repeatability"]["normalized_archive_equal"]:
            row["status"] = "UNSTABLE"
        elif not row["comparison"]["normalized_archive_equal"]:
            row["status"] = "DIFFERENT"
        else:
            row["status"] = "PASS"
    except (OSError, ValueError, RuntimeError) as error:
        row["error"] = str(error)
    return row


def provenance(binary, original, runner):
    files = [p for p in (ROOT / "src").rglob("*") if p.is_file()]
    for folder in ("tools/build", "tools/ghidra", "tools/packaging", "tests/fixtures", "corpus/input", "corpus/archives"):
        files += [p for p in (ROOT / folder).rglob("*") if p.is_file() and "__pycache__" not in p.parts]
    files += list((ROOT / "tests").glob("*.py"))
    files += list((ROOT / "tests").glob("*.c"))
    files += [ROOT / name for name in ("Makefile", "Makefile.macos", "research/ghidra/exports/uharc-unpacked-decomp.c")]
    hashes = {p.relative_to(ROOT).as_posix(): sha256(p.read_bytes()) for p in sorted(files) if p.is_file()}
    result = {"platform": platform.platform(), "machine": platform.machine(), "python": sys.version,
              "executables": {key: {"path": str(p), "sha256": sha256(p.read_bytes())}
                              for key, p in (("native", binary), ("original", original), ("runner", runner))},
              "source_tree_sha256": sha256(json.dumps(hashes, sort_keys=True).encode()),
              "source_files": hashes, "git_revision": None,
              "build_note": "Source and build definitions fingerprinted; executable hash identifies the actual tested build. Compiler invocation is not inferred from the binary."}
    if (ROOT / ".git").exists():
        r = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "HEAD"], capture_output=True, text=True)
        if r.returncode == 0:
            result["git_revision"] = r.stdout.strip()
            status = subprocess.run(["git", "-C", str(ROOT), "status", "--porcelain"], capture_output=True, text=True)
            result["git_dirty"] = bool(status.stdout.strip()) if status.returncode == 0 else None
    return result


def summarize(rows):
    counts = {status: sum(r["status"] == status for r in rows) for status in ("PASS", "DIFFERENT", "UNSTABLE", "ERROR")}
    counts.update(completed=len(rows),
                  payload_equal=sum(r.get("comparison", {}).get("payload_equal", False) for r in rows),
                  stable_original=sum(r.get("repeatability", {}).get("normalized_archive_equal", False) for r in rows),
                  decode_checks_passed=sum(d["passed"] for r in rows for d in r["decoding"]),
                  decode_checks_run=sum(len(r["decoding"]) for r in rows))
    counts["decoding_directions"] = {
        f"{encoder}_to_{decoder}": {
            "passed": sum(d["passed"] for r in rows for d in r["decoding"]
                          if d["encoder"] == encoder and d["decoder"] == decoder),
            "run": sum(1 for r in rows for d in r["decoding"]
                       if d["encoder"] == encoder and d["decoder"] == decoder),
        } for encoder in ("original", "native") for decoder in ("original", "native")
    }
    return counts


def save_report(path, report):
    temporary = path.with_suffix(path.suffix + ".tmp")
    temporary.write_text(json.dumps(report, indent=2) + "\n")
    temporary.replace(path)


def ordered_map(worker, values, jobs):
    """Bound active/retained cases while checkpointing in manifest order."""
    if not 1 <= jobs <= 8:
        raise ValueError("Jobs must be between 1 and 8")
    values = iter(values)
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        pending = deque(pool.submit(worker, value) for value in islice(values, jobs))
        while pending:
            yield pending.popleft().result()
            for value in islice(values, 1):
                pending.append(pool.submit(worker, value))


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--original", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True, help="New JSON path; existing reports are not overwritten")
    parser.add_argument("--artifacts", type=Path, help="New directory for failing cases; defaults beside report")
    parser.add_argument("--manifest", type=Path, default=DEFAULT_MANIFEST)
    parser.add_argument("--case", action="append", default=[], help="Case ID or glob; every selector must match")
    parser.add_argument("--timeout", type=float, default=120)
    parser.add_argument("--jobs", type=int, default=1, help="Independent cases in parallel (1–8; default 1)")
    parser.add_argument("--keep-all", action="store_true", help="Retain passing cases as well as failures")
    parser.add_argument("--reference-dir", type=Path, help="New directory retaining only original archives for offline comparisons")
    parser.add_argument("--build-description", help="Caller-supplied compiler/build invocation used for the native binary")
    args = parser.parse_args(argv)
    try:
        if not math.isfinite(args.timeout) or args.timeout <= 0:
            raise ValueError("Timeout must be positive and finite")
        if not 1 <= args.jobs <= 8:
            raise ValueError("Jobs must be between 1 and 8")
        manifest, cases = load_cases(args.manifest, args.case)
        binary, original, runner = (p.resolve() for p in (args.binary, args.original, args.runner))
        for p in (binary, original, runner):
            if not p.is_file():
                raise ValueError(f"Missing executable: {p}")
        if sha256(original.read_bytes()) not in manifest["original_sha256"]:
            raise ValueError("Original executable does not match a pinned manifest hash")
        if sha256(runner.read_bytes()) != manifest["runner_sha256"]:
            raise ValueError("Wibo does not match the pinned manifest hash; review/update the manifest for this runner")
        report_path = args.report.resolve()
        artifact_path = (args.artifacts or report_path.with_suffix(".artifacts")).resolve()
        if report_path.exists() or artifact_path.exists():
            raise ValueError("Report/artifact destination already exists; choose new paths")
        if args.reference_dir and args.reference_dir.exists():
            raise ValueError("Reference destination already exists; choose a new path")
    except (OSError, ValueError, KeyError, TypeError) as error:
        parser.error(str(error))
    native, legacy = [str(binary)], [str(runner), str(original)]
    if platform.system() == "Darwin" and platform.machine() == "arm64":
        legacy = ["/usr/bin/arch", "-x86_64", *legacy]
    env = {k: v for k, v in os.environ.items() if not k.startswith(("UHARC_", "UHA_"))}
    env.update(TZ="UTC", LC_ALL="C", LANG="C")
    report_path.parent.mkdir(parents=True, exist_ok=True)
    artifact_path.mkdir(parents=True)
    if args.reference_dir:
        args.reference_dir.mkdir(parents=True)
    report = {"schema_version": 1, "completion": "running", "started_utc": datetime.now(timezone.utc).isoformat(),
              "provenance": provenance(binary, original, runner),
              "build_description": args.build_description,
              "jobs": args.jobs,
              "manifest": {"path": str(args.manifest.resolve()), "sha256": sha256(args.manifest.read_bytes()),
                           "total_cases": len(manifest["cases"]), "selected_cases": [c["id"] for c in cases],
                           "full_manifest_selected": len(cases) == len(manifest["cases"])},
              "environment": {"TZ": "UTC", "LC_ALL": "C", "LANG": "C", "removed_prefixes": ["UHARC_", "UHA_"]},
              "path_spelling": {"native": "POSIX", "original": "Windows backslashes; same logical relative paths"},
              "normalization": {"header_fields": list(NORMALIZED_FIELDS),
                                "note": "Header XOR mask decoded before comparison; all stored post-header bytes compared unchanged, including password ciphertext and timestamp attributes."},
              "artifacts_directory": str(artifact_path), "cases": []}
    save_report(report_path, report)
    with tempfile.TemporaryDirectory(prefix="uharc-parity-") as temporary:
        def run_case(case):
            return check_case(case, Path(temporary)/case["id"], native, legacy, env,
                              manifest["fixed_mtime"], args.timeout)
        for index, (case, row) in enumerate(zip(cases, ordered_map(run_case, cases, args.jobs)), 1):
            directory = Path(temporary) / case["id"]
            if args.reference_dir and (directory / "original.uha").is_file():
                reference = args.reference_dir / (case["id"] + ".uha")
                shutil.copyfile(directory / "original.uha", reference)
                row["saved_reference"] = str(reference.resolve())
            if args.keep_all or row["status"] != "PASS":
                destination = artifact_path / case["id"]
                shutil.move(str(directory), destination)
                row["artifacts"] = str(destination)
                row["replay_cwd"] = str(destination / "input")
                row["replay_note"] = "Commands record their original temporary cwd; replay them from replay_cwd. Archive and extraction arguments are relative to that directory."
                (destination / "case.json").write_text(json.dumps(row, indent=2) + "\n")
            else:
                shutil.rmtree(directory)
            report["cases"].append(row)
            report["summary"] = summarize(report["cases"])
            save_report(report_path, report)
            regions = row.get("comparison", {}).get("regions", {})
            differences = ", ".join(n for n, r in regions.items() if not r["equal"])
            print(f"[{index}/{len(cases)}] {row['status']} {case['id']}" +
                  (f" — {differences}" if differences else "") +
                  (f" — {row['error']}" if "error" in row else ""), flush=True)
    report["completion"] = "complete"
    report["finished_utc"] = datetime.now(timezone.utc).isoformat()
    save_report(report_path, report)
    print(json.dumps(report["summary"], sort_keys=True), flush=True)
    print(f"Report: {report_path}\nRetained cases: {artifact_path}")
    return 0 if report["summary"]["PASS"] == len(cases) else 1


if __name__ == "__main__":
    raise SystemExit(main())
