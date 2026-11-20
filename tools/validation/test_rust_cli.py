#!/usr/bin/env python3
"""Run the existing executable-level suites against a Cargo binary without relinking it."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[2]
SUITES = (
    'test_all', 'test_roundtrip', 'test_parity', 'test_legacy_timestamps',
    'test_legacy_container', 'test_encoder_options', 'test_cli_selection',
    'test_corrupt_archives', 'test_lz78', 'test_cli_progress',
    'test_directory_metadata', 'test_extraction_paths', 'test_wildcard_cli',
    'test_metadata_cli', 'test_rust_process',
)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    parser.add_argument('--output', type=Path, required=True,
                        help='New output directory for per-suite logs and a JSON report')
    args = parser.parse_args()
    binary = args.binary.resolve(strict=True)
    args.output.mkdir(parents=True, exist_ok=False)
    report = {'completion': 'running', 'candidate_sha256': digest(binary), 'suites': []}
    report_path = args.output / 'report.json'
    commands = [('selftest', [str(binary), '--selftest'])] + [
        (name, [sys.executable, str(ROOT / 'tests' / (name + '.py')), str(binary)])
        for name in SUITES
    ]
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('UHA_', 'UHARC_'))}
    for name, command in commands:
        start = time.monotonic()
        log = args.output / (name + '.log')
        with log.open('wb') as stream:
            result = subprocess.run(command, cwd=ROOT, env=env, stdin=subprocess.DEVNULL,
                                    stdout=stream, stderr=subprocess.STDOUT)
        row = {'name': name, 'command': command, 'exit_code': result.returncode,
               'seconds': time.monotonic() - start, 'log_sha256': digest(log)}
        report['suites'].append(row)
        report_path.write_text(json.dumps(report, indent=2) + '\n')
        print(name, 'PASS' if result.returncode == 0 else 'FAIL', flush=True)
    report['candidate_unchanged'] = digest(binary) == report['candidate_sha256']
    report['passed'] = sum(row['exit_code'] == 0 for row in report['suites'])
    report['completion'] = 'complete'
    report_path.write_text(json.dumps(report, indent=2) + '\n')
    return 0 if report['candidate_unchanged'] and report['passed'] == len(commands) else 1


if __name__ == '__main__':
    raise SystemExit(main())
