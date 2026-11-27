# Legacy/NEON task 10 — frequency rescaling

Date: 2026-11-27. Decision: **retain early legacy rescaling; reject the modern LZP split pass**.
Task 10 is complete. Tasks 11–28 remain pending.

The early UHA02/UHA03 literal model now replaces repeated rounded halving with
one widened ceiling division. UHA02 executable extraction improves in every
isolated and combined round. The final focused round reduces elapsed time by
4.71–6.15% and CPU time by 5.18–6.39% on EXE1/2/3. Other workloads have smaller,
mixed results; this is not a general throughput claim. Keep seven new independent
rescale tests. Modern LZP's separate transform pass does not earn retention.

Final ordinary CLI: `262840012c46133a99a179498398bacc5f780fd0e4af516d31fab70265720c6e`, 1,418,576 bytes, the same
file size as the previous accepted CLI. No new allocation, dependency, unsafe
code, dispatch or CPU requirement. GitHub Actions remain disabled; commit this
task separately without pushing or starting task 11.

## Baseline and mechanism

Base `0dfd1f5b64a7d62d8ea59df21cfd4aa4d4d47c4d`, branch `codex/legacy-neon-experiments`.
Previous CLI `ac2089d46add10f6aac36e198cb013038fe6495d09306c6f8057a403c094b402`.
Native Apple M3 Max, Rust 1.98.1 / LLVM 22.1.8; ordinary thin LTO, one codegen
unit, no native CPU flags or PGO. Hardware identity is inherited from the
same-host campaign; initial checkpoint records fresh compiler/OS metadata.

An isolated diagnostic build verified all 219 original trees and profiled modern
`mz`, `m1`, `m3` and `mx` compression/test operations on 768 KiB of mixed Silesia
prefixes and a 1 MiB seeded 16-symbol input plus a one-byte solid member. Calls:

| Owner | Calls observed | Baseline / action |
| --- | ---: | --- |
| Early UHA02 literal | 87,951; 37,888 with count other than one | Collapse repeated halving; test this caller first |
| Early UHA03 literal | 30,724; 896 with count other than one | Integrate separately, then verify the shared final build |
| Early cumulative | 37,460 UHA02; 23,799 UHA03 | Short ordered differences/prefix scan; low diagnostic share, unchanged |
| Legacy UHA04 LZP | 10,934 | Existing eight-lane wrapping add/shift; unchanged |
| Legacy PPM planes | 9,348 UHA03; 37,357 UHA04 | Existing packed rounded half and widened reduction; unchanged |
| Modern LZP | 706 normal / 4,039 skewed, in each direction | Fused prefix loop is scalar; evaluate separate halving pass |
| Modern PPM | 6,363 / 6,115 normal encode/decode; 4,674 / 4,426 skewed | Existing packed rounding/drop-small transform and reduction; unchanged |
| Modern ALZ | Counts retained per method/direction in JSON | Existing packed threshold/halving and rounded escape path; unchanged |

Every rescale call is timed in the diagnostic build; early literal spans are
nested. Those instrumented durations include bookkeeping and do not establish
ordinary throughput or additive cycle attribution. Counts motivate the candidates.
UHA03 `single_random_m3.uha` supplies 544 of its 896 non-single halving calls.

For a u16 count, repeated ceiling division by two equals ceiling division by
`2^times`. Clamp the shift to 16: zero stays zero, every positive count is one
after 16 rounds. The largest widened addition is 131070, safely inside u32.
The exact descending suffix-total rebuild is unchanged. This combines an
algebraic loop reduction with compiler vectorization; it is not a pure SIMD
speedup. Ordinary constant-one paths already contain packed operations.
The early cumulative rescale remains an ordered difference/prefix scan; the
packed adds in its caller are updates, not evidence of vectorized rescaling.
Its low diagnostic share does not justify another integration.
Actual final caller assembly includes widened packed adds and variable
`ushl.4s` shifts; no global de-vectorization or explicit NEON dependency is used.

The modern probe splits independent rounded halving from the existing ordered
prefix/tree rebuild. Its actual caller gains `uhadd.8h`, but it also adds a row
pass. The separate full-operation kernel improves only about 2.6% CPU, and the
archive measurements do not establish a repeatable benefit. Restore this probe.

Seven isolated kernel comparisons use 500,000 operations per process, one
excluded warmup and eight alternating pairs. Runtime-count early kernels improve
about 72–97% CPU for counts 1–16; count zero improves about 10%. These deliberately
outlined runtime-count probes are not production constant-one callers and are
not archive throughput claims. Every process checks an independent integer total.

## Correctness and checkpoints

