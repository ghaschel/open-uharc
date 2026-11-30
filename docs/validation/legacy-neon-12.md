# Legacy/NEON task 12 — masked fallback rows

Date: 2026-11-30. Decision: **retain fused fallback-row construction only for UHA03/UHA04 LZP**.
Task 12 is complete. Tasks 13–28 remain pending.

The legacy LZP callers now build their masked row and widened totals in one loop.
Their actual inlined mask loops become NEON operations. The original row builder
remains in other callers: separate PPM and ALZ experiments did not justify their
changes. Task 11's direct cost/encoder totals and all descending symbol searches
remain unchanged. This is a legacy decoding improvement, not a general modern
compression speedup or a claim about other architectures.

On the final build, the four larger UHA04 LZP extraction cases use 35.55–41.98%
less elapsed time and 36.81–42.85% less CPU time than task 11. Random LZP extraction
uses 58.49% / 54.78% less elapsed time for UHA03 / UHA04. Smaller cases are mixed.
Modern `mx` compression costs 3.52% then 2.76% more CPU time on unchanged modern
source; retain this measured whole-binary tradeoff without attributing its cause.

The retained change includes two independent row regression tests and a crate-private helper. No new
heap allocation, dependency, unsafe code, CPU dispatch or public API. GitHub
Actions remain disabled. This task is committed separately; task 13 remains pending.

## Source, build and measurement identities

Base `6d7e4a9135e7e9b05a488d52a9bc1a4de9f24fd3`, branch
`codex/legacy-neon-experiments`. Native Apple M3 Max, Rust 1.98.1 / LLVM 22.1.8;
ordinary thin LTO and one codegen unit, without native CPU flags or PGO.
Initial checkpoint records compiler/OS metadata. Hardware identity follows the
same-host campaign. Both C references are independently pinned, not rebuilt or
silently updated; newer C remains upstream `dde87c26501855069580ea44359b00519f9e4eaf`.

| Binary | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | 504726d6b0af14698f9bd949aa3e13e5a6710282c12b16a222a858718e2c2d71 | 1418576 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| final accepted Rust | c55a64067f9470d1b52a880d0baf9675806cea3dc467eb489d2504766769f9e9 | 1418576 |

Every archive comparison uses one excluded warmup per binary followed by eight
alternating measured pairs. Cleanup, hashes and verification are outside timed
intervals; builds, tests and profilers do not overlap timing runs. Each sample
retains elapsed/CPU time, RSS, archive size/hash, command and correctness evidence.
Negative percentages below mean less time: `100 * (candidate/reference - 1)`.
Each percentage cell is **elapsed / CPU**, not a throughput percentage.

There are 629 valid archive comparisons,
10,064 measured samples and 1,258 warmups.
The 36 valid kernel comparisons contain 576 measured processes and 72 warmups,
with 512,000 operations per process. Keep the invalid first probe separate from
these totals; its partial timings are not performance evidence.

## Profiling and mechanism

An isolated diagnostic build verified all 219 original legacy trees and profiled
modern `mz`, `m1` and `mx` compression/test operations on normal and skewed inputs:
231 operations total. Relevant row-builder call counts:

| Caller | Legacy corpus / normal modern operation | Heavy modern operation |
| --- | ---: | ---: |
| UHA03 LZP | 54,962 | — |
| UHA04 LZP | 543,483 | — |
| UHA03 PPM decode | 4,481 | — |
| UHA04 PPM decode | 216,331 | — |
| UHA04 ALZ decode | 306,953 | — |
| Modern PPM, each encode/decode | 32,516 | 224 |
| Modern ALZ `m1` decode | 34,143 | 224 |
| Modern LZP `mz` decode | 63,463 | 304 |

The shared row helper is called 1,928,390 times across the diagnostic operations,
including older cost-only queries. Of these, 1,671,112 have no exclusions,
200,676 have one to four, and 56,602 have five or more. Older cost-only queries
are deliberately left on their original path. Modern LZP already constructs
its block totals locally and is unchanged. Diagnostic timings include bookkeeping
and enclosing work; counts motivate experiments, not additive cycle attribution.

The standalone original `novel_weights` already emits 32 NEON mask blocks and
widened reductions. That does **not** describe every inlined caller: both legacy
LZP `symbol` functions contain scalar per-lane branches for row construction,
followed by a vector sum. The fused variant replaces those branches with a loop
of four `cmeq.8h` / `and.16b` blocks, stores and widened `uaddw` / `uaddw2` sums.
Both old and new paths inline in LZP, so removal of a function call is not the
explanation. The unused full fallback total is eliminated in these callers.

