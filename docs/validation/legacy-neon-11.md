# Legacy/NEON task 11 — masked probability totals

Date: 2026-11-27. Decision: **retain ALZ encoder work removal; reject both PPM vector rewrites**.
Task 11 is complete. Tasks 12–28 remain pending.

Modern ALZ encoding now computes its masked total, descending interval start and
symbol weight directly, without materializing a 256-entry fallback row. On the
12 MiB mixed corpus, compression elapsed time falls 6.76% for `m1`, 5.89% for `m2`
and 4.95% for `m3`; extraction stays essentially unchanged. This is a portable
algorithm improvement, not a SIMD-only gain or a general throughput claim.
The 64 KiB random control repeats a small compression cost, recorded below.

Keep five new independent regression tests. Original modern/legacy PPM totals
and LZP production remain unchanged. Decoder row construction and symbol search
are reserved for tasks 12/13. No new allocation, dependency, unsafe code, public
API, CPU dispatch or architecture requirement. GitHub Actions remain disabled;
commit this task separately without pushing or starting task 12.

## Baseline and scope

Base `a5cc74e3b9b597e5cfaac522e9a8a3e75f04b810`, branch
`codex/legacy-neon-experiments`. Native Apple M3 Max, Rust 1.98.1 / LLVM 22.1.8;
ordinary thin LTO and one codegen unit, without native CPU flags or PGO. Initial
checkpoint records fresh compiler/OS metadata; hardware identity follows the
same-host campaign. This experiment establishes no x86 performance result.


| Binary | SHA-256 | Bytes |
| --- | --- | --- |
| Previous accepted Rust | 262840012c46133a99a179498398bacc5f780fd0e4af516d31fab70265720c6e | 1418576 |
| Frozen historical C | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| Pinned newer C | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| legacy candidate (rejected) | 8a2087472af73950d9cb9275d338a9b3aabb12a3eb5ad5a6594b9fe2135c74fd | 1418576 |
| ppm candidate (rejected) | c1aa9d958f3d9fb20d3f1729e4d9cca0c789157b045a3d9681ca94008e48afd5 | 1418576 |
| alz candidate (retained) | 504726d6b0af14698f9bd949aa3e13e5a6710282c12b16a222a858718e2c2d71 | 1418576 |

Newer C stays pinned at upstream `dde87c26501855069580ea44359b00519f9e4eaf`.
The final ordinary executable exactly matches the measured ALZ candidate.

## Profile and generated code

An isolated diagnostic build verified all 219 original legacy trees and profiled
modern `mz`, `m1` and `mx` compression/test operations on normal and heavy inputs:
231 operations total. Legacy UHA04 PPM masked costs occur 820,529 times across
16 archives: 747,510 calls have no exclusions, 53,470 have one to four, and
19,549 have five or more. Modern PPM has 81,624 masked-cost calls per normal
encode/decode operation and 872 per heavy operation. Normal LZP encoding has
63,463 masked fallback calls; normal ALZ `m1` has 34,143, versus 224 on heavy.
The sampled spans include bookkeeping and enclosing coder/cost work. Counts
motivate experiments; the diagnostic times are not additive cycle attribution.

Actual ordinary baseline assembly already uses NEON: modern PPM `evaluate_cost`
and UHA04 `symbol_price` each contain four `cmeq.8h`/`bic.16b` masked blocks with
widening `uaddw`/`uaddw2` reductions. LZP already computes two direct masked
ranges. Task 1's no-materialization PPM algorithm is the measured baseline;
none of its earlier work removal is relabeled as a new SIMD gain.

The indexed 4/8/16-lane probes lose useful vectorization and regress. Bounded
chunk/zip probes keep it: fixed 16-lane accumulators fully unroll 32 masked vector
blocks and show roughly 1–5% kernel CPU gains, but fail to earn PPM retention at
archive level. Variable-range forms improve some short spans and lose on longer
ones; no LZP rewrite is retained. There are 156 kernel comparisons, each with
1,000,000 operations per process, eight alternating measured pairs and one
excluded warmup per implementation. Independent checksums, all 2,496 measured
processes, 312 warmups, sources and actual assembly are preserved.