Seven new tests pass the original production implementation before experiments,
in debug and release. They cover zero, odd/even and maximal counts, every early
literal position, counts 0/1/2/3/7/16/17, repeated rescales, threshold 16, escape
rules, saturation versus wrapping, and independently rebuilt suffix/Fenwick sums.
Legacy LZP intentionally wraps **before** halving (65535 becomes zero); other
round-up paths widen first. Existing cumulative tests cover floors 0/1/256 and
threshold crossings. The final code preserves these distinct contracts.

| Build | Core library debug / release | Other checks | Independent original trees |
| --- | --- | --- | --- |
| UHA02 only | 61 / 61 | Full 242-test debug workspace | 219/219 |
| UHA03 only | 61 / 61 | Caller isolated from UHA02 | 219/219 |
| Modern LZP only | 61 / 61 | All 91 existing `-mz` frozen parity cases | 219/219 |
| Final combined legacy | 61 / 61 | Both callers; modern production restored | 219/219 |

Every build passes formatting, all-target/all-feature workspace Clippy with
warnings denied, and an ordinary release build. The modern replay verifies
normalized archive bytes and independent trees, including filters and boundaries;
all seven timed modern workloads also pass own/cross extraction and frozen byte
comparison before timing. Both C references pass validity and cross-extraction preflight. Rust normalized
bytes match frozen C. All seven newer-C outputs differ in normalized bytes; newer
C is a throughput comparison, not the byte oracle. Compression records each
archive size/hash, and paired extraction always uses the same frozen-C archive.
The other 640 modern cases are preserved, not claimed rerun. Legacy original
coverage remains 48 UHA02, 68 UHA03 and 103 UHA04; missing valid UHA03 method-78/79
fixture acquisition stays deferred. Non-ARM execution/compilation was not rerun.

Initial full source snapshot, baseline binary and identities were saved before
edits. Each integration has a source/patch checkpoint before long tests and a
pinned executable before timing. Restores use fresh source timestamps; every
candidate build log confirms core recompilation. Final source identity matches
the measured combined build. The final audit checks sample ordering, log/input/
binary hashes, medians, reference quarantines, original trees and production scope.
Final completion-gate and snapshot evidence are recorded alongside `RESUME.md`.

Two test-authoring issues (a test initially placed inside an impl and Clippy
style diagnostics) were corrected before candidate testing; failed logs remain.
A profile-input path lookup and Python bytecode-cache sandbox restriction were
also resolved without altering codec results. No correctness mismatch occurred.

## Archive measurements and retention

One excluded warmup per binary/operation; eight sequential alternating measured
pairs per comparison. Native `wait4` wall/CPU/RSS; cleanup, hashes and tree checks
outside timing. Warm filesystem cache, no affinity or fsync. No build, test,
profiler or other task-owned timing batch overlaps these measurements.
Modern inputs are fixed Silesia prefixes, seeded skewed/random bytes, repetition
and a one-byte control. Legacy measurements use original archives, with text,
executable, multimedia, random, tiny, repetitive, dictionary and solid controls.

| Integration | Primary comparisons | Confirmation | Focused resolution |
| --- | ---: | ---: | ---: |
| UHA02 only | 59 | 32 | — |
| UHA03 only | 89 | 44 | — |
| Modern LZP, both directions | 42 | 8 | — |
| Final combined legacy | 125 | 65 | 19 |

Total: 483 valid end-to-end comparisons,
7,728 measured executions and 966 excluded
warmups, plus seven kernel comparisons. The final primary compares both C
references wherever supported: frozen C for UHA04 controls and modern workloads,
newer C for early formats and the others. Fifteen newer-C UHA02 attempts across
three batches reproduce the known incorrect directory trees and are quarantined;
no ratio is reported for them. Their actual trees match the fixture's recorded
C limitation, while Rust matches the independent expected tree.

Final combined changes versus previous accepted Rust; negative means less time:

| Archive | primary wall / CPU | confirm wall / CPU | resolve wall / CPU |
| --- | --- | --- | --- |
| `R02EXE1.UHA` | -4.61% / -4.74% | -5.78% / -5.32% | -4.71% / -5.18% |
| `R02EXE2.UHA` | -5.66% / -6.00% | -7.96% / -7.85% | -5.48% / -5.49% |
| `R02EXE3.UHA` | -4.67% / -5.35% | -5.66% / -5.60% | -6.15% / -6.39% |
| `single_random_m3.uha` | +0.06% / -1.41% | -0.03% / -2.45% | -2.41% / -3.01% |
| `single_image_m1.uha` | -3.38% / -3.55% | -1.79% / -2.06% | -1.71% / +0.12% |
| `single_image_m2.uha` | -0.62% / -2.24% | -5.63% / -3.12% | -0.85% / -0.80% |
| `single_image_m3.uha` | -5.10% / -4.42% | -2.52% / -0.82% | +0.43% / +0.04% |

