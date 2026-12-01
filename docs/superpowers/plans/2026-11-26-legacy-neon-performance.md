# Legacy and ARM NEON Performance Implementation Plan

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task. Execute only the numbered task requested by the user; do not automatically advance or delegate. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Improve native M3 Max throughput while preserving exact UHARC behavior,
then publish fresh, reproducible comparisons against both C references.

**Architecture:** First remove portable algorithmic overhead in legacy decoding.
Then optimize one vectorizable mechanism at a time behind bounded, safe Rust
interfaces, retaining portable behavior and the core no-unsafe policy.

**Tech Stack:** Existing Rust/Cargo workspace, native macOS ARM64, compiler
auto-vectorization and selectively evaluated safe NEON abstractions, existing
Rust parity/benchmark tooling, and separately executed pinned C references.

**Spec:** [Legacy and ARM NEON performance scope](../specs/2026-11-26-legacy-neon-performance.md).

Date: 2026-11-26. Status: all 30 tasks complete, including fresh final acceptance and README. Historical pre-merge acceptance/README remain preserved.
[Task 1 results and retained decision](../../validation/legacy-neon-01.md).
[Task 2 results and retained tradeoff](../../validation/legacy-neon-02.md).
[Task 3 run batching results and retained tradeoff](../../validation/legacy-neon-03.md).
[Task 4 smaller LZP tables and results](../../validation/legacy-neon-04.md).
[Task 5 plain ALZ copying and results](../../validation/legacy-neon-05.md).
[Task 6 safe NEON experiment path](../../validation/legacy-neon-06.md).
[Task 7 rejected LZP search experiment](../../validation/legacy-neon-07.md).
[Task 8 rejected early-format literal searches](../../validation/legacy-neon-08.md).
[Task 9 rejected cumulative update variants](../../validation/legacy-neon-09.md).
[Task 10 retained legacy rescaling and rejected modern split pass](../../validation/legacy-neon-10.md).
[Task 11 retained ALZ masked totals and rejected PPM vector rewrites](../../validation/legacy-neon-11.md).
[Task 12 retained legacy LZP fallback rows and rejected other callers](../../validation/legacy-neon-12.md).
[Task 13 retained legacy LZP/ALZ fallback searches and rejected other callers](../../validation/legacy-neon-13.md).
[Task 14 retained bounded ALZ match comparison](../../validation/legacy-neon-14.md).
[Task 15 LZP match comparison results](../../validation/legacy-neon-15.md).
[Task 16 rejected RLE literal scan](../../validation/legacy-neon-16.md).
[Task 17 results](../../validation/legacy-neon-17.md).
[Task 18 results](../../validation/legacy-neon-18.md).
[Task 19 results](../../validation/legacy-neon-19.md).
[Task 20 results](../../validation/legacy-neon-20.md).
[Task 21 results](../../validation/legacy-neon-21.md).
[Task 22 results](../../validation/legacy-neon-22.md).
[Task 23 results](../../validation/legacy-neon-23.md).
[Task 24 results](../../validation/legacy-neon-24.md).
[Task 25 results](../../validation/legacy-neon-25.md).
[Task 26 results](../../validation/legacy-neon-26.md).
[Task 27 results](../../validation/legacy-neon-27.md).
[Task 28 results](../../validation/legacy-neon-28.md).
[Pre-merge full comparison](../../validation/legacy-neon-29.md) and
[README verification](../../validation/legacy-neon-30.md) cover the accepted
source after task 4. The user brought tasks 29–30 forward before merging and
before further experiments; this does not complete the campaign. Task 5 is now
measured separately after the merged baseline; task 6 establishes the experiment
path. Tasks 7–9 record rejected search and update experiments. Task 10 retains early
legacy rescaling and rejects the modern split pass. Task 11 retains direct ALZ
encoder totals and rejects PPM vector rewrites. Task 12 retains fused legacy LZP
fallback rows and rejects the PPM/ALZ integrations. Task 13 retains detached
legacy LZP and scalar legacy ALZ fallback searches. Task 14 retains bounded
16-byte comparisons in modern ALZ match search. Task 15 completes LZP match
comparison: retains guarded word comparisons, reducing CPU time by 30.71–31.07% on 14 MiB repetitive compression and 13.06–14.09% on 896 KiB. Mixed-data gains are small and provisional; a decoding-control cost did not repeat. The vector integration is rejected in favor of the faster portable implementation.
Task 16 rejects the RLE vector scan: long kernels improve about 37% and literal-heavy
archives 3.61–5.48%, but mixed gains are small and escape-heavy costs are inconsistent
(up to +5.56% CPU). The original eight-byte scanner is restored exactly; two independent
tests and all evidence remain.
Task 17 retains guarded word-based RLE run counting: 4/16 MiB runs use 26.07–26.26% /
34.95–35.41% less compression CPU, with exact bytes and frozen progress traces. Short
runs improve 2.25–2.60%; mixed gains remain small and provisional. The NEON alternative
is rejected after direct archive comparisons; its small extra long-run gain costs more
on escape-heavy input.
Task 18 rejects the UHA02 marker-scan integrations: real NEON improves original-member
kernels by 14.33–44.35%, but archive gains are small or inconsistent and dense-marker
kernels cost 12.43–20.17% more CPU. The original scalar scan is restored exactly. Two
new tests preserve 15,527 frozen transform cases and hand-derived relocation boundaries.
Task 19 retains portable word scanning in both modern executable-transform directions:
sparse/marker-free LZP compression uses 7.62–10.54% less CPU and extraction 9.30–10.56%
less CPU. Real-executable archive changes remain near noise. Table-heavy extraction
costs 1.43–2.68% more CPU; that tradeoff is recorded explicitly. The NEON integration is
rejected after a larger table-heavy cost. One new test preserves 8,872 frozen complete
outputs across 2,218 inputs.
Task 20 rejects relocation byte-plane shuffling as low value: the candidate emits NEON
ld4/st4, but maximum-table LZP extraction costs 4.48–5.27% more CPU and ALZ extraction
2.89–4.85% more CPU. Real-executable changes remain near noise. The exact task 19
production source is restored; two independent tests and all evidence remain.
Task 21 retains bounded forward multimedia filtering for strides 1/2/3. Final-candidate
LZP compression uses 9.64–9.87%, 1.79–2.22% and 11.17–11.28% less CPU respectively;
mixed media uses 4.79–5.50% less. Stride 2 remains a small provisional gain. Stride 4 is
rejected after 47.92–55.16% kernel regressions. Inverse behavior is unchanged, and all
negative/control samples are preserved.
Task 22 retains inverse sign/byte prefix reconstruction only for stride 3 (24-bit BMP).
LZP extraction uses 13.94–14.56% less CPU and LZ78 5.73–6.35% less;
recognized-noise/long-toggle LZP gains are 4.45%/12.62%. This is a portable prefix
improvement, not a new NEON gain. Strides 1/2 are closed as low value and stride 4
regresses; task-21 forward code remains unchanged. Small mixed gains and all control
costs remain explicit.
Task 23 rejects all predictor-arithmetic rewrites: modern ALZ/PPM changes stay near
noise, and legacy has no consistent gain. Baseline production is restored exactly, with
three complete-state tests retained.
Task 24 rejects all error-accumulation rewrites: existing folds/adds already vectorize,
archive changes are inconsistent, and a PPM media gain falls from 2.09% to 0.63% in
confirmation. Production is restored exactly; three complete-state tests and all
measurements remain.
Task 25 rejects the attempted tag and symbol lookup rewrites. Scalar and packed tag
changes stay small and mixed in complete archives; the eight-symbol NEON kernel gains do
not carry through. Legacy tag packing and twelve-symbol packing regress captured-query
controls. Production is restored exactly, with three independent tests and all evidence
retained.
Task 26 retains a portable batched fax transpose. Original UHA03/UHA04 LZP fax
extraction uses 2.78–5.15% less CPU and LZ78 1.88–3.25% less across initial and repeat
runs. PPM gains remain small or inconclusive. The UHA03 zero-filled control costs
0.95–1.49% more CPU. This narrow-format result is not a new NEON gain; the retained
implementation compiles to scalar instructions.
Task 27 retains bounded library copies and output spans in modern LZP. Repeated
extraction CPU reductions are 35.00–35.09% on a long initialized source, 31.42–31.86% on
dictionary/block wrap, and 18.69–19.85% on a 31-byte period. General-data gains remain
small or inconclusive; the incompressible repeat costs 1.53% more CPU. Modern and legacy
ALZ manual copies are rejected. The main gain is history/state batching; packed output
inversion is present, but does not justify attributing the whole gain to NEON.
Task 28 rejects LZ78 phrase-emission rewrites. Modern long-phrase gains of 2–3% CPU cost
5.16% on incompressible input and 4.02% on executable input. Legacy fax improves 3.92%,
but dictionary controls cost up to 4.47%. Baseline loops already vectorize. Production
is restored exactly, with two direct original-vector boundary tests retained. Fresh
final acceptance and the README update follow.

