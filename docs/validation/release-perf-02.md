# Task 2 — Dickens PPM extraction diagnosis

Date: 2026-12-01. Native Apple M3 Max ARM64, macOS 27.2.1. Ordinary release
Rust 1.98.1 / LLVM 22.1.8; exact preserved executables, without a rebuild.

The historical **+2.2% Dickens extraction slowdown was not reproduced** in either
fresh series. Current Rust took **3.99% / 1.21% less elapsed time** and
**3.89% / 1.19% less CPU time** than original campaign-start Rust in the screen /
confirmation. No production change or reversion is justified by this result.
This is a diagnostic result, not a new optimization, proof that the historical
result was noise, or a general performance claim.

[Structured evidence](release-perf-02.json) contains every sample, expected and
restored tree, executable/source identity, command, log hash and reproduction driver.
The original +2.2% observation remains in [final campaign evidence](legacy-neon-29-final.md).
Its cause remains unexplained. Task 6 must retain that history while investigating
the separate Dickens gap against newer C.

## Frozen identities

New campaign baseline and preceding accepted Rust are both `current-rust`, built
from production sources unchanged at main commit `eaec252b3089be26988580f86954217ef4e8a0e6`.
All 239 current Rust source/manifests match the final campaign's pinned source map.
The binary also matches the installed v0.1.0 release. `baseline.json`, `source.tar`,
`source-index.txt` and the empty source patch were saved before validation.

Original campaign-start Rust is a different executable. Its original dirty source
checkpoint (base `9a9606fff37aab08201fc015e123b4d64e3e2734`, manifest and patch hashes)
is preserved in the structured evidence and local `original-source-provenance.json`;
it must not be reconstructed from that Git commit alone.

| Executable | Bytes | SHA-256 |
| --- | ---: | --- |
| current-rust | 1,435,360 | `7f3ec5e83fe833ff2bbbe1900e0aee0d25145505b5db927185e7782347999a42` |
| original-rust | 1,418,288 | `6bb7c77e4b21380054f969ef29d1fff9d9a5274a6e7a4563a7b43793b5c95597` |
| frozen-c | 763,480 | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |
| newer-c | 1,107,304 | `ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df` |

Frozen C remains `4170fe74aac125a89a0fbc55846a04c774248175`; newer C remains
`dde87c26501855069580ea44359b00519f9e4eaf`. All four executable hashes and the exact
frozen-C archives were verified before use. Recipe hashes, original input hashes,
container headers and normalized archive hashes also match historical evidence.
No archive was regenerated. Independent expected outputs came from the original
input manifest, not a candidate extraction. Archives, inputs and binaries are copied
into this task's directory so later work need not depend on mutable build outputs.

| Frozen workload | Input bytes | Archive bytes | Archive SHA-256 |
| --- | ---: | ---: | --- |
| ppm/mx-dickens | 1,048,576 | 243,102 | `95e9bca62b791ea45b68e44ff23c29ed10330bb63b5599d15ebf41d7f5c2a837` |
| ppm/mx-mozilla | 1,048,576 | 637,318 | `773d36c24d5126547eea602be786bfd03749329f0773b362188840a002a54a43` |
| ppm/mx-mr | 1,048,576 | 206,021 | `59d2490cfd9b944a7c78a128a396e9b839ec5c1c0c226a976badc4effe26b24e` |
| standard/mx | 12,582,912 | 3,722,562 | `4396f1b3650d0968ac74a84db1370fc6bda0d01e94b781a76bbfb61e84c225b9` |

## Method and correctness

Each comparison has one excluded warmup pair and eight alternating measured pairs.
The independent confirmation reverses workload/comparison order and initial binary
order. Current/current A and B invoke **the same executable path** with identical
arguments and the same output directory. Original/current uses the exact same
archive, flags and output directory. Full command lines are retained per sample.
The method and interpretation rule were saved before timings in `method.json`.

Whole CLI startup, archive I/O and filesystem publication are included. `wait4`
records wall, user/system/total CPU and whole-process peak RSS (Darwin bytes).
Cleanup, log creation and byte verification occur outside the timed child. Caches
are warm; there is no affinity, cache flushing or fsync. All runs are serial and
no build, test, profiler or other benchmark overlaps a timing series. Each child
is saved atomically before the next; no measured sample was discarded.

All **32 preflight checks** passed: test and extraction for four archives through
each of the two Rust and two C executables. All **288 timing extractions** passed
complete-tree byte/hash verification: **256 measured samples and 32 excluded
warmups**, across 16 comparisons. Output bytes equal the input totals above for
every extraction. C preflight elapsed values are not comparative timing evidence.

No production code changed, so the earlier full-suite and full parity acceptance
remain applicable to these same executable bytes; this task did not rerun them.
The existing 19 modern C direction exclusions, 12 UHA02 path failures and deferred
original UHA03 method-78/79 fixtures remain unchanged.

## Original/current measurements

