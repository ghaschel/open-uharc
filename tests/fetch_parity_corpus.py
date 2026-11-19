#!/usr/bin/env python3
"""Download/verify Silesia and prepare the independently pinned parity matrix.

Third-party corpus bytes remain in ignored build storage. A changed download,
member or previously generated input is an error, never silently repinned.
"""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import subprocess
import zipfile

from parity_inputs import pin_source_hashes, write_pinned

ROOT = Path(__file__).resolve().parent.parent
BASE = ROOT / "build/parity/corpus-v1"
LOCK = ROOT / "tests/fixtures/parity/silesia.lock.json"
MODES = ("m0", "mr", "mw", "mz", "mx", "m1", "m2", "m3")


def ppm_witnesses():
    """Reduced witnesses for predictor initialization and class transitions."""
    for length in (630000, 650000, 700000, 1048577):
        yield f"mozilla-prefix-{length}", 0, length
    for start in (500000, 580000, 600000, 610000, 617000, 617445, 620000, 622000):
        for length in (8192, 32768):
            yield f"mozilla-slice-{start}-{length}", start, length


def prepare_witnesses(base):
    data = (base / "inputs/mozilla").read_bytes()
    for name, start, length in ppm_witnesses():
        write_pinned(base / "witnesses" / (name + ".bin"), data[start:start+length])
    write_pinned(base / "witnesses/samba-prefix-7000000.bin", (base / "inputs/samba").read_bytes()[:7000000])


def prepare_corpus(lock, archive, output):
    data = archive.read_bytes()
    if len(data) != lock["archive_bytes"] or hashlib.sha256(data).hexdigest() != lock["archive_sha256"]:
        raise ValueError("Corpus download differs from pinned size/SHA-256")
    with zipfile.ZipFile(archive) as z:
        entries = z.infolist()
        if len(entries) != len(lock["members"]) or set(z.namelist()) != set(lock["members"]):
            raise ValueError("Unexpected or duplicate ZIP members")
        # Verify every member before creating any output. Do not extractall.
        for entry in entries:
            name = entry.filename
            if (name in (".", "..") or "/" in name or "\\" in name or ":" in name
                    or entry.is_dir() or entry.external_attr >> 28 == 0xA):
                raise ValueError("Unsafe ZIP member")
            expected = lock["members"][name]
            if entry.file_size != expected["bytes"]:
                raise ValueError("Wrong corpus member size")
            raw = z.read(entry)
            if (hashlib.sha256(raw).hexdigest() != expected["sha256"] or
                    hashlib.md5(raw).hexdigest() != expected["publisher_md5"]):
                raise ValueError("Wrong corpus member checksum")
        for entry in entries:
            write_pinned(output / entry.filename, z.read(entry))


def build_matrix(lock):
    manifest = copy.deepcopy(json.loads((ROOT / "tests/fixtures/parity/cases.json").read_text()))
    manifest.update(scope="All 12 full Silesia files in all 8 modes, mixed solid and already-compressed ZIP",
                    input_sets={}, input_sha256={}, cases=[], corpus_lock="tests/fixtures/parity/silesia.lock.json",
                    corpus_lock_sha256=hashlib.sha256(LOCK.read_bytes()).hexdigest())
    def add(name, mode, members, group):
        manifest["input_sets"][name] = members
        manifest["cases"].append(dict(id=name, group=group, inputs=name, options=["-"+mode, "-p-"]))
    for name in lock["members"]:
        for mode in MODES:
            add(f"silesia-{name}-{mode}", mode, {name: f"build/parity/corpus-v1/inputs/{name}"}, "silesia-full")
    for mode in MODES:
        add(f"silesia-solid-{mode}", mode,
            {name: f"build/parity/corpus-v1/inputs/{name}" for name in ("dickens", "ooffice", "mr")}
            | {"empty": "corpus/input/empty.dat"}, "silesia-solid")
        add(f"silesia-zip-{mode}", mode, {"silesia.zip": "build/parity/corpus-v1/downloads/silesia.zip"}, "already-compressed-full")
    for name, start, length in ppm_witnesses():
        add(name, "mx", {"data.bin": f"build/parity/corpus-v1/witnesses/{name}.bin"}, "ppm-transition-witness")
        manifest["cases"][-1]["derivation"] = {"member": "mozilla", "offset": start, "bytes": length}
    add("samba-prefix-7000000", "m3",
        {"data.bin": "build/parity/corpus-v1/witnesses/samba-prefix-7000000.bin"}, "alz-fallback-witness")
    manifest["cases"][-1]["derivation"] = {"member": "samba", "offset": 0, "bytes": 7000000}
    manifest["input_sha256"] = pin_source_hashes(manifest["input_sets"], ROOT)
    return manifest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--offline", action="store_true", help="Require an existing download")
    args = parser.parse_args()
    lock = json.loads(LOCK.read_text())
    archive = BASE / "downloads/silesia.zip"
    if not archive.exists():
        if args.offline:
            parser.error("Missing corpus download")
        archive.parent.mkdir(parents=True, exist_ok=True)
        temporary = archive.with_suffix(".zip.part")
        subprocess.run(["curl", "-fL", "--retry", "2", "--connect-timeout", "15", "--max-time", "900",
                        lock["url"], "-o", str(temporary)], check=True)
        prepare_corpus(lock, temporary, BASE / "inputs")
        temporary.rename(archive)
    else:
        prepare_corpus(lock, archive, BASE / "inputs")
    prepare_witnesses(BASE)
    manifest = build_matrix(lock)
    path = ROOT / "tests/fixtures/parity/corpus.json"
    write_pinned(path, (json.dumps(manifest, indent=2) + "\n").encode())
    print(f"Verified {len(lock['members'])} inputs / {sum(v['bytes'] for v in lock['members'].values())} bytes; {len(manifest['cases'])} cases")


if __name__ == "__main__":
    main()
