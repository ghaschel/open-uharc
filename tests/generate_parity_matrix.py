#!/usr/bin/env python3
"""Recreate expanded-v1 inputs and verify the committed matrix without Wibo.

Generated inputs live under build/parity/expanded-v1; their bytes are pinned in
tests/fixtures/parity/expanded.json. Existing changed files are never replaced.
"""
import copy
import hashlib
import json
from pathlib import Path

from parity_inputs import generate, pin_source_hashes, write_pinned
from test_lz78 import cases as lz78_cases

ROOT = Path(__file__).resolve().parent.parent
OUTPUT = ROOT / "build/parity/expanded-v1/inputs"
MANIFEST = ROOT / "tests/fixtures/parity/expanded.json"
MODES = ("m0", "mr", "mw", "mz", "mx", "m1", "m2", "m3")


def build_matrix():
    manifest = copy.deepcopy(json.loads((ROOT / "tests/fixtures/parity/cases.json").read_text()))
    manifest["scope"] = "Expanded-v1: options, dictionaries, generated boundaries, media and solid streams; not the frozen pre-Rust gate."
    manifest["generator_version"] = 1
    manifest["generated_inputs"] = {}

    def put(name, data, recipe):
        path = OUTPUT / name
        write_pinned(path, data)
        relative = path.relative_to(ROOT).as_posix()
        manifest["input_sha256"][relative] = hashlib.sha256(data).hexdigest()
        manifest["generated_inputs"][relative] = {"bytes": len(data), "recipe": recipe}
        return relative

    def generated(name, spec):
        return put(name, generate(spec), spec)

    def add(name, mode, members, options=(), expected=None, group="expanded", coverage=None):
        manifest["input_sets"][name] = members
        row = {"id": name, "group": group, "inputs": name, "options": ["-" + mode, "-p-", *options]}
        if expected is not None:
            row["expected_header"] = expected
        if coverage:
            row["coverage"] = coverage
        manifest["cases"].append(row)

    patterns = {
        "one": {"kind": "repeat", "size": 1, "hex": "ed"},
        "alphabet": {"kind": "cycle", "size": 4096},
        "noise": {"kind": "noise", "size": 32769, "seed": 20261119},
        "mixed": {"kind": "mixed", "size": 131073},
    }
    for label, spec in patterns.items():
        source = generated(label + ".bin", spec)
        for mode in MODES:
            add(f"pattern-{label}-{mode}", mode, {"data.bin": source}, group="patterns")

    # Existing oracle corpus exercises code-width changes, pruning, long runs
    # and member boundaries. Extend its round trips to exact encoder comparison.
    for name, kb, members in lz78_cases():
        mapped = {member: put(f"lz78-{name}-{member}", data,
                             {"kind": "lz78-fixture", "case": name, "member": member})
                  for member, data in sorted(members.items())}
        add("lz78-" + name.replace("_", "-"), "mw", mapped,
            [f"-md{kb}", "-mm-"], group="lz78-oracle")

    for length in (1, 2, 3, 4, 253, 254, 255, 256, 65534, 65535, 65536, 131071):
        # Three independently escaped streams avoid assuming the adaptive
        # escape byte remains fixed after an earlier run.
        for byte in (0x41, 0xED, 0xEE):
            source = generated(f"rle-{byte}-{length}.bin", {"kind": "repeat", "size": length, "hex": f"{byte:02x}"})
            add(f"rle-{byte}-{length}", "mr", {"data.bin": source}, group="rle-boundaries")

    bases = {"mz": (3, 8), "mx": (1, 24), "m1": (1, 40), "m2": (1, 56), "m3": (1, 72)}
    for exponent in range(16):
        kb = 1 << exponent
        size = kb * 1024 + 257
        source = generated(f"dictionary-{kb}.bin", {"kind": "mixed", "size": size})
        for mode, (family, base) in bases.items():
            add(f"dictionary-{mode}-{kb}", mode, {"data.bin": source}, [f"-md{kb}"],
                {"family": family, "order": base + exponent}, "dictionary",
                {"requested_kib": kb, "window_bytes": kb * 1024, "input_exceeds_window": True})

    for size in (1023, 1024, 1025, 65535, 65536, 65537, 262143, 262144, 262145):
        source = generated(f"boundary-{size}.bin", {"kind": "mixed", "size": size})
        for mode in ("mw", "mz", "mx", "m1", "m3"):
            add(f"auto-{mode}-{size}", mode, {"data.bin": source}, group="auto-boundaries",
                coverage={"input_bytes": size, "boundary": "1 KiB / 64 KiB / 256 KiB, before-at-after"})
    for mode in ("mw", *bases):
        for flag, suffix in (("-md-", "off"), ("-md+", "on")):
            family, base = bases.get(mode, (3, 2))
            add(f"dictionary-{mode}-{suffix}", mode, {"mixed.bin": "corpus/input/mixed.bin"}, [flag],
                {"family": family, "order": base} if suffix == "off" else None, "dictionary-switches")

    for mode, (family, base) in bases.items():
        add(f"default-large-{mode}", mode,
            {"data.bin": (OUTPUT / "dictionary-8192.bin").relative_to(ROOT).as_posix()},
            expected={"family": family, "order": base + 12}, group="default-large",
            coverage={"window_bytes": 4194304, "input_exceeds_window": True})

    media = {
        "wav8": {"kind": "wave", "frames": 8192, "channels": 1, "bits": 8},
        "wav16": {"kind": "wave", "frames": 8192, "channels": 2, "bits": 16},
        "bmp24": {"kind": "bmp", "width": 65, "height": 65},
        "x86": {"kind": "x86", "size": 16384},
        "wav-near": {"kind": "wave", "frames": 8192, "channels": 2, "bits": 16, "near_miss": True},
        "bmp-near": {"kind": "bmp", "width": 65, "height": 65, "near_miss": True},
    }
    for name, spec in media.items():
        source = generated(name + ".bin", spec)
        for mode in ("mw", "mz", "mx", "m1", "m3"):
            for enabled in (False, True):
                add(f"media-{name}-{mode}-{'on' if enabled else 'off'}", mode, {"data.bin": source},
                    ["-mm+" if enabled else "-mm-"], group="media", coverage={"recipe": name, "multimedia": enabled})

    tie_spec = {"kind": "mixed", "size": 65537}
    tie_data = generate(tie_spec)
    tie = put("solid-tie.bin", tie_data, tie_spec)
    distinct = put("solid-tie-distinct.bin", tie_data[:-1] + bytes([tie_data[-1] ^ 1]),
                   {"kind": "tail-variant", "base": tie_spec, "last_byte_xor": 1})
    solid = {"z.bin": tie, "b.bin": distinct, "a.bin": tie, "empty.dat": "corpus/input/empty.dat"}
    for mode in MODES:
        for reverse in (False, True):
            add(f"ties-{mode}-{'reverse' if reverse else 'forward'}", mode,
                dict(reversed(list(solid.items()))) if reverse else solid, group="solid-ties")
    for mode in ("m0", "mr", "mw", "mz", "mx", "m1", "m2"):
        for encrypted in (False, True):
            add(f"password-{mode}-{'encrypted' if encrypted else 'plain'}", mode, solid,
                ["-pwParity42", "-ph+" if encrypted else "-ph-"], group="passwords")

    # Already-compressed data is independent of the current native encoder.
    for mode in MODES:
        add("compressed-input-" + mode, mode,
            {"reference.uha": "corpus/archives/random.bin__m3.uha"}, group="compressed-input")
        add("source-input-" + mode, mode,
            {"decomp.c": "research/ghidra/exports/uharc-unpacked-decomp.c"}, group="source-input",
            coverage={"provenance": "Existing Ghidra export, independent of synthetic input generators"})
    manifest["input_sha256"].update(pin_source_hashes(manifest["input_sets"], ROOT))
    return manifest


if __name__ == "__main__":
    manifest = build_matrix()
    write_pinned(MANIFEST, (json.dumps(manifest, indent=2) + "\n").encode())
    print(f"Verified {len(manifest['cases'])} cases and {len(manifest['generated_inputs'])} generated inputs: {MANIFEST}")