The retained ALZ code splits the 256 entries into disjoint ranges after/through
the symbol. Each selected weight widens before summation. Their combined maximum
is `256 * 65535 = 16776960`, safely within u32. A predicted symbol is subtracted
only if its context count is zero; its weight is removed from the descending
start only when its index is greater than the coded symbol. Width and the later
16-bit wrapping, writer/error order and cost updates stay exact. Actual final
caller assembly uses masked widened vector reductions for these ranges. The
benefit is still attributed to avoiding the temporary row and its extra work.

## Validation

All five new tests pass original production before experiments, in debug and
release. They cover set-union exclusion semantics, duplicate/reversed exclusion
lists, lane boundaries, high-bit context values, maximal weights, totals above
65535, PPM's later wrapping, and every ALZ/LZP encoder symbol with predicted-byte
exclusion. Independent u64 interval oracles compare complete coder bytes,
errors and relevant model state; ALZ additionally checks mixer side effects.

| Candidate | Core library debug / release | Original legacy trees | Existing modern parity cases |
| --- | --- | --- | --- |
| UHA04 PPM fixed 16 (rejected) | 66 / 66 | 219 / 219 | Not rerun for this decoder-only integration |
| Modern PPM fixed 16 (rejected) | 66 / 66 | 219 / 219 | All 112 `-mx` cases |
| ALZ direct totals (retained) | 66 / 66 | 219 / 219 | All 290 `-m1/-m2/-m3` cases |

Every candidate passes formatting, all-target/all-feature workspace Clippy with
warnings denied, and an ordinary release build. The final completion gate passes
66 release core tests; source and executable hashes match the tested ALZ stage.
This is not a full workspace test run or a rerun of all 731 modern cases on the
final source. The existing manifest remains intact. Original coverage remains
48 UHA02, 68 UHA03 and 103 UHA04 archives; valid UHA03 method-78/79 acquisition
remains deferred.

All seven modern PPM and 13 ALZ timed workload configurations pass own extraction,
candidate cross-extraction and extraction of the same frozen-C archive for every
reference. Rust normalized bytes match frozen C in every configuration. All 20
newer-C outputs are valid but differ in normalized bytes: newer C is a throughput
reference, not the byte oracle. The selected legacy C runs all verify; there are
no quarantined C timing rows in this task. This does not erase earlier reports'
known unsupported/incorrect C cases. Frozen C is compared only on the 23 UHA04
selections; the UHA02/UHA03 controls use previous Rust and newer C (no frozen-C
early-format claim), giving 73 primary legacy comparisons.

## Archive measurements

Each comparison has one excluded warmup per binary and eight alternating measured
pairs. There are 232 comparisons: legacy 73 primary + 25 confirmation, modern
PPM 42 + 10, ALZ 60 + 16 + 6 larger-input checks. Preserve all 3,712 measured
samples and 464 warmups. Builds, profilers and tests do not overlap timings;
archive hashing, tree verification and cleanup are outside measured intervals.
Elapsed/CPU/RSS, archive bytes and identities remain in the structured evidence.

Normal is 12 Silesia file prefixes of 64 KiB each (768 KiB total), spanning text,
executable, mixed binary and multimedia data. Large uses 1 MiB from each of the
same files (12 MiB). Heavy is a seeded 1 MiB 16-symbol input plus a one-byte solid
member; tiny is one byte, random is 64 KiB, repetitive is a repeated phrase.
Wrap uses the heavy members with a 1 KiB dictionary and 32 KiB block (`-md1 -b32`).
Hashes and byte lengths identify every input. Existing parity fixtures also
exercise dictionary, solid-member and block boundaries.

All percentage tables use `100 * (candidate_time/reference_time - 1)`:
negative means less time. Each cell is **elapsed / CPU**; these are time changes,
not throughput percentages. Do not multiply gains from earlier tasks.