The current user request authorizes uninterrupted tasks 23–30, including fresh final
benchmarks and the README update. Keep a separate commit between tasks; the
single-mechanism and preservation constraints below still apply.

## Global constraints

1. One task per user request, one measured mechanism per experiment. If several
   callers use a kernel, integrate and verify callers sequentially with separate
   controls. A task can finish with a retained change or a documented rejection.
2. Preserve existing uncommitted work. Commit each completed task before starting
   the next, per the user instruction on 2026-11-27. No automatic pushes, releases,
   workflow changes or broad cleanup. GitHub Actions stay disabled.
3. Preserve `#![forbid(unsafe_code)]` in `uharc-core`. Do not move custom unsafe
   codec code into a new crate merely to bypass that policy. Task 6 evaluates
   safe auto-vectorization first and any necessary safe Rust dependency explicitly.
4. Keep compression bytes, interval ordering, rounding/wrapping, allocation/error
   contracts, per-operation state, progress, filters and reset boundaries exact.
   No compression-ratio changes or wider format work in this campaign.
5. Keep the existing 731 modern cases and 219 original legacy archives (48 UHA02,
   68 UHA03, 103 UHA04). Record additions separately. Do not reopen deferred valid
   UHA03 method-78/79 fixture acquisition or claim complete format coverage.
6. Preserve both historical C and newer upstream C. The newer reference is
   upstream `dde87c26501855069580ea44359b00519f9e4eaf`; do not silently move it to a
   later upstream revision or assume all its encoders produce valid output.

## Working files and module boundaries

Paths below are relative to this performance worktree, not the older parent
checkout. `core/` in task file lists means `crates/uharc-core/src/`.

| Responsibility | Existing location |
| --- | --- |
| UHA02 arithmetic reader and repeated runs | `core/decoders/legacy02/model.rs` |
| UHA02 executable restoration | `core/decoders/legacy02/mod.rs` |
| Shared UHA02/UHA03 counts | `core/decoders/legacy_probability.rs` |
| UHA04 PPM cost/decoder | `core/decoders/legacy04/ppm/coding.rs`, `frequencies.rs` |
| UHA04 LZP counts and search | `core/decoders/legacy04/lzp.rs` |
| UHA04 ALZ plain copy and predictor | `core/decoders/legacy04/alz/mod.rs`, `predictor.rs` |
| Shared masked probability operations | `core/shared/probability.rs` |
| Modern ALZ search, models, copies and multimedia | `core/shared/alz/search.rs`, `byte_model.rs`, `codec.rs`, `state.rs`, `multimedia.rs`; `core/decoders/alz.rs` |
| Modern LZP history and probabilities | `core/shared/lzp/mod.rs`, `model.rs`; `core/decoders/lzp.rs` |
| Modern PPM costs, rows and record lookup | `core/shared/ppm/cost.rs`, `kernel.rs`, `record_table.rs`, `records.rs`, `predict.rs` |
| PPM multimedia and legacy predictors | `core/shared/ppm/mm.rs`; `core/decoders/legacy03/ppm/predictor.rs`, `core/decoders/legacy04/ppm/predictor.rs` |
| RLE scans and LZ78 phrase emission | `core/encoders/rle.rs`; `core/decoders/lz78.rs`, `core/decoders/legacy04/lz78.rs` |
| Executable, multimedia and fax transforms | `core/shared/filter/executable.rs`, `multimedia.rs`, `fax.rs` |
| Timing and correctness tooling | `tools/uharc-dev/src/benchmark.rs`, `tools/uharc-dev/examples/codec_timing.rs`, `bench/profiling.md` |
| Tests | `crates/uharc-core/tests/`, source-local model tests; `crates/uharc-cli/tests/legacy_early_corpus.rs`, `legacy04_corpus.rs` |