A separate branchless-mask control keeps the original separate sums. It also
vectorizes inside UHA04 LZP and recovers most of the archive gain; its 32 unrolled
mask blocks differ from the fused loop. Direct paired comparisons generally favor
the fused version by roughly 1–3% CPU on larger controls. Thus most of the gain
comes from actual caller vectorization, with a smaller benefit from fusion.
Neither the standalone kernel result nor task 11's earlier work removal is
presented as the full archive-level improvement.

The outlined fused kernel improves CPU time by 4.32–12.89% over its already-vectorized
baseline across all 12 density/exclusion configurations. Explicit 8/16-lane
accumulator forms are slower and are not integrated. Full results, actual caller
assembly and the branchless control remain in the structured evidence.

Each selected u16 weight widens before accumulation. Exact totals are at most
`256 * 65535 = 16776960`, safely within u32. Exclusions accumulate removed mass
positively and clear each lane, so duplicates contribute only once. A single
subtraction follows; total fallback mass is unaffected. Every returned lane,
caller interval order and existing later wrapping remain exact.

### Rejected optimized-code probe

The first fused prototype used a subtraction recurrence over exclusions. The
independent check failed before production integration: for four duplicate
exclusions and maximal weights, the optimized build returned `4278321406` instead
of `16645890`. Debug computes the correct result; optimized builds fail even
with loop and SLP vectorization disabled. Actual assembly shows incorrect
combination of unrolled subtraction accumulators. This is a local code-generation
finding for the pinned toolchain, not an upstream-confirmed compiler issue.

Preserve the source, three reproduction builds/logs and disassembly. Do not count
its six completed partial timing comparisons as valid candidate evidence. The
positive removed-mass form passes 24,624 independent full-row checks before new
timings; the final tests exercise both the original and fused functions. No
production compiler flags are changed to hide the problem.

## Correctness and checkpoints

Two new tests pass original production before the experiments. Independent
set-union and u64 oracles check every output lane, dense/empty contexts, high-bit
counts, zero/maximal weights, rotation across lane boundaries, duplicate/reversed
exclusions through 512 entries, and exact totals above 65535. The final tests
apply the same independent expectations to both implementations. Existing frozen
model/stream tests and archive trees cover the consuming coders, reset/error
boundaries, dictionary wrap, filters and solid members.

Eight isolated integrations (seven fused callers plus the branchless control),
the combined build, and the final crate-private build each pass 68 debug and
68 release core tests, formatting, all-target/all-feature workspace Clippy with
warnings denied, an ordinary release build, and all 219 original legacy trees.
The rejected modern PPM and ALZ builds additionally pass all 112 affected `-mx`
and 290 affected `-m1/-m2/-m3` frozen parity cases respectively. These are separate
candidate validations, not a final rerun of all 731 modern cases.

The combined build passes 249 workspace tests in both debug and release. Two
standalone child fixtures are intentionally ignored and invoked by their parent
tests. Author review then narrows the helper to `pub(crate)` to preserve the
public API. That changes the executable hash, so the accepted build gets fresh
core checks, all 219 original trees, 249 release workspace tests and its own
complete timing matrix. Its modern source is restored exactly; five modern
compression/extraction controls verify normalized frozen-C bytes and file trees.
The final completion gate is recorded separately in the evidence.

Original coverage remains 48 UHA02, 68 UHA03 and 103 UHA04 archives. Valid UHA03
method-78/79 fixture acquisition remains deferred. All selected legacy C timing
rows verify; frozen C is used only for UHA04, while the UHA03 and unchanged UHA02
controls use previous Rust and newer C. Existing known C limitations elsewhere
are not erased by this selection. Modern newer-C outputs pass own/cross extraction
but differ from frozen-C normalized bytes in all 27 preflight configurations;
they are throughput references, not the byte oracle. The JSON records validity and equality separately.

## Final legacy results

All final-source archive comparisons below use the accepted executable, after
the visibility correction. Each row retains the archive's exact bytes and checks
its independent expected file tree on every extraction. LZP also handles metadata
in other methods, so STORE/LZ78 selections are low-call controls; UHA02 TEXT1 is
an unchanged decoder control.

### UHA03 extraction