### Retained ALZ versus previous Rust

| Operation | Normal primary | Normal confirmation | 12 MiB mixed |
| --- | --- | --- | --- |
| m1 compression | -7.85% / -7.90% | -7.31% / -7.48% | -6.76% / -6.85% |
| m2 compression | -0.16% / -0.24% | -5.79% / -6.07% | -5.89% / -5.91% |
| m3 compression | -5.54% / -5.59% | -5.39% / -5.35% | -4.95% / -4.97% |
| m1 extraction | -0.73% / -0.81% | -0.54% / -0.60% | -0.19% / -0.21% |
| m2 extraction | +0.04% / -0.29% | +0.92% / +1.00% | +0.15% / +0.14% |
| m3 extraction | -0.56% / -0.60% | -0.11% / -0.21% | -0.12% / -0.21% |

The `m1`/`m3` compression gains repeat. Normal `m2` is neutral initially, then
improves in confirmation and on the larger corpus; keep that variation explicit.
Large extraction deltas are within 0.22% CPU and do not establish a decode gain.

Large-corpus compression medians (archive bytes are identical to previous Rust):

| Mode | Previous wall / CPU seconds | Final wall / CPU seconds | Peak RSS MiB, previous → final | Archive bytes |
| --- | --- | --- | --- | --- |
| m1 | 1.675348 / 1.672836 | 1.562104 / 1.558255 | 84.98 → 86.69 | 4164095 |
| m2 | 2.029895 / 2.027502 | 1.910435 / 1.907669 | 84.94 → 84.95 | 4114509 |
| m3 | 2.351668 / 2.349419 | 2.235271 / 2.232700 | 73.56 → 72.89 | 4089103 |

Peak RSS is an observed process metric. In particular, large `m1` rises by about
1.70 MiB despite no new model allocation; `m2` is nearly unchanged and `m3` falls.
No memory-saving claim is made. Control workloads remain visible:

| m1 control | Primary | Confirmation |
| --- | --- | --- |
| heavy / compress | +0.17% / +0.15% | +0.39% / +0.37% |
| heavy / extract | -1.28% / -0.21% | +1.01% / +0.57% |
| tiny / compress | -0.22% / +1.39% | -1.00% / -3.51% |
| tiny / extract | +1.06% / -0.92% | +0.46% / +1.80% |
| random / compress | +2.09% / +1.40% | +1.98% / +1.51% |
| random / extract | +1.87% / +1.30% | -0.45% / -1.71% |
| repetitive / compress | +1.62% / +1.19% | -4.13% / -1.90% |
| repetitive / extract | -2.63% / -1.62% | -2.73% / -3.50% |
| wrap / compress | -0.53% / -0.53% | -0.58% / -0.60% |
| wrap / extract | +0.37% / +0.93% | -0.71% / -0.55% |

Random compression repeats a 1.40–1.51% CPU / about 2% elapsed cost, approximately
0.15–0.16 ms CPU or 0.25 ms elapsed per process. Retain this tradeoff for the larger
mixed-corpus gains; do not advertise a universal improvement. Tiny startup costs
and sign-changing repetitive results are not gains. Heavy and wrap are close to
neutral. Unchanged normal `mx` and `mz` controls vary by less than 1% in both
directions in the primary run.

Independent final-candidate primary comparisons against the two C references
(normal corpus only in this summary; all controls and sizes remain in JSON):

| Operation | Versus frozen C | Versus newer C |
| --- | --- | --- |
| m1 / compress | -25.04% / -25.44% | -18.18% / -18.34% |
| m1 / extract | -10.47% / -10.61% | -10.32% / -11.62% |
| m2 / compress | -22.14% / -22.30% | -14.36% / -14.28% |
| m2 / extract | -10.50% / -11.19% | -9.83% / -8.59% |
| m3 / compress | -18.83% / -19.08% | -13.96% / -14.05% |
| m3 / extract | -10.79% / -11.47% | -8.79% / -9.07% |

### Rejected PPM experiments