Only introduce `core/shared/simd.rs` if a genuinely shared, measured kernel needs
it; keep codec semantics in their owning modules. Public codec APIs stay unchanged.
Candidate kernels take bounded slices/fixed arrays and return the same scalar
totals, positions or transformed bytes as their portable counterparts. Retain
independent scalar test oracles. Do not create a general SIMD framework in advance.

Each task produces `docs/validation/legacy-neon-NN.md` plus structured evidence
when measurements are run. Put reproducible raw artifacts under
`build/legacy-neon-NN/`; preserve source/binary hashes and reproduction commands
in the durable report. Link results and mark the task complete here.

## Benchmark and validation gate used by every implementation task

- Pin the previous accepted Rust executable before editing. Profile the affected
  workload, state the hypothesis, and separate layout, algorithm and vector changes.
- Validate exact results before timing. Use independent fixtures/oracles rather
  than expectations generated by the candidate. Add boundary tests where the
  mechanism introduces risk; existing passing tests need not be made artificially red.
- Compare ordinary release builds on native ARM64, with one excluded warmup per
  binary/operation and at least eight alternating measured pairs for retained
  claims. Keep builds, tests and profilers out of timing runs. Preserve all samples.
- Report end-to-end elapsed/CPU time, RSS, archive size and verification. Kernel
  timing explains the mechanism but does not replace archive-level measurements.
  Test the opposite direction when a shared model changes.
- Inspect assembly for vector experiments. Compare the previous implementation,
  safe compiler-vectorized candidate, and explicit SIMD candidate only where
  supported. Do not call an ordinary source loop a scalar machine-code baseline
  without checking it. Do not globally disable vectorization in the production
  baseline or compare native ARM with a Rosetta executable.
- Keep short/tiny, incompressible, repetitive, text, executable, multimedia,
  dictionary-wrap and solid-boundary controls. Repeat only when uncertainty or a
  possible regression justifies it. A microbenchmark win alone is insufficient.
- Retain only a justified result. Record memory/time tradeoffs explicitly; do not
  hide regressions with a combined average or multiply earlier task percentages.
- Finish the task report and stop. Do not begin the next task automatically.

Run commands from the active performance worktree. In the new managed worktree,
the cached Cargo environment is
`CARGO_HOME=/Users/guilhermehaschel/Documents/Workspace/Personal/uharc/.worktrees/rust/build/cargo-home CARGO_NET_OFFLINE=true`.
Use that prefix on Cargo commands where needed. Choose focused tests from the affected
modules; examples are `cargo test -p uharc-core --test legacy04_models` and
`cargo test -p uharc-cli --test legacy_early_corpus`. Repeat affected arithmetic
tests with `--release` to catch profile-dependent overflow behavior.

For the standard nine-workload comparison, reuse the documented developer CLI:

```sh
target/release/uharc-dev benchmark \
  --baseline-binary references/c/macos-arm64/uharc \
  --binary target/release/uharc \
  --corpus build/parity/corpus-v1/inputs \
  --output build/legacy-neon-NN/frozen-c \
  --repetitions 8
```

Use a fresh output directory and the actual task number. Run separate comparisons
with the preceding Rust and newer C binaries. Reuse the legacy family runners
retained in task-15 structured evidence; keep independent expected-tree checks,
including the UHA02 directory cases where C's path mapping is incorrect. Do not
silently exclude a failing reference from a headline table: label its limitation.

## Phase A — Portable legacy improvements

### Task 1 — UHA04 PPM cost calculations

**Files:** `core/decoders/legacy04/ppm/coding.rs`, `core/shared/probability.rs`;
source-local probability/cost tests and `crates/uharc-core/tests/legacy04_models.rs`.

- [x] Pin campaign-start sources/diff and executable, using previous task-15 final
  Rust as the expected starting point. Audit frozen C and the existing newer
  `build/codec-performance-13/reference-c`; establish fresh UHA04 C measurements.
- [x] Replace the cost-only materialization of a 256-entry fallback row in
  `Frequencies::symbol_price` with direct totals/excluded mass, following the
  existing modern PPM helper. Leave actual row decoding and SIMD for later tasks.
- [x] Verify duplicate exclusions, empty/dense contexts, totals above 65535,
  caller-specific wrapping and exact frozen cost/decoder traces. Benchmark UHA04
  PPM extraction against previous Rust and newer C; publish the decision.

### Task 2 — UHA02 buffered arithmetic decoding

**Files:** `core/decoders/legacy02/model.rs` (`Range`); local reader tests.

- [x] Introduce a bounded bit reservoir and bulk renormalization without changing
  arithmetic intervals or adding reciprocal caching in the same experiment.
- [x] Compare consumed bits, code/span and errors with the existing reader over
  refill boundaries, all relevant bit offsets, tiny/truncated input and EOF tails.
- [x] Run affected UHA02 originals and arithmetic checks in debug/release, then
  measure combined-family extraction separately from STORE/LZP controls.

### Task 3 — UHA02 batched run updates

**Files:** `core/decoders/legacy02/model.rs`, `core/decoders/legacy_probability.rs`.

