#!/usr/bin/env python3
"""LZ78 regression vectors from UHARC 0.6b, plus optional cross-encoding.

Offline runs extract committed original archives and compare every file byte.
With --original/--runner, original UHARC also extracts each native archive.
--refresh-fixtures deliberately regenerates the reference vectors with the
original executable, never with the implementation under test.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent.parent
FIXTURES = ROOT / "tests/fixtures/lz78"


def noise(n, alphabet=256):
    """Fixed LCG, independent of Python's random module/version."""
    state = 0x12345678
    data = bytearray()
    for _ in range(n):
        state = (1664525 * state + 1013904223) & 0xffffffff
        data.append((state >> 24) % alphabet)
    return bytes(data)


def cases():
    data = [
        ("one", 1, {"data.bin": b"\xff"}),
        ("equal_size", 1, {"data.bin": b"AAA"}),
        ("kwkwk", 1, {"data.bin": b"ABABABA" * 100}),
        ("alphabet", 1, {"data.bin": bytes(range(256)) * 30}),
        ("random", 32, {"data.bin": noise(65536)}),
        ("long_phrase", 32, {"data.bin": b"ABC" * 150000}),
        ("mixed", 32, {"data.bin": (ROOT / "corpus/input/mixed.bin").read_bytes()}),
        ("solid", 4, {"a.bin": noise(10000, 8), "b.bin": b"hi!" * 9000, "empty": b""}),
        ("empty", 1, {"empty": b""}),
        ("embedded_runs", 4, {"data.bin": noise(4096, 8) + b"A" * 300 + b"B" * 1000 +
                              noise(4096) + b"Z" * 70145 + b"CDE" * 7000}),
    ]
    # Run-length prefix transitions in 0x427800 / 0x427e20.
    for length in (255, 256, 257, 511, 512, 4607, 4608, 70143, 70144, 70145):
        data.append((f"run_{length}", 1, {"data.bin": b"\x91" * length}))
    # Low-entropy noise fills dictionaries rather than immediately resetting
    # them as incompressible bytes do. Exercise all six header orders.
    prune = noise(400000, 8)
    for kb in (1, 2, 4, 8, 16, 32):
        data.append((f"prune_{kb}", kb, {"data.bin": prune}))
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--original", type=Path)
    parser.add_argument("--runner", type=Path)
    parser.add_argument("--refresh-fixtures", action="store_true")
    args = parser.parse_args()
    native = [str(args.binary.resolve())]
    original = None
    if args.original and args.runner:
        original = [str(args.runner.resolve()), str(args.original.resolve())]
        if platform.system() == "Darwin" and platform.machine() == "arm64":
            original = ["/usr/bin/arch", "-x86_64"] + original
    elif args.original or args.runner or args.refresh_fixtures:
        parser.error("--original and --runner are required together")
    env = {k: v for k, v in os.environ.items() if k != "UHARC_OPT" and not k.startswith("UHA_")}

    def run(command, cwd):
        p = subprocess.run(command, cwd=cwd, env=env, input=b"", capture_output=True, timeout=60)
        if p.returncode:
            raise AssertionError((p.stdout + p.stderr).decode(errors="replace")[-1200:])

    def extract(command, archive, case, dest, expected):
        dest.mkdir()
        run(command + ["e", "-y", "-o+", f"-t{os.path.relpath(dest, case)}", os.path.relpath(archive, case)], case)
        got = {p.relative_to(dest).as_posix(): p.read_bytes() for p in dest.rglob("*") if p.is_file()}
        if got != expected:
            raise AssertionError("Extracted file set or bytes differ from original input")

    if args.refresh_fixtures:
        FIXTURES.mkdir(parents=True, exist_ok=True)
        manifest = {"original_sha256": hashlib.sha256(args.original.read_bytes()).hexdigest(), "cases": {}}
    else:
        manifest = json.loads((FIXTURES / "manifest.json").read_text())
    failures = 0
    checks = 0
    with tempfile.TemporaryDirectory(prefix="uha_lz78_") as tmp:
        work = Path(tmp)
        for name, kb, expected in cases():
            case = work / name
            case.mkdir()
            for filename, contents in expected.items():
                (case / filename).write_bytes(contents)
            options = ["a", "-mw", f"-md{kb}", "-mm-", "-p-", "-d0", "-y"]
            reference = FIXTURES / f"{name}.uha"
            if args.refresh_fixtures:
                if reference.exists():
                    reference.unlink()
                generated = case / "original.uha"
                run(original + options + [generated.name, *sorted(expected)], case)
                extract(original, generated, case, case / "oracle", expected)
                reference.write_bytes(generated.read_bytes())
                manifest["cases"][name] = {
                    "archive_sha256": hashlib.sha256(reference.read_bytes()).hexdigest(),
                    "input_sha256": {k: hashlib.sha256(v).hexdigest() for k, v in expected.items()},
                }
            saved = manifest["cases"][name]
            assert hashlib.sha256(reference.read_bytes()).hexdigest() == saved["archive_sha256"]
            assert {k: hashlib.sha256(v).hexdigest() for k, v in expected.items()} == saved["input_sha256"]
            local_reference = case / "original.uha"
            local_reference.write_bytes(reference.read_bytes())
            # Each direction runs independently so encoder failures cannot hide
            # a broken decoder (or vice versa).
            for direction in ("decode_original", "encode_native"):
                checks += 1
                try:
                    if direction == "decode_original":
                        extract(native, local_reference, case, case / "from_original", expected)
                    else:
                        archive = case / "native.uha"
                        run(native + options + [archive.name, *sorted(expected)], case)
                        extract(native, archive, case, case / "roundtrip", expected)
                        if original:
                            extract(original, archive, case, case / "from_native", expected)
                        if name == "long_phrase" and archive.stat().st_size > 10000:
                            raise AssertionError("Repetitive input was stored instead of compressed")
                    print(f"PASS {name} {direction}", flush=True)
                except (AssertionError, subprocess.TimeoutExpired) as exc:
                    failures += 1
                    print(f"FAIL {name} {direction}: {exc}", flush=True)
    if args.refresh_fixtures:
        (FIXTURES / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"LZ78: {checks - failures}/{checks} checks passed")
    return int(failures != 0)


if __name__ == "__main__":
    raise SystemExit(main())