Negative changes mean less time; medians are calculated independently per side.
Per-pair deltas, all min/max values, individual CPU components and RSS are in JSON.
No cross-workload average is used.

| Workload / series | Original or A elapsed → current or B (ms) | Elapsed change | CPU (ms) | CPU change | Peak RSS A / B (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: |
| ppm/mx-dickens / screen | 162.995 → 156.487 | -3.99% | 160.777 → 154.529 | -3.89% | 23.469 / 23.500 |
| ppm/mx-dickens / confirmation | 157.010 → 155.104 | -1.21% | 154.917 → 153.071 | -1.19% | 23.469 / 23.500 |
| ppm/mx-mozilla / screen | 243.102 → 217.080 | -10.70% | 240.222 → 214.458 | -10.73% | 28.016 / 28.031 |
| ppm/mx-mozilla / confirmation | 183.034 → 185.028 | +1.09% | 180.894 → 182.983 | +1.15% | 28.016 / 28.031 |
| ppm/mx-mr / screen | 180.067 → 178.590 | -0.82% | 177.645 → 176.360 | -0.72% | 27.484 / 27.484 |
| ppm/mx-mr / confirmation | 168.426 → 169.005 | +0.34% | 166.256 → 166.962 | +0.42% | 27.484 / 27.484 |
| standard/mx / screen | 2039.341 → 2045.749 | +0.31% | 2036.821 → 2042.882 | +0.30% | 54.891 / 54.906 |
| standard/mx / confirmation | 2021.087 → 2029.912 | +0.44% | 2018.598 → 2027.409 | +0.44% | 54.891 / 54.906 |

## Current/current controls

These compare two labels for the identical executable; differences describe local
measurement variation and must not be interpreted as implementation gains/losses.

| Workload / series | Original or A elapsed → current or B (ms) | Elapsed change | CPU (ms) | CPU change | Peak RSS A / B (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: |
| ppm/mx-dickens / screen | 157.064 → 157.369 | +0.19% | 155.004 → 155.242 | +0.15% | 23.500 / 23.500 |
| ppm/mx-dickens / confirmation | 156.491 → 158.551 | +1.32% | 154.412 → 156.522 | +1.37% | 23.500 / 23.500 |
| ppm/mx-mozilla / screen | 191.419 → 195.215 | +1.98% | 189.099 → 192.857 | +1.99% | 28.031 / 28.031 |
| ppm/mx-mozilla / confirmation | 185.071 → 182.559 | -1.36% | 182.920 → 180.464 | -1.34% | 28.031 / 28.031 |
| ppm/mx-mr / screen | 182.569 → 180.764 | -0.99% | 180.214 → 178.513 | -0.94% | 27.484 / 27.484 |
| ppm/mx-mr / confirmation | 170.071 → 169.921 | -0.09% | 167.948 → 167.806 | -0.08% | 27.484 / 27.484 |
| standard/mx / screen | 2016.134 → 2030.932 | +0.73% | 2013.381 → 2028.233 | +0.74% | 54.906 / 54.906 |
| standard/mx / confirmation | 2013.554 → 2012.884 | -0.03% | 2011.064 → 2010.256 | -0.04% | 54.930 / 54.906 |

## Decision and continuation

Both fresh Dickens original/current series have negative elapsed and CPU deltas.
The confirmation improvement (about 1.2%) is smaller than its same-binary shift
(about 1.3%), so that small difference is inconclusive. The historical slowdown
therefore remains unconfirmed. The predeclared trigger for profiling/bisection was
not met; no causal attribution, production fix or new regression test is claimed.
Mozilla changes from a large negative screen delta to a small positive confirmation
delta, demonstrating session variability. Mixed PPM has small positive deltas in
both series (about 0.3% and 0.4%); the screen is within its same-binary shift.
Those adverse observations remain unresolved and are not labeled noise or
averaged into an acceptance claim. This task promotes no candidate. Existing
accepted source and binary bytes remain the next task's baseline.

Task 2 is complete as a diagnosis with an explicit non-reproduction result.
The separate +17.7% historical Dickens gap against newer C is still open for task 6;
this task does not retime or resolve it. GitHub Actions remains disabled. No workflow,
release, Homebrew formula or installed binary changed. No push or task 3 is automatic.

## Resume and verify

Local artifacts: `build/release-perf-02/`. `RESUME.md` records completed stages;
`live.json` records the driver PID/status, and completed samples record child PIDs.
Commands from the main checkout:

```sh
python3 -u build/release-perf-02/run.py preflight
python3 -u build/release-perf-02/run.py screen
python3 -u build/release-perf-02/run.py confirmation
python3 build/release-perf-02/verify.py
```

Completed samples are hash-checked and reused. Never overwrite frozen identities,
change the driver mid-series, or combine samples after source/binary/input drift.
If local drivers are missing, restore their exact text from the JSON `scripts`
map. Binary/archive sources and hashes are retained in the baseline/case maps;
restore those exact bytes before resuming. Do not rerun the completed measurements
merely to improve their result. Preserve all raw artifacts and the plan ledger.