- [x] Batch updates only once the repeated-symbol context is stable. Preserve
  initial transformed bytes and contexts requiring per-byte updates. Use bounded
  contiguous dictionary fills where valid, including the wrap split.
- [x] Split batches at each rescale threshold and preserve the exact update count
  when output ends inside a run. Compare full model/history state with scalar
  repetition around 0x4000, multiple rescales, member limits and dictionary wrap.
- [x] Check UHA03 if shared helpers change. Benchmark run-heavy and mixed UHA02
  inputs against task 2 and C; report this mechanism independently.

### Task 4 — UHA04 LZP smaller probability tables

**Files:** `core/decoders/legacy04/lzp.rs`; local model tests and legacy04 fixtures.

- [x] Replace each 256-entry cumulative tree with 16 group summaries while
  retaining the 256 symbol counts. Keep this experiment ordinary safe Rust.
  For 330 rows of u16 values, the table reduction is 158,400 bytes (154.7 KiB),
  not a promise of the same observable peak-RSS reduction.
- [x] Verify every interval boundary, zero-frequency plateaus, exclusions,
  fallback rows 328/329, rescale/reset and member/dictionary boundaries. Do not
  assume UHA02/03's always-positive model has identical semantics.
- [x] Measure extraction, reset cost and memory against previous Rust/newer C.
  Retain the layout only with a documented result; later NEON tasks depend on
  whichever representation actually survives this experiment.

### Task 5 — UHA04 ALZ plain match copying

**Files:** `core/decoders/legacy04/alz/mod.rs`; legacy04 model/corpus tests.

- [x] Batch plain-group match copying and history maintenance without changing
  multimedia predictor paths. Reconstruct final history correctly for matches
  shorter than four bytes as well as long matches.
- [x] Preserve forward LZ expansion for distance < length: ordinary memmove is
  not equivalent when new output becomes the source of later bytes. Test distance
  1, 2 and other short periods, wrap, exact output end and partial final output.
- [x] Check future dictionary/history state as well as immediate bytes; benchmark
  plain ALZ and multimedia controls. Explicit vector copying remains task 27.

## Phase B — ARM NEON experiments, one mechanism per task

