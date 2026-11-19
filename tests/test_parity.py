#!/usr/bin/env python3
"""Encoder bit-exact parity test suite for UHARC 0.6b.

Compresses input files and compares the complete compressed payload, CRC table,
and names block against historical reference archives. File timestamps live in
the trailing attributes block, not just the header, and change on a fresh Git
checkout. That block is integrity-tested but excluded from bit-exact comparison.
"""
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BIN = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / "build" / "linux" / "uharc"
IN_DIR = ROOT / "corpus" / "input"
ARC_DIR = ROOT / "corpus" / "archives"

MODES = ["m0", "mz", "mx", "m1", "m2", "m3"]


def comparable_regions(data):
    """Validate an unencrypted v0.6 container and locate codec-stable regions."""
    if len(data) < 39 or data[:4] != b"UHA\x06":
        raise ValueError("Expected a UHARC 0.6 archive")
    header = bytearray(data[:39])
    seed = header[37]
    for i in range(31):
        header[4 + i] ^= (seed + i * i) & 255
    if zlib.crc32(header[4:35]) & 65535 != int.from_bytes(header[37:39], "little"):
        raise ValueError("Invalid header checksum")
    if header[8] & 6:
        raise ValueError("Password-protected fixture is outside this test's scope")
    size = int.from_bytes(header[13:17], "little")
    packed = int.from_bytes(header[17:21], "little")
    count = int.from_bytes(header[21:24], "little")
    names = int.from_bytes(header[27:30], "little")
    attrs = int.from_bytes(header[30:33], "little")
    payload_end = 39 + packed
    names_end = payload_end + count * 4 + names
    if count != 1 or names_end + attrs != len(data):
        raise ValueError("Invalid single-file container boundaries")
    return (size, count), data[39:payload_end], data[payload_end:names_end]


def main():
    if not BIN.exists():
        print(f"Error: binary {BIN} not found. Run 'make' first.")
        sys.exit(1)

    modes_to_test = [m.lstrip("-") for m in sys.argv[2:]] if len(sys.argv) > 2 else MODES
    total_pass = 0
    total_cases = 0

    print(f"=== Running Encoder Parity Test Suite (bin={BIN.name}) ===")

    for mode in modes_to_test:
        mode_pass = 0
        mode_tot = 0
        print(f"\n--- Mode -{mode} ---")

        for src_path in sorted(IN_DIR.glob("*")):
            if not src_path.is_file():
                continue
            name = src_path.name
            ref_path = ARC_DIR / f"{name}__{mode}.uha"
            if not ref_path.exists():
                continue

            mode_tot += 1
            total_cases += 1
            ref_data = ref_path.read_bytes()

            with tempfile.TemporaryDirectory(prefix="uha_parity_") as tmp:
                out_path = Path(tmp) / "archive.uha"
                cmd = [str(BIN), "a", "--metadata=off", f"-{mode}", str(out_path), str(src_path)]
                res = subprocess.run(cmd, capture_output=True)
                if res.returncode != 0 or not out_path.exists() or out_path.stat().st_size == 0:
                    print(f"  [CRASH] {name:15s} -{mode}: exit code {res.returncode}")
                    continue

                gen_data = out_path.read_bytes()
                integrity = subprocess.run([str(BIN), "t", str(out_path)], capture_output=True)
                try:
                    generated = comparable_regions(gen_data)
                    reference = comparable_regions(ref_data)
                except ValueError as exc:
                    print(f"  [FAIL] {name:15s} -{mode}: {exc}")
                    continue

                if integrity.returncode == 0 and generated == reference:
                    mode_pass += 1
                    total_pass += 1
                    print(f"  [PASS]  {name:15s} -{mode}: EXACT payload ({len(generated[1])} bytes), CRCs and names")
                else:
                    print(f"  [FAIL]  {name:15s} -{mode}: codec bytes differ or archive integrity failed")

        print(f"--> Mode -{mode}: {mode_pass}/{mode_tot} PASS")

    print("\n" + "=" * 60)
    print(f"Parity Summary: {total_pass}/{total_cases} PASS")
    print("=" * 60)
    return 0 if total_cases > 0 and total_pass == total_cases else 1


if __name__ == "__main__":
    sys.exit(main())

