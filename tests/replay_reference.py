#!/usr/bin/env python3
"""Compare a candidate (including a future Rust port) with frozen C/original bytes.

No original executable or Wibo is needed. Regenerate/download the pinned inputs
first. This checks candidate encoding and extraction of both saved and new
archives; the freeze's reports retain the independent original-decoder checks.
"""
import argparse
import fnmatch
import json
import math
import os
from pathlib import Path
import shutil
import tempfile

from freeze_reference import verify, checked_path
from parity_archive import compare_archives, parse_archive, sha256
from test_original_parity import ROOT, load_cases, expected_tree, summarize_tree, execute, cli_path, save_report


def replay(case, manifest, binary, reference, directory, timeout):
    directory.mkdir(); inputs = directory/"input"; inputs.mkdir()
    env = {k:v for k,v in os.environ.items() if not k.startswith(("UHA_", "UHARC_"))}
    env.update(TZ="UTC", LC_ALL="C", LANG="C")
    row = {"id":case["id"], "passed":False, "commands":[]}
    expected = {}
    try:
        for name in case.get("directories", []):
            (inputs/name).mkdir(parents=True, exist_ok=True)
        for name, source, output, expected_hash in case["members"]:
            data=source.read_bytes()
            if sha256(data)!=expected_hash:raise ValueError("Changed input: "+str(source))
            p=inputs/name; p.parent.mkdir(parents=True,exist_ok=True); p.write_bytes(data); p.chmod(0o644)
            os.utime(p,(manifest["fixed_mtime"],)*2)
            if output is not None:expected[output]={"bytes":len(data),"sha256":expected_hash}
        for name, items in case.get("listfiles",{}).items():
            p=inputs/name;p.parent.mkdir(parents=True,exist_ok=True)
            p.write_bytes(("\r\n".join('"'+cli_path(v,True)+'"' for v in items)+"\r\n").encode())
        arguments=case.get("arguments",[m[0] for m in case["members"]])
        execute([str(binary),"a","-y","-d0","--metadata=off",*case["options"],"../native.uha",*arguments],
                inputs,env,timeout,row["commands"])
        original=parse_archive(reference.read_bytes()); native=parse_archive((directory/"native.uha").read_bytes())
        row["comparison"]=compare_archives(original,native)
        if not row["comparison"]["normalized_archive_equal"]:raise ValueError("Different compressed archive")
        for field, value in case.get("expected_header",{}).items():
            if original.header[field]!=value or native.header[field]!=value:raise ValueError("Header setting not exercised")
        tree=expected_tree(expected,case.get("output_directories",[]))
        password=[o for o in case["options"] if o.startswith("-pw")]
        for name, archive in (("original", reference),("native",directory/"native.uha")):
            out=directory/("extract-"+name);out.mkdir()
            execute([str(binary),"t","-d0",*password,str(archive)],inputs,env,timeout,row["commands"])
            execute([str(binary),"x","-y","-o+","-d0",*password,"-t"+str(out),str(archive)],inputs,env,timeout,row["commands"])
            if summarize_tree(out)!=tree:raise ValueError("Wrong extracted tree: "+name)
        row["passed"]=True
    except (OSError,ValueError,RuntimeError) as error:
        row["error"]=str(error)
    return row


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline",type=Path,required=True)
    parser.add_argument("--index",type=Path,required=True,help="Separately published trusted baseline index")
    parser.add_argument("--binary",type=Path,required=True)
    parser.add_argument("--report",type=Path,required=True)
    parser.add_argument("--case",action="append",default=[],help="suite/case glob, e.g. corpus/mozilla-*")
    parser.add_argument("--timeout",type=float,default=900)
    args=parser.parse_args(); baseline=args.baseline.resolve();binary=args.binary.resolve()
    if not math.isfinite(args.timeout) or args.timeout <= 0:parser.error("Timeout must be positive and finite")
    if args.report.exists():parser.error("Choose a new report path")
    index=verify(baseline,args.index); selected=[]
    for suite in ("expanded","gate","corpus"):
        relative=f"tests/fixtures/parity/{suite}.json";path=ROOT/relative
        if sha256(path.read_bytes())!=index["source_snapshot_files"][relative]:parser.error("Changed manifest: "+relative)
        manifest,cases=load_cases(path,[])
        for case in cases:
            key=suite+"/"+case["id"]
            if not args.case or any(fnmatch.fnmatchcase(key,pattern) for pattern in args.case):selected.append((key,manifest,case))
    for pattern in args.case:
        if not any(fnmatch.fnmatchcase(k,pattern) for k,_,_ in selected):parser.error("Unmatched case: "+pattern)
    if not selected:parser.error("Empty selection")
    report={"completion":"running","baseline_sha256":sha256((baseline/"baseline.json").read_bytes()),
            "candidate_sha256":sha256(binary.read_bytes()),"cases":[]}
    args.report.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="uha-replay-") as td:
        for i,(key,manifest,case) in enumerate(selected):
            directory=Path(td)/str(i)
            row=replay(case,manifest,binary,checked_path(baseline,index["references"][key]),directory,args.timeout)
            row["id"]=key;report["cases"].append(row);save_report(args.report,report)
            print(key,"PASS" if row["passed"] else row["error"],flush=True)
            shutil.rmtree(directory)
    report["completion"]="complete";report["passed"]=sum(r["passed"] for r in report["cases"])
    save_report(args.report,report)
    return 0 if report["passed"]==len(selected) else 1


if __name__=="__main__":
    raise SystemExit(main())
