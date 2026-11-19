#!/usr/bin/env python3
"""Regression tests for directory counts, sorted member paths, and metadata limits.

Usage: python3 tests/test_directory_metadata.py path/to/uharc
Optional --runner/--original also test and extract native archives with UHARC 0.6b.
The API boundary checks build only the container writer and its dependencies in a
scratch directory; they need a C compiler, but never create 65,536 disk files.
"""

import argparse
import ctypes
import os
from pathlib import Path
import platform
import shlex
import subprocess
import tempfile
import zlib

ROOT = Path(__file__).resolve().parent.parent
FIXED_MTIME = 1720000000


def header(data):
    result = bytearray(data[:39])
    assert result[:4] == b"UHA\x06", "Missing archive header"
    for i in range(31):
        result[4 + i] ^= (result[37] + i * i) & 255
    assert zlib.crc32(result[4:35]) & 65535 == int.from_bytes(result[37:39], "little")
    return result


def tree(directory):
    return {p.relative_to(directory).as_posix(): p.read_bytes()
            for p in directory.rglob("*") if p.is_file()}


def execute(command, cwd, environment):
    result = subprocess.run(command, cwd=cwd, env=environment, input=b"",
                            capture_output=True, timeout=120)
    assert result.returncode == 0, (
        f"Exit {result.returncode}: {' '.join(map(str, command))}\n"
        + (result.stdout + result.stderr).decode(errors="replace")[-3000:])
    return result


def check_archive(binary, legacy, work, environment, label, files, options, ndirs):
    case = work / label
    inputs = case / "inputs"
    inputs.mkdir(parents=True)
    for name, content in files.items():
        target = inputs / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(content)
        os.utime(target, (FIXED_MTIME, FIXED_MTIME))
    archive = case / "native.uha"
    # Reverse argv order so basename/size/extension sorting cannot accidentally
    # keep the directory table and command ranks aligned.
    arguments = ["*.*"] if "-r+" in options else list(reversed(files))
    execute([str(binary), "a", "-m0", "-y", *options, str(archive),
             *arguments], inputs, environment)
    decoded = header(archive.read_bytes())
    actual_ndirs = int.from_bytes(decoded[11:13], "little")
    assert actual_ndirs == ndirs, f"directory count {actual_ndirs} != {ndirs}"
    assert int.from_bytes(decoded[21:24], "little") == len(files)
    flat = (not any(o in options for o in ("-pr", "-pf", "-pe")) or
            "-pe" in options and "-r+" not in options)
    expected = {Path(name).name if flat else name: value for name, value in files.items()}
    if "-pf" in options:
        expected = {str(inputs.resolve() / name).lstrip("/"): value for name, value in files.items()}
    for decoder_label, decoder in [("native", [str(binary)])] + (
            [("original", legacy)] if legacy else []):
        # UHARC 0.6b treats a leading slash as a switch, so keep command-line
        # archive and target paths relative when invoking either decoder.
        relative_archive = os.path.relpath(archive, inputs)
        execute(decoder + ["t", relative_archive], inputs, environment)
        out = case / decoder_label
        out.mkdir()
        execute(decoder + ["x", "-y", "-o+", f"-t{os.path.relpath(out, inputs)}",
                           relative_archive], inputs, environment)
        actual = tree(out)
        assert actual == expected, (
            f"{decoder_label}: missing={sorted(expected.keys() - actual.keys())[:10]}, "
            f"extra={sorted(actual.keys() - expected.keys())[:10]}, "
            f"changed={[n for n in expected.keys() & actual.keys() if expected[n] != actual[n]][:10]}")


class Member(ctypes.Structure):
    _fields_ = [("arcname", ctypes.c_char_p), ("data", ctypes.c_void_p),
                ("size", ctypes.c_uint32), ("mtime", ctypes.c_uint32),
                ("cmd_rank", ctypes.c_uint32), ("dos_attr", ctypes.c_uint8)]


