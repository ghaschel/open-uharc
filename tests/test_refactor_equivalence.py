#!/usr/bin/env python3
"""Compare two native executables without masking any encoded payload bytes.

Usage: python3 tests/test_refactor_equivalence.py BEFORE AFTER [--report result.json]

The native archive format is solid-only: this checks separate single-member
archives and multi-member solid streams, rather than inventing a non-solid flag.
Only header creation timestamps and their dependent checksums are normalized.
Member timestamps, metadata, encryption, SFX stubs, and full payloads must match.
Neither executable nor generated archives are added to the repository.
"""

import argparse
from collections import Counter
from dataclasses import dataclass
import hashlib
import json
import os
from pathlib import Path
import random
import subprocess
import tempfile
import zlib


ROOT = Path(__file__).resolve().parent.parent
MODES = ("m0", "mr", "mw", "mz", "mx", "m1", "m2", "m3")
FIXED_MTIME = 1720000000


@dataclass(frozen=True)
class Case:
    label: str
    group: str
    switches: tuple
    members: tuple
    environment: tuple = ()


def prepare_inputs(work):
    """Copy meaningful corpus bytes and add deterministic filter/boundary inputs."""
    corpus = {}
    for source in sorted((ROOT / "corpus/input").iterdir()):
        if source.is_file():
            corpus["inputs/" + source.name] = source.read_bytes()
    if not corpus:
        raise ValueError("No corpus/input files found")

    generated = {}
    exe = bytearray((i * 37 + 13) & 255 for i in range(4096))
    exe[:2] = b"MZ"
    exe[6:8] = b"\x10\x00"
    exe[0x18:0x1A] = b"\x40\x00"
    for i in range(16):
        exe[0x40 + 4 * i:0x44 + 4 * i] = (
            (i * 17).to_bytes(2, "little") + (i // 2).to_bytes(2, "little")
        )
    exe[200:205] = b"\xe8\x00\x02\x00\x00"
    exe[300:305] = b"\xe9\xb0\xff\xff\xff"
    generated["filters/program.exe"] = bytes(exe)

    bmp = bytearray(4096)
    bmp[:2] = b"BM"
    bmp[26] = 1
    bmp[28] = 24
    bmp[36:] = bytes((i * 5 + i // 3) & 255 for i in range(36, len(bmp)))
    generated["filters/image.bmp"] = bytes(bmp)

    wav = bytearray(4096)
    wav[:16] = b"RIFF\0\0\0\0WAVEfmt "
    wav[20], wav[22], wav[34] = 1, 2, 16
    wav[36:] = bytes((i * 11) & 255 for i in range(36, len(wav)))
    generated["filters/audio.wav"] = bytes(wav)

    rng = random.Random(241)
    shared = bytes(rng.randrange(256) for _ in range(8192))
    boundaries = {
        "boundaries/empty-first.dat": b"",
        "boundaries/first.bin": shared + b"a" * 4096,
        "boundaries/second.bin": shared + b"b" * 4096,
        "boundaries/empty-last.dat": b"",
    }
    for filename, data in {**corpus, **generated, **boundaries}.items():
        target = work / filename
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        os.utime(target, (FIXED_MTIME, FIXED_MTIME))
    (work / "stub.exe").write_bytes(b"MZ" + bytes(126))
    return tuple(corpus), tuple(generated), tuple(boundaries)


def make_cases(corpus, filters, boundaries):
    cases = []
    for mode in MODES:
        switches = ("-" + mode,)
        for member in corpus:
            cases.append(Case(f"{mode}/{Path(member).name}", "corpus-single", switches, (member,)))
        cases.append(Case(f"{mode}/all-corpus", "corpus-solid", switches, corpus))
        cases.append(Case(f"{mode}/shared-boundaries", "shared-solid", switches, boundaries))
        for member in filters:
            cases.append(Case(f"{mode}/{Path(member).name}", "filter-single", switches, (member,)))
        for header_flag in ("-ph+", "-ph-"):
            cases.append(Case(
                f"{mode}/password/{header_flag}", "password-solid",
                switches + ("-pwsecret42", header_flag), boundaries,
            ))

    cases.extend((
        Case("default/single", "defaults", (), ("inputs/eng.txt",)),
        Case("default/solid", "defaults", (), corpus),
        Case("default/environment", "defaults", (), boundaries,
             (("UHARC_OPT", "-m2 -md32 -mm- -p-"),)),
    ))
    for path_mode in ("-p-", "-pr", "-pf", "-pe"):
        cases.append(Case(f"paths/{path_mode}", "pathnames", ("-m2", path_mode), boundaries))
    for mode in ("mw", "mz", "m2", "mx"):
        for mm in ("-mm-", "-mm+"):
            cases.append(Case(f"{mode}/{mm}", "multimedia-options", ("-" + mode, mm), filters))
    for size in (1, 2, 4, 8, 16, 32):
        cases.append(Case(
            f"mw/md{size}", "lz78-dictionaries", ("-mw", f"-md{size}"),
            ("inputs/random.bin", "inputs/pattern.bin"),
        ))
    for size in ("-", "+", "1", "32", "4096"):
        cases.append(Case(
            f"m2/md{size}", "alz-dictionaries", ("-m2", "-md" + size), boundaries,
        ))
    cases.append(Case("store/sfx", "self-extractor", ("-m0", "-sfxstub.exe"), boundaries))
    return cases


def normalize_header(data):
    """Validate the header, remove wall-clock fields, preserve every other byte."""
    offset = data.find(b"UHA\x06")
    if offset < 0 or len(data) - offset < 39:
        raise ValueError("Missing v0.6 archive header")
    header = bytearray(data[offset:offset + 39])
    seed = header[37]
    for i in range(31):
        header[4 + i] ^= (seed + i * i) & 255
    if zlib.crc32(header[4:35]) & 65535 != int.from_bytes(header[37:39], "little"):
        raise ValueError("Invalid archive header checksum")
    packed = int.from_bytes(header[17:21], "little")
    members = int.from_bytes(header[21:24], "little")
    names = int.from_bytes(header[27:30], "little")
    attrs = int.from_bytes(header[30:33], "little")
    if offset + 39 + packed + 4 * members + names + attrs != len(data):
        raise ValueError("Archive block sizes do not match its length")
    header[4:8] = bytes(4)
    header[37:39] = bytes(2)
    return data[:offset] + bytes(header) + data[offset + 39:], packed


def run(binary, arguments, work, environment, timeout):
    result = subprocess.run(
        [str(binary), *arguments], cwd=work, env=environment,
        input=b"", capture_output=True, timeout=timeout,
    )
    return result.returncode, result.stdout, result.stderr


def summarize_result(result):
    return {
        "exit_code": result[0],
        "stdout": result[1].decode("utf-8", errors="replace"),
        "stderr": result[2].decode("utf-8", errors="replace"),
    }


def check_case(case, binaries, work, base_environment, timeout):
    environment = dict(base_environment)
    environment.update(case.environment)
    suffix = ".exe" if any(s.startswith("-sfx") for s in case.switches) else ".uha"
    archive = work / ("archive" + suffix)
    outcomes = []
    packed_size = 0
    for binary in binaries:
        archive.unlink(missing_ok=True)
        created = run(binary, ["a", *case.switches, archive.name, *case.members],
                      work, environment, timeout)
        if created[0] or not archive.exists():
            raise ValueError(f"{binary}: creation failed: {summarize_result(created)}")
        normalized, packed_size = normalize_header(archive.read_bytes())
        password = [s for s in case.switches if s.startswith("-pw")]
        tested = run(binary, ["t", archive.name, *password], work, environment, timeout)
        if tested[0]:
            raise ValueError(f"{binary}: integrity test failed: {summarize_result(tested)}")
        outcomes.append((created, tested, normalized))
    before, after = outcomes
    if before[:2] != after[:2]:
        raise ValueError("CLI output or exit status differs between executables")
    if before[2] != after[2]:
        first = next((i for i, pair in enumerate(zip(before[2], after[2]))
                      if pair[0] != pair[1]), min(len(before[2]), len(after[2])))
        raise ValueError(
            f"Archive bytes differ at offset {first}; lengths {len(before[2])}/{len(after[2])}; "
            f"SHA256 {hashlib.sha256(before[2]).hexdigest()}/{hashlib.sha256(after[2]).hexdigest()}"
        )
    return {"case": case.label, "group": case.group, "archive_bytes": len(after[2]),
            "payload_bytes": packed_size, "normalized_sha256": hashlib.sha256(after[2]).hexdigest()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--report", type=Path, help="Write machine-readable results to this file")
    parser.add_argument("--timeout", type=float, default=120, help="Per-command timeout in seconds")
    args = parser.parse_args()
    binaries = (args.before.resolve(), args.after.resolve())
    for binary in binaries:
        if not binary.is_file():
            parser.error(f"Executable not found: {binary}")
    environment = {key: value for key, value in os.environ.items()
                   if not key.startswith(("UHA_", "UHARC_"))}
    environment.update({"LC_ALL": "C", "TZ": "UTC"})
    passed, failures = [], []
    with tempfile.TemporaryDirectory(prefix="uha_refactor_equivalence_") as tmp:
        work = Path(tmp)
        cases = make_cases(*prepare_inputs(work))
        print(f"Comparing {len(cases)} archives across all eight modes", flush=True)
        for index, case in enumerate(cases, 1):
            try:
                passed.append(check_case(case, binaries, work, environment, args.timeout))
            except (ValueError, OSError, subprocess.TimeoutExpired) as error:
                failure = {"case": case.label, "error": str(error)}
                failures.append(failure)
                print(f"FAIL {case.label}: {error}", flush=True)
            if index % 20 == 0 or index == len(cases):
                print(f"Checked {index}/{len(cases)}; {len(failures)} divergences/errors", flush=True)
    report = {
        "before": str(binaries[0]), "after": str(binaries[1]),
        "before_sha256": hashlib.sha256(binaries[0].read_bytes()).hexdigest(),
        "after_sha256": hashlib.sha256(binaries[1].read_bytes()).hexdigest(),
        "normalization": "v0.6 header creation timestamp and dependent checksum only",
        "passed": len(passed), "failed": len(failures),
        "groups": dict(Counter(item["group"] for item in passed)),
        "payload_bytes_compared": sum(item["payload_bytes"] for item in passed),
        "cases": passed, "failures": failures,
    }
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"Equivalence: {len(passed)}/{len(cases)} archives; {len(failures)} divergences/errors")
    print(f"Compared {report['payload_bytes_compared']} payload bytes plus all metadata")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