These are concrete candidates found in the current code. Later candidates are
deliberately lower confidence: a profile showing negligible opportunity can
close a task with evidence, without introducing speculative production code.
NEON processes 128-bit vectors; safe compiler auto-vectorization can already
produce those instructions. See [Arm's migration guide](https://learn.arm.com/learning-paths/cross-platform/vectorization-comparison/1-vectorization/)
and [Rust architecture APIs](https://doc.rust-lang.org/stable/core/arch/).

### Task 6 — Establish the safe NEON experiment path

**Files:** `bench/profiling.md`, `tools/uharc-dev/examples/codec_timing.rs` and its
tests; `core/shared/mod.rs`/new `simd.rs` only if justified. Cargo manifests and
lockfile only if a reviewed safe Rust dependency is actually selected.

- [x] Inspect current hot-loop assembly on M3 Max and record which kernels are
  already vectorized. Establish identical input/output boundaries for kernel and
  end-to-end comparisons without changing a production algorithm.
- [x] Prove a bounded safe implementation can emit NEON with the pinned compiler.
  Prefer auto-vectorization; evaluate a safe abstraction if needed, checking
  ARM backend, fallback, license, maintenance and compiler compatibility. Do not
  silently require nightly, change global CPU flags or weaken the core safety rule.
- [x] Make candidate/fallback paths independently testable without adding a user
  CLI switch. Use isolated experimental builds if suitable. Verify selection,
  bounds and non-ARM compilation where a target is available; record unavailable
  native-platform execution as untested. Record a no-go if safe NEON is not viable.

### Task 7 — UHA04 LZP group and symbol search

**Files:** `core/decoders/legacy04/lzp.rs`; task-6 helper only if reused.

- [x] Compare group totals in parallel, then use vector prefix sums/comparisons
  within the selected group, preserving descending symbol order and exclusions.
- [x] Exhaust interval edges, empty groups, zero plateaus and invalid points
  against the task-4 scalar oracle. Measure small contexts and dense rows.
- [x] Run UHA04 LZP parity and extraction benchmarks; keep arithmetic updates
  unchanged so selection cost is isolated.

Outcome: [rejected](../../validation/legacy-neon-07.md). The safe candidates
only partially vectorize; prefix scans remain scalar on the pinned compiler.
Repeated archive regressions justify keeping the accepted search. Retain the two
new oracle tests and all negative evidence; no production optimization is kept.

### Task 8 — UHA02/UHA03 group and symbol search

**Files:** `core/decoders/legacy_probability.rs` (`LiteralModel::interval`).

- [x] Vectorize group selection and within-group cumulative comparisons using
  this model's own interval contract, including the excluded lower half.
- [x] Compare every valid point for representative/rescaled models and reject
  invalid points exactly as before. Preserve first/last-symbol boundary choices.
- [x] Check and benchmark both UHA02 and UHA03 combined families independently.
  Their arithmetic coders remain unchanged.

Outcome: [rejected](../../validation/legacy-neon-08.md). Full-search and compact
group-only variants both regress archive extraction when staged independently in
each caller. The smaller variant wins eight of twelve isolated kernel cases but
still takes about 5–22% longer on representative repeated archive workloads.
Retain two independent interval tests and all 339 comparisons; production code
and the accepted CLI remain unchanged.

### Task 9 — Cumulative probability updates

**Files:** `core/decoders/legacy_probability.rs`, `core/decoders/legacy04/lzp.rs`;
other contiguous cumulative-row callers only after individual profiling.

- [x] Add the same increment to multiple affected cumulative entries per vector.
  Preserve unaffected lanes and per-symbol rescale timing. Do not try to vectorize
  arbitrary Fenwick pointer walks as though they were contiguous arrays.
- [x] Verify all symbol positions, unaligned starts, tails and threshold crossings
  against scalar updates; retain each caller's width and overflow semantics.
- [x] Benchmark updates and affected families, integrating callers sequentially.

Outcome: [rejected](../../validation/legacy-neon-09.md). The accepted loops already
use NEON for longer rows. Four-entry prefix chunks regress early-format workloads
and give no consistent LZP benefit. Eight-entry variable-row chunks improve some
kernels but fail to establish robust archive gains. Five independent integrations
and 450 comparisons are preserved. Retain four regression tests; production code
and the accepted CLI remain unchanged. Task 10 is pending.

### Task 10 — Frequency rescaling

**Files:** `core/decoders/legacy_probability.rs`, `core/decoders/legacy04/lzp.rs`,
`core/shared/lzp/model.rs`, `core/shared/ppm/fenwick.rs`, `core/shared/alz/byte_model.rs`;
legacy PPM frequency owners where profiling shows the same opportunity.

- [x] Vectorize independent count halving/rounding/flooring, preserving zero vs
  minimum-one rules per model. Rebuild totals with existing exact ordering first.
- [x] Test odd/even/maximal counts, repeated rescaling, floors and total rebuilds;
  widening before addition must preserve the original mathematical result.
- [x] Benchmark rescale-heavy controls and normal workloads in both directions;
  add each caller separately and reject call overhead that erases gains.

### Task 11 — Masked probability totals

**Files:** `core/shared/probability.rs`, `core/shared/ppm/cost.rs`,
`core/decoders/legacy04/ppm/coding.rs`, relevant ALZ/LZP sum callers.

- [x] Compare context counts with zero, select eligible weights and reduce in
  vectors without constructing a fallback row. Keep duplicate exclusion handling.
- [x] Preserve exact u32 block totals and any caller's intentional later u16
  wrapping. Test totals exceeding 65535 and exclusion lists containing duplicates.
- [x] Compare against task 1's cheaper algorithm, then benchmark affected encode
  and decode paths; do not attribute task 1's temporary-row/work removal to SIMD.

Outcome: retain portable ALZ encoder row removal, with 6.76% / 5.89% / 4.95%
less compression elapsed time on the 12 MiB mixed `m1` / `m2` / `m3` corpus.
Small random-input compression costs and RSS variation remain explicit. Baseline
PPM already vectorizes; reject the two fixed-16 integrations after archive tests.
Keep five independent tests. Each candidate passes 66 debug/66 release core
tests and all 219 original trees; affected modern replay covers 112 PPM cases
on the rejected build and 290 ALZ cases on the retained build. All 232 archive
comparisons, 156 kernel comparisons and checkpoints are preserved in the
[task report](../../validation/legacy-neon-11.md).

### Task 12 — Masked fallback-row construction

**Files:** `core/shared/probability.rs` (`novel_weights`) and its decoding callers.

- [x] Vectorize mask/select/store and exact totals where a caller genuinely needs
  the full row. Keep cost-only callers on task 11's no-materialization path.
- [x] Check every output lane, exclusions and widened totals against an independent
  scalar row; cover all-zero, dense and maximal frequency cases.
- [x] Measure affected PPM/LZP/ALZ fallback decoding and encode controls separately.

Outcome: retain fused row construction only in UHA03/UHA04 LZP. Actual inlined
mask/store loops vectorize; four larger UHA04 extraction cases use 35.55–41.98%
less elapsed time and 36.81–42.85% less CPU time on the final build. Small cases
are mixed; unchanged modern `mx` compression costs 3.52% then 2.76% more CPU.
Separate PPM/ALZ integrations are rejected. Two independent row tests, 68 debug/
68 release core tests and all 219 originals pass on each of ten candidate builds;
the final build also passes 249 release workspace tests. All 629 archive comparisons,
36 valid kernel comparisons, the invalid first probe and resumable checkpoints
are preserved in the [task report](../../validation/legacy-neon-12.md).

### Task 13 — Descending fallback symbol search

**Files:** `core/shared/lzp/model.rs`, `core/shared/ppm/kernel.rs`,
`core/decoders/legacy04/ppm/coding.rs`, applicable ALZ byte-model search.

- [x] Use vector block sums to skip ineligible ranges, then resolve the selected
  block without changing descending order, strict inequalities or accumulator
  wrapping. Keep this separate from row construction and direct group search.
- [x] Test points exactly at block/symbol boundaries, empty blocks, exclusions
  and wrap-sensitive accumulators against existing scalar/frozen traces.
- [x] Benchmark sparse and dense fallbacks per caller; preserve earlier rejected
  search experiments as controls rather than assuming a wider loop fixes them.

Outcome: retain detached NEON block reductions in UHA03/UHA04 LZP and scalar
block skipping in UHA04 ALZ. Four larger UHA04 LZP cases use 4.15–10.76% less
CPU across primary/confirmation passes; two larger-dictionary ALZ cases use
2.46–5.04% less CPU. Small inputs remain mixed. A 5.27% modern PPM extraction
CPU cost did not repeat (−0.41%); no persistent modern change is claimed.
PPM and modern LZP/ALZ integrations are rejected. Five independent tests remain;
14 builds each pass 73 debug/73 release core tests and all 219 original trees.
The final build passes 254 release workspace tests. All 934 archive comparisons,
120 kernel comparisons, source/assembly audits and resumable checkpoints are
preserved in the [task report](../../validation/legacy-neon-13.md).

### Task 14 — ALZ longest-match comparison

**Files:** `core/shared/alz/search.rs`; `crates/uharc-core/tests/alz_encode.rs`.

- [x] Compare bounded 16-byte chunks after the existing cheap short-prefix check;
  determine the first differing byte exactly. Keep search order and parser choices.
- [x] Test mismatches at every lane, alignment/tail, exact bounds and long matches;
  validate full match decisions, not only eventual round trips.
- [x] Compare ALZ fast/normal/best, long repetitive data and short-match controls
  against the retained word-at-a-time implementation and C.

Outcome: retain 16-byte comparison after the first eight-byte check. Actual
`Search::insert` emits NEON comparison/reduction instructions. Repetitive ALZ
compression uses 4.04–9.85% less CPU across final passes; best-mode mixed inputs
improve about 2%, while fast/normal mixed inputs stay near baseline. Unchanged
repetitive best-mode extraction costs 2.78% then 1.18% more CPU; small controls
remain explicit. Two new tests and 49,128 frozen full search decisions protect
bounds, mismatch ordering, inclusion and padding. All 75 debug/75 release core
tests, 290 affected ALZ parity cases, 219 original archives and 256 release
workspace tests pass. All 124 archive comparisons, 66 kernel comparisons,
source/binary identities and checkpoints are in the
[task report](../../validation/legacy-neon-14.md). Task 15 is pending.

### Task 15 — LZP match comparison

**Files:** `core/shared/lzp/mod.rs` (`encode_match`); LZP encode tests.

- [x] Compare complemented input with history in vectors where contiguous and
  initialized. Preserve the 255-byte limit, circular history, short-period repeats
  and subsequent rank-valid length reduction.
- [x] Check all mismatch lanes, distance zero/one/short periods, dictionary wrap
  and input tails. Compare exact accepted/rejected candidates and lengths.
- [x] Measure compression and unchanged decoding controls; short matches may favor
  the existing loop, so select a threshold only with repeatable evidence.

**Result:** [Task 15 validation and measurements](../../validation/legacy-neon-15.md).

### Task 16 — RLE literal-boundary scanning

**Files:** `core/encoders/rle.rs` (`literal_prefix`); RLE encoder tests.

- [x] Scan vectors for escape bytes and run-start patterns while preserving the
  existing literal/run split and token limits. Leave run-length counting unchanged.
- [x] Test patterns crossing vector boundaries, each escape value, all tail
  lengths, short runs and the 65,535-byte split boundary against the scalar oracle.
- [x] Benchmark mixed, incompressible, escape-heavy and short-run controls against
  the existing eight-byte scan; retain exact compressed output.

**Result:** Rejected after archive measurements; the production scanner is unchanged.
[Task 16 report and evidence](../../validation/legacy-neon-16.md).

### Task 17 — RLE run-length counting

**Files:** `core/encoders/rle.rs`; RLE encoder tests.

- [x] Broadcast the repeated byte and compare chunks to find the first mismatch.
  Preserve token splitting and task-16 literal scanning unchanged.
- [x] Verify all first-mismatch lanes, short/long runs, end-of-input and lengths
  around 65,535; compare exact output and progress with the previous encoder.
- [x] Measure long-run gains alongside short-run and mixed regressions.

**Result:** Retained; see the
[task 17 report and evidence](../../validation/legacy-neon-17.md).

### Task 18 — UHA02 executable-marker scanning

**Files:** `core/decoders/legacy02/mod.rs` (`inverse_executable`).

- [x] Find E8/E9 candidate bytes in vectors; retain scalar relocation processing
  and its skips. Recompute candidate validity after each modification/skip.
- [x] Check adjacent markers, markers inside operands, the final 15-byte tail,
  tiny inputs and mutation of bytes included in a previously loaded vector.
- [x] Validate transformed originals and benchmark executable-heavy UHA02 inputs.

**Result:** Rejected; see the
[task 18 report and evidence](../../validation/legacy-neon-18.md).

### Task 19 — Modern executable-marker scanning

**Files:** `core/shared/filter/executable.rs`; transform tests.

- [x] Apply vector candidate discovery to forward and inverse scanning, preserving
  their format classification, relocation rules, tables, skips and PPM-swap mode.
- [x] Test boundaries, dense markers, invalid targets, table transitions and tails
  against independent transformed fixtures, not only encode/decode round trips.
- [x] Benchmark filtered and unfiltered controls; do not reuse UHA02's distinct
  restoration semantics as an oracle.

**Result:** Retained; see the
[task 19 report and evidence](../../validation/legacy-neon-19.md).

### Task 20 — Executable relocation byte-plane shuffling

**Files:** `core/shared/filter/executable.rs` (`relocate`); transform tests.

- [x] Vectorize the four-plane byte interleave/deinterleave using bounded shuffles.
  Keep the dependent 16-bit delta calculation unchanged in this experiment.
- [x] Verify both directions, every tail/alignment, relocation length limits and
  rejection paths against the existing transformation bytes.
- [x] Benchmark relocation-bearing inputs; close as low-value if this work is
  negligible. This is separate from E8/E9 candidate scans.

**Result:** Rejected; see the
[task 20 report and evidence](../../validation/legacy-neon-20.md).

### Task 21 — Multimedia forward filtering

**Files:** `core/shared/filter/multimedia.rs`; transform tests.

- [x] Evaluate vector channel deltas and direction masks for strides 1/2/3/4.
  Derive the exact sign-state transition, including 0x80, before batching; the
  filter has per-channel history and is not independent byte subtraction.
- [x] Compare transformed bytes and carry state at every chunk boundary, header
  offset, direction flip and partial frame against the current implementation.
- [x] Benchmark each supported stride plus mixed compression controls against
  the already retained constant-stride loops; reject per-channel regressions.

**Result:** Retained for strides 1/2/3; stride 4 rejected. See the
[task 21 report and evidence](../../validation/legacy-neon-21.md).

### Task 22 — Multimedia inverse filtering

**Files:** `core/shared/filter/multimedia.rs`; transform tests.

- [x] Evaluate per-channel sign-prefix and byte-prefix reconstruction with exact
  carry state across vector chunks; leave task-21 forward behavior unchanged.
- [x] Validate arbitrary encoded byte patterns, wrapping sums, direction flips,
  stride 3, short tails and chunk continuity against an independent scalar oracle.
- [x] Benchmark extraction separately for each stride. If dependency/shuffle cost
  beats any vector benefit, retain scalar restoration with recorded evidence.

**Result:** Retained for stride 3; other strides rejected; see the
[task 22 report and evidence](../../validation/legacy-neon-22.md).

### Task 23 — Multimedia predictor arithmetic

**Files:** `core/shared/alz/multimedia.rs`, `core/shared/ppm/mm.rs`,
`core/decoders/legacy04/alz/predictor.rs`; corresponding legacy03/04 PPM predictors.

- [x] Vectorize independent multiply/add terms within one prediction where they
  are hot. Use existing integer widths, signedness and wrapping; no floating-point
  approximation or assumption that optional integer-dot instructions are required.
- [x] Compare predicted values and history after every symbol, including extrema,
  channel changes and wrap-sensitive cases. Do not batch dependent future symbols.
- [x] Integrate and benchmark one predictor caller at a time with filtered and
  plain controls; short five-term sums may not repay packing/reduction overhead.

**Result:** Rejected; see the
[task 23 report and evidence](../../validation/legacy-neon-23.md).

### Task 24 — Multimedia predictor error accumulation

**Files:** Same predictor owners as task 23, limited to error/score updates.

- [x] Evaluate simultaneous independent candidate errors and accumulator updates;
  leave task-23 prediction arithmetic and adaptation ordering unchanged.
- [x] Preserve signed folding, counter wrap, reset periods and first-minimum
  tie-breaking. Compare complete state immediately before/after adaptation.
- [x] Benchmark each affected predictor separately; do not assume channels are
  independent when the model carries global history between them.

**Result:** Rejected; see the
[task 24 report and evidence](../../validation/legacy-neon-24.md).

### Task 25 — PPM record/tag lookup

**Files:** `core/shared/ppm/record_table.rs`, `records.rs`, `predict.rs`; actual
record-search owners found by profiling. Legacy record scans only if independently hot.

- [x] Evaluate vector equality for candidate tags/symbol lists without changing
  logical indices, first-hit order, replacement or promotion. Existing grouped
  records are adjacent, but their tags are strided; account for gather/packing cost.
- [x] Check duplicate tags, collisions, full buckets, replacement and promotion
  against complete scalar model traces. Avoid a new layout change in this task.
- [x] Benchmark PPM encode/decode on text/binary controls; reject if extracting
  tags costs more than the small scalar search.

**Result:** Rejected; see the
[task 25 report and evidence](../../validation/legacy-neon-25.md).

### Task 26 — Fax bit transposition

**Files:** `core/shared/filter/fax.rs`; transform tests and original fax fixtures.

- [x] Evaluate vector bit masks and transposition for the existing 1728-by-2376
  monochrome layout, preserving the exact row/bit order and size guard.
- [x] Compare one-hot bit patterns, row boundaries and complete transformed
  fixtures independently. Keep output allocation behavior unchanged initially.
- [x] Benchmark fax restoration and the full affected archive extraction; this
  narrow-format improvement must not be advertised as general codec acceleration.

**Result:** Retained sixteen-tile batching; rejected the unbatched alternative; see the
[task 26 report and evidence](../../validation/legacy-neon-26.md).

### Task 27 — Plain match-copy vector kernels

**Files:** `core/shared/alz/codec.rs`, `core/shared/alz/state.rs`, `core/decoders/alz.rs`,
`core/shared/lzp/mod.rs`, `core/decoders/lzp.rs`, `core/decoders/legacy04/alz/mod.rs`.

- [x] Compare explicit safe vector copying with existing slice copies/fills and
  task-5 batching. Start with long contiguous initialized sources; handle repeating
  short-distance patterns only with proven forward-expansion semantics.
- [x] Validate overlap, source/destination wrap, short tails, history, model/member
  boundaries and output limits. Preserve any required per-byte state transitions.
- [x] Integrate callers individually. Retain runtime/library copies if they are
  already faster; manual copying has no automatic advantage over optimized memcpy.

**Result:** retain bounded library copies and output spans in modern LZP; reject manual copying in both ALZ callers; see the
[task 27 report and evidence](../../validation/legacy-neon-27.md).

### Task 28 — LZ78 phrase emission

**Files:** `core/decoders/lz78.rs`, `core/decoders/legacy04/lz78.rs`; LZ78 tests.

- [x] Profile whether reversing/emitting the reconstructed phrase stack is large
  enough to matter. Evaluate vector byte reversal in bounded output chunks while
  keeping dependent dictionary traversal and code reading unchanged.
- [x] Check odd lengths, chunk order/tails, special next-code phrases, reset and
  output limits against independent fixtures and the scalar decoder.
- [x] Benchmark modern and legacy extraction independently. Close without code if
  dictionary walking dominates or short phrases make the vector path unhelpful.

**Result:** Rejected; see the
[task 28 report and evidence](../../validation/legacy-neon-28.md).

## Phase C — Full comparison and documentation

### Task 29 — Final acceptance and Rust/C performance review

The checked steps below record the historical pre-merge checkpoint after task 4.
The user authorized fresh final acceptance on 2026-11-30 after tasks 23–28.
Preserve that historical report; save the fresh comparison as
`docs/validation/legacy-neon-29-final.md` and its structured evidence.

- [x] Repeat every acceptance gate below against the final task-28 source, including
  fresh four-way benchmarks, full parity/original replay and debug/release validation.

**Files:** `tools/uharc-dev/src/benchmark.rs` only if coverage needs extension;
`docs/validation/legacy-neon-29.md` and structured evidence; validation index.

- [x] Freeze final source/build/binary identities. Compare final Rust with this
  campaign's starting Rust, frozen historical C, and the pinned newer upstream C
  as separate series. Preflight C correctness per workload; unsupported/incorrect
  cases get explicit labels, not speedup claims or silently patched C binaries.
- [x] Cover m0 STORE, mr RLE, mw LZ78, mz LZP, mx PPM, m1/m2/m3 ALZ in compression
  and extraction, plus large Mozilla and existing adverse controls. Legacy UHA02,
  UHA03 and UHA04 get separate extraction-only family tables and reference labels.
- [x] Run the full modern 731-case parity and 219-original legacy replay with the
  exact final executable. Run debug/release workspace tests, fmt and Clippy with
  warnings denied; audit dependencies, safety boundaries and fallback selection.
  Validate accelerated/fallback implementations independently where both exist.
- [x] Record time, throughput, RSS, size and raw samples; separate kernel from
  end-to-end results and retain negative/inconclusive findings. Preserve known
  fixture/platform gaps and keep Actions off. Review every retained experiment.

Full validation commands include `cargo test --workspace --locked`, its
`--release` variant, `cargo fmt --all -- --check`, and
`cargo clippy --workspace --all-targets --locked -- -D warnings`. Use the existing
`uharc-dev parity` manifest/replay interface documented in
`tools/uharc-dev/README.md` and the legacy runners pinned in the previous report.
No fixed passing-test count is promised before this campaign adds its checks.

**Fresh final result:** All 731 modern parity cases, 219 original legacy archives,
284 debug/release workspace tests and 14 debug/release probe tests passed. The
[final report](../../validation/legacy-neon-29-final.md) records 71 modern workloads,
1,007 comparisons and 35 confirmations, with C failures and adverse results retained.
ALZ mixed compression repeats 6.38–7.82% less elapsed time versus campaign-start Rust.
No production fix or dependency change was needed; Actions remain disabled.

### Task 30 — README update

The user confirmed on 2026-11-30 that continuation includes a fresh README update
after final task-29 acceptance. Preserve the historical pre-merge verification.

- [x] Refresh the README from the final campaign measurements and save a separate
  `docs/validation/legacy-neon-30-final.md` verification report.

**Files:** `README.md`, `docs/README.md`, `docs/validation/README.md`, and this plan.

- [x] Replace performance tables with task-29 measurements, clearly identifying
  M3 Max/native ARM64, corpus, build flags, baseline binaries and sample method.
- [x] Explain retained changes and practical outcomes per mode and direction.
  Preserve regressions, inconclusive cases, memory tradeoffs, legacy limits and
  provenance credit to our unpacking/decompilation and seb3773's reconstruction.
- [x] Link detailed evidence and reproduction instructions. Use time reduction
  `100*(1 - Rust_time/C_time)` and throughput ratio `C_time/Rust_time` accurately;
  never equate a 20% time reduction with a 20% throughput increase. Check tables,
  links and document consistency; no codec rerun for documentation-only edits.

**Fresh documentation result:** README tables now use the final 1,007-comparison
evidence, with starting Rust and both C references separate. Adverse inputs,
reference failures, memory costs, platform/fixture limits and provenance remain
explicit. [Verification](../../validation/legacy-neon-30-final.md) checks tables,
links and unchanged source; no codec rerun or automatic push.

## Other possibilities and deliberate boundaries

This is an inventory of practical candidates in this codebase, not a claim that
every future SIMD algorithm has been enumerated. Reprofile after retained work;
add newly evidenced mechanisms as explicit tasks rather than quietly expanding one.

| Area | Treatment |
| --- | --- |
| Model initialization, fills and bulk STORE/RLE copies | Inspect generated code in task 6 and copying in task 27. Existing `fill`, slice copies and memory routines may already use SIMD or be bandwidth-bound; no blanket manual rewrite. |
| Byte classification/table lookup | Review inside the owning scan/predictor task. A vectorized 256-bin histogram needs conflict handling and is not a simple parallel increment; propose a separate task only if a hot caller remains. |
| CRC32 instructions and PMULL folding | Potential ARM acceleration, but CRC instructions are a separate extension and PMULL belongs to cryptographic extensions. They are not included as generic NEON wins; schedule separate CRC experiments if requested. |
| UHA02 reciprocal caching | Separate portable division/memory tradeoff mentioned in the upstream audit; do not bundle it into task 2 or claim it is NEON. |
| Model prefetch | Memory-latency experiment rather than vector arithmetic; keep separate from the NEON result. |
| Range coding and adaptive stream encryption | Carry/interval or keystream state depends on previous steps. No naive lane-parallel decoding/encryption of one stream. Independent streams/sections would be another scheduling experiment. |
| LZ78 pointer traversal, PPM context transitions, ALZ parsing | Data-dependent work stays scalar unless a new profile identifies an independent subproblem. Tasks 14/25/28 target bounded comparisons, lookup and emission only. |
| SVE, SME, GPU and multithreading | Outside this M3 Max NEON campaign and the current format-preserving task list. |

## Review focus and concrete failure modes

Before closing a task, check exact interval ordering, bounded reads/writes,
operation-owned state, and truthful benchmark attribution. Self-review the plan
and code; do not spawn agents unless the user or applicable instructions authorize it.

| Failure | Owning tasks and required evidence |
| --- | --- |
| Vector reduction overflows before widening; exclusions counted twice | 1, 10–13: independent wide-total tests, duplicates, caller wrapping and frozen traces |
| Reservoir reads beyond EOF or changes renormalization bit order | 2: consumed-bit/state differential tests and truncated-input boundaries |
| Batched runs cross a rescale or output end with the wrong number of updates | 3, 9–10: compare full model state at each threshold and final partial run |
| Vector loads/copies cross allocation, ring or tail bounds; overlapping match fails to expand | 5, 14–20, 27–28: exhaustive lane/tail cases, small distances, wrap, bounded slices |
| Search/predictor changes equality ordering or direction carry | 7–8, 13, 21–25: interval edges, duplicate tags, first-minimum ties and per-symbol state traces |
| Performance gain is actually a changed algorithm/reference, compiler flags or invalid output | 6 and 29: assembly, source/build hashes, matched options, correctness preflight and separate reference tables |

Plan review completed on 2026-11-26: requested priorities preserved; UHA02 changes
split for attribution; concrete NEON candidates, lower-confidence exits, deferred
coverage and final documentation gates included. Tasks 1–4 are retained; tasks
29–30 provide a fresh pre-merge acceptance/documentation checkpoint for that
source. At that checkpoint tasks 5–28 were unstarted; current task status is
recorded above. No automatic commit, merge or push occurred at that checkpoint.
