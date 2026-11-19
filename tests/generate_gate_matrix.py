#!/usr/bin/env python3
"""Generate pinned CLI and additional transition coverage for the C freeze."""
import copy
import hashlib
import json
from pathlib import Path

from parity_inputs import generate, pin_source_hashes, write_pinned

ROOT = Path(__file__).resolve().parent.parent
MODES = ("m0", "mr", "mw", "mz", "mx", "m1", "m2", "m3")


def build_matrix():
    manifest = copy.deepcopy(json.loads((ROOT / "tests/fixtures/parity/cases.json").read_text()))
    manifest.update(scope="C gate complement: selections, lists, excluded paths, counts, buffers and media transitions",
                    input_sets={}, input_sha256={}, cases=[], generated_inputs={})
    output = ROOT / "build/parity/gate-v1/inputs"

    def put(name, data, recipe):
        path = output / name
        write_pinned(path, data)
        relative = path.relative_to(ROOT).as_posix()
        manifest["generated_inputs"][relative] = {"bytes": len(data), "recipe": recipe}
        return relative

    def generated(name, spec):
        return put(name, generate(spec), spec)

    def add(name, mode, members, options=(), **extra):
        manifest["input_sets"][name] = members
        manifest["cases"].append(dict(id=name, group=extra.pop("group", "gate-options"),
                                     inputs=name, options=["-" + mode, *options], **extra))

    members = {
        "tree/alpha.txt": "corpus/input/hello.txt",
        "tree/sub/beta.bin": "corpus/input/mixed.bin",
        "tree/sub/empty.dat": "corpus/input/empty.dat",
        "tree/sub/note.txt": "corpus/input/code.c",
        "tree/space name.txt": "corpus/input/hello.txt",
    }
    all_names = list(members)
    scenarios = [
        ("explicit", all_names, all_names, {}, "explicit"),
        ("reverse", list(reversed(all_names)), all_names, {}, "explicit"),
        ("recursive", ["tree/*"], all_names, {}, "tree"),
        ("extension", ["tree/*.txt"], [n for n in all_names if n.endswith(".txt")], {}, "tree"),
        ("exclude-extension", ["tree/*", "!*.bin"], [n for n in all_names if not n.endswith(".bin")], {}, "tree"),
        ("exclude-path", ["tree/*", "!tree/sub/*"], [n for n in all_names if "/sub/" not in n], {}, "tree"),
        ("list-explicit", ["@selection.lst"], all_names, {"selection.lst": all_names}, "explicit"),
        ("list-exclude", ["@selection.lst"], [n for n in all_names if n.endswith(".txt")],
         {"selection.lst": ["tree/*", "!*.bin", "!*.dat"]}, "tree"),
        ("no-recursion", ["tree/*"], [n for n in all_names if "/sub/" not in n], {}, "tree"),
    ]
    for scenario, arguments, selected, lists, base in scenarios:
        for pathmode in ("pr", "pe", "p-"):
            outputs = {}
            for name in selected:
                dest = (Path(name).name if pathmode == "p-" or pathmode == "pe" and base == "explicit"
                        else name.removeprefix("tree/") if pathmode == "pe" else name)
                outputs[dest] = name
            for mode in ("m0", "m3"):
                add(f"cli-{scenario}-{pathmode.replace('-', 'none')}-{mode}", mode, members,
                    ["-" + pathmode, "-r-" if scenario == "no-recursion" else "-r+"],
                    arguments=arguments, outputs=outputs, listfiles=lists, group="cli-selection")

    # Passwords with a selection list and relative nested names.
    for mode in ("m0", "m3"):
        for enabled in (False, True):
            add(f"excluded-empty-{mode}-{'on' if enabled else 'off'}", mode,
                {"tree/file": "corpus/input/hello.txt", "tree/sub/skip": "corpus/input/code.c"},
                ["-pr", "-r+", "-ed+" if enabled else "-ed-"],
                arguments=["tree/*", "!tree/sub/*"], outputs={"tree/file":"tree/file"},
                output_directories=["tree/sub"] if enabled else [], group="empty-directories")

    for mode in MODES:
        add(f"cli-encrypted-list-{mode}", mode, members, ["-pr", "-pwParity42", "-ph+"],
            arguments=["@selection.lst"], listfiles={"selection.lst": all_names},
            outputs={n:n for n in all_names}, group="cli-password")

    for count in (255, 256, 257):
        count_members = {f"d{i:03d}/f{i:03d}.txt": "corpus/input/hello.txt" for i in range(count)}
        for mode in ("m0", "m3"):
            add(f"entries-{count}-{mode}", mode, count_members, ["-pr"], group="entry-counts",
                expected_header={"members": count, "directories": count})

    for mode in MODES:
        for enabled in (False, True):
            for pathmode in ("pr", "pe"):
                dest = "tree/file.txt" if pathmode == "pr" else "file.txt"
                empty = "tree/empty/nested" if pathmode == "pr" else "empty/nested"
                add(f"empty-dirs-{pathmode}-{mode}-{'on' if enabled else 'off'}", mode,
                    {"tree/file.txt": "corpus/input/hello.txt"},
                    ["-"+pathmode, "-r+", "-ed+" if enabled else "-ed-"],
                    arguments=["tree/*"], directories=["tree/empty/nested"],
                    outputs={dest: "tree/file.txt"}, output_directories=[empty] if enabled else [],
                    group="empty-directories")

    for mode, family, order in (("mw",3,7), ("mz",3,20), ("mx",1,36),
                                ("m1",1,52), ("m2",1,68), ("m3",1,84)):
        add(f"dictionary-auto-enabled-{mode}", mode,
            {"data.bin": "build/parity/expanded-v1/inputs/dictionary-8192.bin"}, ["-p-", "-md+"],
            group="dictionary-auto", expected_header={"family":family,"order":order})

    # PPM reclassification period = 0x40000 >> (byte_class * 2).
    # ALZ/LZP share the wrapper's 64 KiB filtered chunks; file buffering has a
    # 50 KiB minimum. Pin before/at/after cases without assuming a huge option
    # alone exercises any boundary.
    for size in (16383, 16384, 16385, 51199, 51200, 51201, 1048575, 1048576, 1048577):
        source = generated(f"mixed-{size}.bin", {"kind": "mixed", "size": size})
        for mode in ("mw", "mz", "mx", "m1", "m2", "m3"):
            add(f"buffer-{size}-{mode}", mode, {"data.bin": source}, ["-p-", "-b50"],
                group="buffer-transitions", coverage={"input_bytes": size, "buffer_kib": 50})
    for mode in MODES:
        for buffer in (64, 1024, 32768):
            add(f"buffer-option-{buffer}-{mode}", mode,
                {"data.bin": "build/parity/gate-v1/inputs/mixed-1048577.bin"},
                ["-p-", f"-b{buffer}"], group="buffer-options")

    for mode in ("mw", "mz", "mx", "m1", "m2", "m3"):
        for enabled in (False, True):
            source = generated("x86-near.bin", {"kind": "x86", "size": 16384, "near_miss": True})
            add(f"x86-near-{mode}-{'on' if enabled else 'off'}", mode, {"data.bin": source},
                ["-p-", "-mm+" if enabled else "-mm-"], group="media-near-miss")
        # 16-bit stereo spans each 64 KiB chunk boundary with actual audio.
        for frames in (16372, 16373, 16374, 65536):
            source = generated(f"wave-{frames}.wav", {"kind": "wave", "frames": frames, "channels": 2, "bits": 16})
            add(f"wave-boundary-{frames}-{mode}", mode, {"audio.wav": source}, ["-p-", "-mm+"], group="media-chunks")
    manifest["input_sha256"] = pin_source_hashes(manifest["input_sets"], ROOT)
    return manifest


def main():
    manifest = build_matrix()
    path = ROOT / "tests/fixtures/parity/gate.json"
    write_pinned(path, (json.dumps(manifest, indent=2) + "\n").encode())
    print(f"Verified {len(manifest['cases'])} cases: {path}")


if __name__ == "__main__":
    main()