def writer_library(work, supplied):
    if supplied:
        path = supplied
    else:
        path = work / ("writer.dylib" if platform.system() == "Darwin" else "writer.so")
        sources = ["archive_writer", "crc32", "crypto", "lzp", "lzp_model", "rangecoder"]
        if (ROOT / "src/progress.c").exists():
            sources.append("progress")
        command = shlex.split(os.environ.get("CC", "cc")) + [
            "-shared", "-fPIC", "-std=c99", "-O1", "-I", str(ROOT / "src"),
            *[str(ROOT / f"src/{source}.c") for source in sources], "-o", str(path)]
        execute(command, ROOT, os.environ)
    library = ctypes.CDLL(str(path))
    library.uha_set_path_mode.argtypes = [ctypes.c_int]
    library.uha_archive_wrap_payload.argtypes = [ctypes.POINTER(Member), ctypes.c_int,
        ctypes.c_uint8, ctypes.c_uint8, ctypes.c_void_p, ctypes.c_uint32,
        ctypes.POINTER(ctypes.c_void_p), ctypes.POINTER(ctypes.c_size_t)]
    library.uha_archive_wrap_payload.restype = ctypes.c_int
    return library


def wrap(library, names, mode, expected_rc=0, count=None):
    members = (Member * len(names))()
    for i, name in enumerate(names):
        members[i].arcname = name
        members[i].cmd_rank = i
    library.uha_set_path_mode(mode)
    output = ctypes.c_void_p()
    length = ctypes.c_size_t()
    rc = library.uha_archive_wrap_payload(members, len(names) if count is None else count,
                                          0, 0, None, 0,
                                          ctypes.byref(output), ctypes.byref(length))
    try:
        assert rc == expected_rc, f"writer result {rc} != {expected_rc}"
        if rc:
            assert not output.value, "Failed writer returned an archive"
            return None
        return ctypes.string_at(output, length.value)
    finally:
        if output.value:
            libc = ctypes.CDLL(None)
            libc.free.argtypes = [ctypes.c_void_p]
            libc.free(output)


