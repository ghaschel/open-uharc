#!/usr/bin/env python3
"""Full-path interoperability: preserve POSIX/Windows name-table differences.

This report NEVER calls differing full-path archives normalized byte matches.
Payload/CRC/attributes and all other semantic header fields must match, and both
decoders must extract both archives into the independently expected rooted tree.
"""
import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import platform
import shutil
import tempfile

from test_original_parity import ROOT, check_case, provenance, save_report, sha256


def accepted_path_difference(row):
    if row["status"] not in ("PASS", "DIFFERENT"):
        return False
    comparison = row["comparison"]
    return (row["repeatability"]["normalized_archive_equal"] and
            all(d["passed"] for d in row["decoding"]) and len(row["decoding"]) == 4 and
            {(d["encoder"], d["decoder"]) for d in row["decoding"]} ==
            {(e,d) for e in ("native", "original") for d in ("native", "original")} and
            all(comparison["regions"][name]["equal"] for name in ("payload", "crc_table", "attributes")) and
            set(comparison["header_differences"]) <= {"names_unpacked_bytes", "names_packed_bytes", "contents_checksum"})


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("binary", "original", "runner", "report", "artifacts"):
        parser.add_argument("--"+name, type=Path, required=True)
    args = parser.parse_args()
    pins = json.loads((ROOT/"tests/fixtures/parity/cases.json").read_text())
    binary, original, runner = (p.resolve() for p in (args.binary, args.original, args.runner))
    if sha256(original.read_bytes()) not in pins["original_sha256"] or sha256(runner.read_bytes()) != pins["runner_sha256"]:
        parser.error("Unpinned original/runner")
    if args.report.exists() or args.artifacts.exists():
        parser.error("Choose new report/artifact paths")
    args.artifacts.mkdir(parents=True)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    env = {k:v for k,v in os.environ.items() if not k.startswith(("UHA_", "UHARC_"))}
    env.update(TZ="UTC", LC_ALL="C", LANG="C")
    legacy = [str(runner), str(original)]
    if platform.system()=="Darwin" and platform.machine()=="arm64":
        legacy = ["/usr/bin/arch", "-x86_64", *legacy]
    report = {"schema_version":1, "completion":"running", "started_utc":datetime.now(timezone.utc).isoformat(),
              "contract":"Payload, CRC table, attributes and extracted path semantics. Original Windows drive prefixes differ from native POSIX names. Full comparisons are retained, not normalized away.",
              "provenance":provenance(binary, original, runner), "cases":[]}
    with tempfile.TemporaryDirectory(prefix="uha-full-compat-") as td:
        for mode in ("m0", "mr", "mw", "mz", "mx", "m1", "m2", "m3"):
            for selection in ("explicit", "recursive"):
                name = "full-"+mode+"-"+selection
                directory = Path(td)/name
                files = {"tree/one.txt":"corpus/input/hello.txt", "tree/sub/two.bin":"corpus/input/mixed.bin"}
                members=[]
                for member, source in files.items():
                    source_path=ROOT/source
                    if sha256(source_path.read_bytes()) != pins["input_sha256"][source]:
                        raise ValueError("Changed full-path input fixture")
                    output = str((directory/"input"/member).resolve()).lstrip("/")
                    members.append((member, source_path, output, pins["input_sha256"][source]))
                case=dict(id=name, group="full-path", options=["-"+mode,"-pf","-r+"], members=members)
                if selection=="recursive":case["arguments"]=["tree/*"]
                row=check_case(case,directory,[str(binary)],legacy,env,pins["fixed_mtime"],120)
                row["interop_passed"]=accepted_path_difference(row)
                # Preserve the actual comparator status, including DIFFERENT.
                if not row["interop_passed"]:
                    shutil.move(str(directory),args.artifacts/name)
                else:shutil.rmtree(directory)
                report["cases"].append(row)
                save_report(args.report,report)
                print(name,"PASS interoperability" if row["interop_passed"] else "FAIL",flush=True)
    report["completion"]="complete"
    report["finished_utc"]=datetime.now(timezone.utc).isoformat()
    report["summary"]={"passed":sum(r["interop_passed"] for r in report["cases"]),"total":len(report["cases"]),
                       "decode_checks_passed":sum(d["passed"] for r in report["cases"] for d in r["decoding"]),
                       "normalized_archive_matches":sum(r.get("comparison",{}).get("normalized_archive_equal",False) for r in report["cases"])}
    save_report(args.report,report)
    print(report["summary"])
    return 0 if report["summary"]["passed"]==16 else 1


if __name__=="__main__":
    raise SystemExit(main())