UHA04 fixed-16 totals keep correct output and widen before reduction, but archive
results mix improvements, regressions and large sign changes. Selected examples:

| UHA04 archive | Primary | Confirmation |
| --- | --- | --- |
| filt_exe_mx.uha | +0.05% / +0.02% | +5.01% / +5.01% |
| full_mx_mmoff.uha | +2.14% / +2.56% | -9.95% / -9.99% |
| ppm_kennedy.uha | -2.50% / -2.45% | -5.60% / -5.35% |
| ppm_md1.uha | -1.72% / -1.66% | -2.16% / -2.23% |

Some cases improve, but the compact baseline already vectorizes and the complete
matrix does not justify retaining the larger unrolled implementation.
Modern PPM is separately integrated, validated and measured:

| mx workload | Primary | Confirmation |
| --- | --- | --- |
| normal / compress | +3.97% / +4.05% | +1.38% / +1.33% |
| normal / extract | -1.17% / -1.17% | +1.14% / +1.15% |
| heavy / compress | -1.64% / -1.66% | -0.46% / -0.53% |
| heavy / extract | -6.33% / -6.29% | -0.96% / -0.97% |
| tiny / compress | -2.03% / +0.19% | -0.02% / +0.07% |
| tiny / extract | -0.60% / -1.30% | -2.15% / -0.88% |
| random / compress | +3.19% / +2.13% | +0.48% / +0.64% |
| random / extract | -6.32% / -6.81% | +1.48% / +1.16% |
| repetitive / compress | -0.82% / +0.30% | -1.80% / -1.50% |
| repetitive / extract | +0.50% / +0.35% | -0.03% / +0.64% |

Normal compression regresses in both rounds and extraction improvements often
fail to repeat. Reject this candidate too. No successful microbenchmark alone
justifies changing an archive codec. Both complete rejected-candidate matrices,
including C comparisons, remain available; no result is silently dropped.

## Evidence, review and resumption

[Structured evidence](legacy-neon-11.json) embeds source/binary identities, all
samples, profiles, actual caller assembly, candidate patches, runner sources,
parity results, correctness statuses and an artifact manifest. Raw artifacts are
under `build/legacy-neon-11/`. `initial/`, `baseline-with-tests-v3/` and each
`implementation-*` checkpoint preceded long validation runs; pinned binaries and
per-comparison JSON permit resumption without restarting. `RESUME.md`, `audit.json`,
the final immutable source checkpoint and publication record identify completion.
All previous artifacts and workflows are preserved.

Author review checked the disjoint-range bound, conditional predicted-symbol
subtraction, interval ordering/wrapping, partial error/mixer state, independent
oracles, caller isolation, actual assembly and measurement identities. Only
`ByteModel::encode_contexts` changes production; all other differences are tests.
The source audit confirms the rest of production equals the task-10 base. No
independent reviewer or delegated agent was used.

Reproduce in a fresh isolated checkout at the recorded base, using the plan's
cached offline Cargo environment and the embedded runner/input provenance.
Restore the chosen `implementation-*` patch, rebuild with fresh source mtimes,
and verify its executable hash before timing. Never reuse another stage's
executable based only on Cargo's freshness report. Use fresh output directories
for new runs; existing checkpoint directories are immutable. Raw runner recipes:

```sh
python3 build/legacy-neon-11/validate-stage.py alz
python3 build/legacy-neon-11/benchmark-alz.py primary
python3 build/legacy-neon-11/benchmark-alz.py confirm
python3 build/legacy-neon-11/benchmark-alz.py large
python3 build/legacy-neon-11/collect-report.py
```

Legacy and PPM candidates have separate `benchmark-legacy.py` and
`benchmark-ppm.py` runners. Completed rows are resumed, not overwritten.
The final report audit checks pinned source/binary/log identities, every paired
median and delta, ordering, archive bytes, normalized bytes and extracted trees.
The earlier full README benchmark table remains a separately labeled acceptance
snapshot; this focused task does not replace it with incomplete campaign totals.