def check_api_limits(library, binary, work, environment):
    # The count is uint16, so 65,535 unique directories are representable and
    # 65,536 are not. Check the high index byte by listing the accepted archive.
    unique = [f"d{i:05}/f".encode() for i in range(65536)]
    accepted = wrap(library, unique[:-1], 1)
    assert int.from_bytes(header(accepted)[11:13], "little") == 65535
    archive = work / "max-directories.uha"
    archive.write_bytes(accepted)
    listing = execute([str(binary), "l", str(archive)], work, environment).stdout
    assert b"d65534/f" in listing, "Highest directory index did not survive decoding"
    wrap(library, unique, 1, expected_rc=-2)

    # Many files sharing one directory do not exhaust the directory field.
    shared = [f"shared/f{i:05}".encode() for i in range(65536)]
    for mode in (1, 0, -1):
        data = wrap(library, shared, mode)
        assert int.from_bytes(header(data)[11:13], "little") == 1
        assert int.from_bytes(header(data)[21:24], "little") == 65536
        archive = work / f"many-files-{mode}.uha"
        archive.write_bytes(data)
        execute([str(binary), "t", str(archive)], work, environment)

    # String lengths are single-byte, and the file/name sizes are 24-bit.
    wrap(library, [b"d" * 254 + b"/f"], 1)
    wrap(library, [b"d" * 255 + b"/f"], 1, expected_rc=-2)
    wrap(library, [b"f" * 255], 0)
    wrap(library, [b"f" * 256], 0, expected_rc=-2)
    wrap(library, [], 0, expected_rc=-2, count=0x1000000)
    wrap(library, [], 0, expected_rc=-2, count=-1)
    oversized_names = [b"f" * 255] * 65536
    wrap(library, oversized_names, 0, expected_rc=-2)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--runner", type=Path)
    parser.add_argument("--original", type=Path)
    parser.add_argument("--writer-library", type=Path,
                        help="Use an already-built writer library (baseline regression checks)")
    parser.add_argument("--skip-api", action="store_true", help="Run CLI regressions only")
    args = parser.parse_args()
    if bool(args.runner) != bool(args.original):
        parser.error("--runner and --original must be supplied together")
    binary = args.binary.resolve()
    legacy = None
    if args.runner:
        legacy = [str(args.runner.resolve()), str(args.original.resolve())]
        if platform.system() == "Darwin" and platform.machine() == "arm64":
            legacy = ["/usr/bin/arch", "-x86_64", *legacy]
    environment = {k: v for k, v in os.environ.items() if not k.startswith(("UHA_", "UHARC_"))}
    environment.update({"LC_ALL": "C", "TZ": "UTC"})
    failures, passed = [], 0
    with tempfile.TemporaryDirectory(prefix="uha_directories_") as tmp:
        work = Path(tmp)
        cases = []
        for count in (255, 256, 257):
            files = {f"d{i:03}/f{i:03}.txt": (f"member {i}\n" * (1 + i % 5)).encode()
                     for i in range(count)}
            for mode in ("-pr", "-p-", "default"):
                ndirs = 1 if mode == "-p-" else count
                cases.append((f"boundary-{count}-{mode}", files,
                              [] if mode == "default" else [mode], ndirs))
        mixed = {"one/duplicate.txt": b"one" * 7, "two/duplicate.txt": b"two" * 19,
                 "one/a.bin": bytes(range(97)), "three/zero.txt": b"",
                 "three/nested/z.txt": b"last", "two/b.txt": b"second" * 10,
                 "root.txt": b"root"}
        for mode in ("-pr", "-pf", "-pe"):
            # Each explicit file argument is a separate original-UHARC search,
            # even when two arguments name the same parent directory.
            selected = mixed
            if mode == "-pe":
                # Explicit files lose their supplied parents in the original.
                # Keep unique basenames here; collision rejection has its own check.
                selected = {name.replace("duplicate.txt", parent+"-duplicate.txt") if name.endswith("duplicate.txt") else name: data
                            for name, data in mixed.items() for parent in [name.split("/")[0]]}
            cases.append((f"mixed-sorting-{mode}", selected, [mode], len(selected)))
        shared = {f"shared/f{i:03}.txt": bytes([i % 256]) * (1 + i % 7) for i in range(300)}
        cases.append(("many-members-shared-directory", shared, ["-pr"], len(shared)))
        # Reproduce the reported combination without touching the user's bundle.
        bundle = {f"section{i % 19:02}/resource{i:04}.bin":
                  (f"resource {i}\n".encode() + bytes(range(128))) * (1 + i % 31)
                  for i in range(1815)}
        cases.append(("bundle-m3-full-paths", bundle,
                      ["-ph+", "-d2", "-ed+", "-pf", "-r+", "-m3", "-mm+",
                       "-md+", "-md32768", "-b32768"], 20))  # Root search plus 19 subdirectories.
        for label, files, options, ndirs in cases:
            try:
                check_archive(binary, legacy, work, environment, label, files, options, ndirs)
                passed += 1
                print(f"PASS {label}", flush=True)
            except (AssertionError, OSError, subprocess.TimeoutExpired) as error:
                failures.append(label)
                print(f"FAIL {label}: {error}", flush=True)
        if not args.skip_api:
            try:
                library = writer_library(work, args.writer_library.resolve() if args.writer_library else None)
                check_api_limits(library, binary, work, environment)
                passed += 1
                print("PASS API metadata field boundaries", flush=True)
            except (AssertionError, OSError, subprocess.TimeoutExpired) as error:
                failures.append("API metadata field boundaries")
                print(f"FAIL API metadata field boundaries: {error}", flush=True)
    print(f"Directory metadata: {passed} passed, {len(failures)} failed")
    return bool(failures)


if __name__ == "__main__":
    raise SystemExit(main())