| Archive | Versus previous Rust | Versus frozen C | Versus newer C |
| --- | --- | --- | --- |
| filt_fax_mz.uha | -6.33% / -4.51% | Not compared | -5.54% / -6.49% |
| lzp_md1.uha | -0.93% / -1.16% | Not compared | +5.95% / +8.35% |
| lzp_small.uha | -7.85% / -10.08% | Not compared | +17.28% / +20.67% |
| lzp_small_md1.uha | -3.47% / -5.34% | Not compared | +19.57% / +19.98% |
| single_image_mz.uha | -3.57% / -5.95% | Not compared | +10.40% / +17.30% |
| single_random_mz.uha | -58.49% / -63.07% | Not compared | -67.20% / -72.19% |
| single_sound_mz.uha | -4.15% / -3.77% | Not compared | -2.34% / -3.13% |
| single_text_mw.uha | -7.03% / -4.82% | Not compared | +4.62% / +11.21% |
| single_text_mz.uha | -5.37% / -2.78% | Not compared | +3.85% / +5.82% |
| single_zeros_mz.uha | -7.37% / -3.43% | Not compared | +2.38% / +14.96% |

### UHA04 extraction

| Archive | Versus previous Rust | Versus frozen C | Versus newer C |
| --- | --- | --- | --- |
| filt_exe_mz.uha | -39.78% / -40.71% | -50.94% / -52.11% | -45.01% / -45.43% |
| filt_fax_mz.uha | -7.48% / -9.18% | -10.66% / -10.73% | +8.06% / +6.40% |
| filt_media_mz.uha | -35.55% / -36.96% | -51.64% / -53.30% | -45.03% / -46.75% |
| full_m0_mmoff.uha | +3.63% / +0.14% | +14.59% / +19.83% | +27.42% / +34.00% |
| full_mz_mmoff.uha | -41.98% / -42.85% | -55.93% / -57.04% | -48.04% / -48.87% |
| full_mz_mmon.uha | -35.93% / -36.81% | -46.99% / -49.10% | -38.33% / -39.43% |
| lzp_md1.uha | -8.08% / -7.52% | -11.67% / -15.24% | +7.35% / +7.73% |
| lzp_md32m.uha | -20.44% / -21.03% | -34.03% / -34.70% | -16.96% / -18.02% |
| lzp_small.uha | -10.84% / -11.03% | -0.16% / -0.31% | +24.70% / +29.40% |
| lzp_small_md1.uha | -7.78% / -8.63% | -6.90% / -6.92% | +19.27% / +23.41% |
| single_image_mz.uha | -9.17% / -2.82% | +3.14% / +6.51% | +2.61% / +6.37% |
| single_random_mz.uha | -54.78% / -59.59% | -66.16% / -70.87% | -64.33% / -69.86% |
| single_sound_mz.uha | -5.56% / -6.15% | -12.53% / -11.12% | +11.94% / +12.80% |
| single_text_mw.uha | -1.08% / -2.65% | +7.33% / +5.37% | +16.01% / +14.77% |
| single_text_mz.uha | -7.44% / -6.36% | -12.00% / -12.85% | +13.65% / +17.30% |
| single_zeros_mz.uha | -7.39% / -2.82% | -0.50% / +0.69% | +9.33% / +11.06% |

The unchanged UHA02 control, full elapsed/CPU/RSS medians, all input sizes, and
the earlier isolated/combined comparisons are retained in JSON. Tiny-input time
includes process startup and filesystem overhead; do not interpret a noisy
percentage as a proven kernel effect. Targeted repeats keep the unfavorable
small-control observations visible:

| Control | Final primary | Final repeat |
| --- | --- | --- |
| UHA03 single_image_mz.uha | -3.57% / -5.95% | -0.65% / +1.56% |
| UHA03 single_text_mz.uha | -5.37% / -2.78% | -0.90% / +2.23% |
| UHA03 single_zeros_mz.uha | -7.37% / -3.43% | +0.19% / +0.89% |
| UHA02 R02TEXT1.UHA | -2.02% / -0.77% | +0.16% / -1.17% |
| UHA04 single_image_mz.uha | -9.17% / -2.82% | -3.53% / -0.21% |
| UHA04 single_text_mz.uha | -7.44% / -6.36% | -1.53% / -2.78% |
| UHA04 single_zeros_mz.uha | -7.39% / -2.82% | +0.02% / +4.13% |

No model allocation/layout change is made. Observed process RSS varies and
remains in the raw samples; this task makes no memory-saving claim. The retained
larger-workload benefits do not imply that every tiny archive improves.

### Modern controls on the final build