The UHA02 executable benefit also repeated in both caller-isolated rounds.
UHA03 random-m3 CPU improves in all isolated/combined rounds; combined wall time
is neutral in the first two rounds and improves in the last, so no broad UHA03
elapsed-time improvement is claimed. Image gains also vary.

Tradeoffs and uncertainty are not hidden in an average:

| Archive | primary wall / CPU | confirm wall / CPU | resolve wall / CPU |
| --- | --- | --- | --- |
| `R02ONE1.UHA` | +2.83% / -0.36% | +3.89% / +4.44% | +1.33% / -1.30% |
| `R02ZERO1.UHA` | +2.57% / +0.64% | +4.37% / +0.64% | -1.19% / +0.36% |
| `alz_mm_c32_bmp.uha` | +5.71% / +3.98% | +2.48% / +1.91% | -1.84% / -1.86% |
| `alz_mm_g8_bmp.uha` | +2.30% / +2.96% | +1.32% / +0.99% | -2.58% / -1.94% |
| `alz_mm_small_wav.uha` | -1.98% / -0.19% | +5.82% / +7.44% | +2.45% / +1.43% |
| `pw_m2.uha` | +0.45% / +0.20% | +2.69% / +3.02% | +0.04% / -0.27% |
| `full_m2_mmoff.uha` | -0.42% / -0.43% | +0.26% / +0.30% | +0.54% / +0.41% |
| `full_mz_mmoff.uha` | -1.12% / -0.37% | -0.98% / -0.81% | +0.19% / +0.10% |

For example, C32's first two regressions are about 0.14–0.35 ms elapsed and
0.09–0.18 ms CPU, then reverse. ONE1 adds about 0.11–0.20 ms in the first two
rounds; its final wall delta remains positive but CPU turns negative. Small-WAV
has a late regression and is not a demonstrated win. Keep these mixed results
visible: retention is justified by the repeated larger EXE benefit and exact,
small portable change, not by an aggregate average or a promise that all inputs
get faster. Full per-case wall/CPU/RSS samples, archive sizes and C comparisons
are in the JSON. RSS variation is reported there; model allocation/layout is
unchanged and no memory-saving claim is made.

Modern split-pass measurements versus previous Rust:

| Workload / operation | Primary wall / CPU | Confirm wall / CPU |
| --- | --- | --- |
| normal / compress | -0.64% / -1.16% | +0.38% / -0.09% |
| normal / extract | +1.42% / +1.40% | -1.20% / -0.71% |
| heavy / compress | -0.11% / +0.06% | +0.05% / -0.59% |
| heavy / extract | +0.07% / +0.01% | -1.90% / -2.20% |
| tiny / extract | +2.11% / +2.96% | +1.60% / +2.87% |
| repetitive / extract | +2.48% / +1.51% | +1.32% / +1.66% |

Heavy extraction's later improvement does not repeat its first-round result;
compression is essentially neutral. Tiny and repetitive extraction regress in
both rounds. Reject the split pass and retain its boundary tests.

## Evidence and resumption

[Structured evidence](legacy-neon-10.json) embeds every comparison, profile,
source/binary identity, candidate patch, runner source, actual assembly, all 91
modern parity cases and validation statuses. Raw artifacts are preserved under
`build/legacy-neon-10/`; `RESUME.md`, `audit.json` and the final source snapshot
provide checkpoints without restarting the campaign. Existing earlier artifacts
and workflows are untouched. The report does not replace the earlier full README
comparison with an incomplete new headline table.

Run from the managed worktree with the plan's cached offline Cargo environment.
Use a fresh isolated worktree at the recorded base for reproduction, apply the
chosen embedded candidate patch, then rebuild before timing. Preserve existing
artifacts; commands creating immutable checkpoints must use fresh directories.
The retained raw runner recipes are:

```sh
python3 build/legacy-neon-10/validate-stage.py both
python3 build/legacy-neon-10/benchmark-legacy.py both
python3 build/legacy-neon-10/benchmark-legacy.py both confirm
python3 build/legacy-neon-10/benchmark-legacy.py both resolve
```

The modern experiment has separate `implementation-modern`, `modern-parity.py`
and `benchmark-modern.py` checkpoints; it requires its own source/binary identity
and must not be run against the retained legacy build. `profile-run.py` is an
isolated diagnostic build; `kernel.py` is an explanation probe. Neither supplies
ordinary archive throughput. The final task gate is:

```sh
cargo test --release --locked -p uharc-core --lib
```