Normal modern input is 12 Silesia prefixes of 64 KiB each (768 KiB total), spanning
text, executable, binary and multimedia data. All modern codec source, including
task 11's ALZ encoder optimization, is restored. These controls measure any
incidental whole-binary effects; they are not modern SIMD-gain claims.

| Method / operation | Final primary | Targeted repeat |
| --- | --- | --- |
| m1 / compress | -0.47% / -0.31% | — |
| m1 / extract | +0.19% / +0.24% | — |
| m2 / compress | +0.69% / +0.69% | -0.37% / -0.46% |
| m2 / extract | +2.20% / +1.54% | +0.60% / +0.07% |
| m3 / compress | -0.35% / -0.23% | — |
| m3 / extract | +0.49% / +0.97% | — |
| mx / compress | +3.44% / +3.52% | +2.57% / +2.76% |
| mx / extract | -2.33% / -2.50% | -1.47% / -1.72% |
| mz / compress | +2.17% / +1.88% | — |
| mz / extract | +0.39% / +0.73% | — |

The `mx` compression cost repeats: +3.44% / +3.52% elapsed/CPU, then
+2.57% / +2.76%. Its extraction improves in both final runs. The `m2` extraction
CPU increase falls from +1.54% to +0.07% on repeat. Treat these as measured
whole-executable effects with unproven cause, and carry the `mx` compression
cost forward into final acceptance. No universal speedup is claimed.

## Rejected caller integrations

The UHA04 PPM full-mixed initial improvement fails to repeat; other hot workloads
flip or stay near neutral. Modern PPM compression regresses twice and its apparent
random extraction gain reverses. Representative paired evidence:

| Caller / operation | Primary | Confirmation |
| --- | --- | --- |
| filt_exe_mx.uha | +1.97% / +2.00% | -0.45% / +0.17% |
| full_mx_mmoff.uha | -4.49% / -4.80% | -0.58% / -0.52% |
| ppm_media.uha | +2.10% / +2.30% | +0.80% / +0.74% |
| modern PPM normal / a | +1.68% / +1.79% | +1.95% / +3.44% |
| modern PPM normal / x | -2.38% / -2.39% | -0.09% / -0.12% |
| modern PPM random / x | -6.71% / -8.00% | +6.91% / +7.15% |

UHA03 PPM and UHA04 ALZ have no convincing larger-workload benefit; their small
improvements and regressions remain in their full matrices. Modern ALZ `m2`/`m3`
extraction is near neutral, while encode controls and random extraction are mixed.
Reject these integrations without treating the generic kernel win as sufficient.
The shared original row builder stays unchanged for these callers.

## Evidence and resumption

[Structured evidence](legacy-neon-12.json) embeds all valid comparisons and raw
samples, the separately rejected probe, source/binary identities, actual assembly,
profiles, correctness statuses, parity cases, candidate patches, runner source
and an artifact manifest. Raw artifacts remain under `build/legacy-neon-12/`.
`initial/`, baseline-test snapshots, every `implementation-*` checkpoint and pinned
binary precede long checks. Per-comparison and per-case reports support resumption;
`RESUME.md`, `audit.json`, the final immutable checkpoint and publication record
identify the finish. All earlier task artifacts remain intact.

Author review checks full-row equivalence, bounds and widened sums, duplicate
exclusions, caller isolation, private visibility, unchanged searches/costs,
actual generated code and honest gain attribution. Only the new helper, its two
legacy LZP imports and two tests change production/test code. No independent
reviewer or delegated agent was used. No workflows are modified or enabled.

Reproduce in a fresh checkout at the recorded base with the plan's offline Cargo
environment. Apply the chosen embedded implementation patch and rebuild with
fresh source mtimes before using `target/release/uharc`. Verify binary identities;
never infer the candidate from Cargo freshness alone. Preserve immutable existing
checkpoints and use fresh output directories for a new campaign. Raw runner recipes:

```sh
python3 build/legacy-neon-12/validate-stage.py accepted
python3 build/legacy-neon-12/benchmark-legacy.py accepted
python3 build/legacy-neon-12/benchmark-accepted.py controls
python3 build/legacy-neon-12/benchmark-legacy.py accepted resolve
python3 build/legacy-neon-12/benchmark-accepted.py controlrepeat
python3 build/legacy-neon-12/collect-report.py
```

Completed timing rows resume rather than being silently replaced. Kernel and
isolated caller runners are embedded separately. The audit checks source/binary/log
hashes, sample order, medians/deltas, archive bytes and actual extracted trees.
The root README's prior full comparison remains a labeled acceptance snapshot;
this focused task does not replace it with incomplete campaign totals.
