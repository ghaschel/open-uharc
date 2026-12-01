# Legacy and ARM NEON performance scope

Date: 2026-11-26. Status: all 30 tasks complete, including fresh final acceptance and README. Historical pre-merge acceptance/documentation remain preserved.

Task 11 retains direct masked ALZ encoder totals, reducing compression elapsed
time by 4.95–6.76% on the 12 MiB mixed corpus while preserving small-input costs.
It rejects both PPM vector rewrites and adds five independent tests. This is
portable work removal, not a SIMD-only gain. [Results and tradeoffs](../../validation/legacy-neon-11.md)
preserve all measurements; no general throughput improvement is claimed.
Task 12 retains fused fallback rows only for legacy UHA03/UHA04 LZP. Four larger
UHA04 extraction cases use 35.55–41.98% less elapsed time; PPM/ALZ integrations
are rejected. Small cases remain mixed, and unchanged modern `mx` compression
costs 2.76–3.52% more CPU time. [Results and tradeoffs](../../validation/legacy-neon-12.md)
record exact final-binary measurements and source isolation.
Task 13 retains detached legacy LZP fallback search and scalar legacy ALZ block
skipping. Larger UHA04 LZP cases use 4.15–10.76% less CPU, and two larger-dictionary
ALZ cases use 2.46–5.04% less CPU. Small cases remain mixed; an initial modern PPM
extraction cost did not repeat. Other integrations are rejected.
[Results and controls](../../validation/legacy-neon-13.md) preserve all 934 archive
comparisons and 120 kernel comparisons.
Task 14 retains bounded 16-byte ALZ match comparison after the first word check.
Repetitive compression uses 4.04–9.85% less CPU; best-mode mixed compression
improves about 2%. Other mixed modes are near baseline; small extraction costs
remain visible. [Results and controls](../../validation/legacy-neon-14.md)
preserve 124 archive comparisons, 66 kernel comparisons and 49,128 frozen search
decisions.
Task 15: retains guarded word comparisons, reducing CPU time by 30.71–31.07% on 14 MiB repetitive compression and 13.06–14.09% on 896 KiB. Mixed-data gains are small and provisional; a decoding-control cost did not repeat. The vector integration is rejected in favor of the faster portable implementation.
[Results and controls](../../validation/legacy-neon-15.md) preserve all comparison
variants, exact decision fixtures and resumable validation.
Task 16 rejects the RLE vector scan: long kernels improve about 37% and literal-heavy
archives 3.61–5.48%, but mixed gains are small and escape-heavy costs are inconsistent
(up to +5.56% CPU). The original eight-byte scanner is restored exactly; two independent
tests and all evidence remain.
[Results and controls](../../validation/legacy-neon-16.md) preserve all 156 archive
comparisons and 175 kernel comparisons.
Task 17 retains guarded word-based RLE run counting: 4/16 MiB runs use 26.07–26.26% /
34.95–35.41% less compression CPU, with exact bytes and frozen progress traces. Short
runs improve 2.25–2.60%; mixed gains remain small and provisional. The NEON alternative
is rejected after direct archive comparisons; its small extra long-run gain costs more
on escape-heavy input.
[Results and controls](../../validation/legacy-neon-17.md) preserve all 240 archive
comparisons and 48 kernel comparisons.
Task 18 rejects the UHA02 marker-scan integrations: real NEON improves original-member
kernels by 14.33–44.35%, but archive gains are small or inconsistent and dense-marker
kernels cost 12.43–20.17% more CPU. The original scalar scan is restored exactly. Two
new tests preserve 15,527 frozen transform cases and hand-derived relocation boundaries.
[Results and controls](../../validation/legacy-neon-18.md) preserve 108 valid archive
comparisons, 50 reference limitations and 56 kernel comparisons.
Task 19 retains portable word scanning in both modern executable-transform directions:
sparse/marker-free LZP compression uses 7.62–10.54% less CPU and extraction 9.30–10.56%
less CPU. Real-executable archive changes remain near noise. Table-heavy extraction
costs 1.43–2.68% more CPU; that tradeoff is recorded explicitly. The NEON integration is
rejected after a larger table-heavy cost. One new test preserves 8,872 frozen complete
outputs across 2,218 inputs.
[Results and controls](../../validation/legacy-neon-19.md) preserve 294 valid archive
comparisons and 80 kernel comparisons. Newer-C interoperability limitations are recorded
separately.
Task 20 rejects relocation byte-plane shuffling as low value: the candidate emits NEON
ld4/st4, but maximum-table LZP extraction costs 4.48–5.27% more CPU and ALZ extraction
2.89–4.85% more CPU. Real-executable changes remain near noise. The exact task 19
production source is restored; two independent tests and all evidence remain.
[Results and controls](../../validation/legacy-neon-20.md) preserve 126 valid archive
comparisons and 60 kernel comparisons.
Task 21 retains bounded forward multimedia filtering for strides 1/2/3. Final-candidate
LZP compression uses 9.64–9.87%, 1.79–2.22% and 11.17–11.28% less CPU respectively;
mixed media uses 4.79–5.50% less. Stride 2 remains a small provisional gain. Stride 4 is
rejected after 47.92–55.16% kernel regressions. Inverse behavior is unchanged, and all
negative/control samples are preserved.
[Results and controls](../../validation/legacy-neon-21.md) preserve 480 valid archive
comparisons and 52 kernel comparisons.
Task 22 retains inverse sign/byte prefix reconstruction only for stride 3 (24-bit BMP).
LZP extraction uses 13.94–14.56% less CPU and LZ78 5.73–6.35% less;
recognized-noise/long-toggle LZP gains are 4.45%/12.62%. This is a portable prefix
improvement, not a new NEON gain. Strides 1/2 are closed as low value and stride 4
regresses; task-21 forward code remains unchanged. Small mixed gains and all control
costs remain explicit.
[Results and controls](../../validation/legacy-neon-22.md) preserve 344 valid archive
comparisons and 60 kernel comparisons.
Task 23 rejects all predictor-arithmetic rewrites: modern ALZ/PPM changes stay near
noise, and legacy has no consistent gain. Baseline production is restored exactly, with
three complete-state tests retained.
[Results and controls](../../validation/legacy-neon-23.md) preserve 156 modern, 44
original-archive and 10 kernel comparisons. The current user request authorizes
continuing through task 29 and rerunning final acceptance; historical pre-merge evidence
stays intact.

Task 24 rejects all error-accumulation rewrites: existing folds/adds already vectorize,
archive changes are inconsistent, and a PPM media gain falls from 2.09% to 0.63% in
confirmation. Production is restored exactly; three complete-state tests and all
measurements remain.
[Results and controls](../../validation/legacy-neon-24.md) preserve 128 modern, 44
original-archive and 10 kernel comparisons. Task 25 follows under the authorized
continuation through fresh final acceptance and the task-30 README update.

Task 25 rejects the attempted tag and symbol lookup rewrites. Scalar and packed tag
changes stay small and mixed in complete archives; the eight-symbol NEON kernel gains do
not carry through. Legacy tag packing and twelve-symbol packing regress captured-query
controls. Production is restored exactly, with three independent tests and all evidence
retained.
[Results and controls](../../validation/legacy-neon-25.md) preserve 60 modern archive
and 31 kernel comparisons. Task 26 follows under the authorized continuation through
fresh final acceptance and the task-30 README update.

Task 26 retains a portable batched fax transpose. Original UHA03/UHA04 LZP fax
extraction uses 2.78–5.15% less CPU and LZ78 1.88–3.25% less across initial and repeat
runs. PPM gains remain small or inconclusive. The UHA03 zero-filled control costs
0.95–1.49% more CPU. This narrow-format result is not a new NEON gain; the retained
implementation compiles to scalar instructions.
[Results and controls](../../validation/legacy-neon-26.md) preserve 156 archive
comparisons and 36 kernel comparisons, including 18 from the final source. Task 27
follows under the authorized continuation through fresh final acceptance and the task-30
README update.

Task 27 retains bounded library copies and output spans in modern LZP. Repeated
extraction CPU reductions are 35.00–35.09% on a long initialized source, 31.42–31.86% on
dictionary/block wrap, and 18.69–19.85% on a 31-byte period. General-data gains remain
small or inconclusive; the incompressible repeat costs 1.53% more CPU. Modern and legacy
ALZ manual copies are rejected. The main gain is history/state batching; packed output
inversion is present, but does not justify attributing the whole gain to NEON.
[Results and controls](../../validation/legacy-neon-27.md) preserve 340 archive
comparisons, 52 kernel comparisons and all source/checkpoint identities. Task 28 follows
under the authorized continuation through fresh final acceptance and the task-30 README
update.

Task 28 rejects LZ78 phrase-emission rewrites. Modern long-phrase gains of 2–3% CPU cost
5.16% on incompressible input and 4.02% on executable input. Legacy fax improves 3.92%,
but dictionary controls cost up to 4.47%. Baseline loops already vectorize. Production
is restored exactly, with two direct original-vector boundary tests retained.
[Results and controls](../../validation/legacy-neon-28.md) preserve 81 valid archive
comparisons, 50 kernel comparisons, C-reference cross-compatibility failures and all
checkpoints. Fresh final acceptance and the task-30 README update follow under the
authorized continuation.

Task 29 completes fresh acceptance of the final task-28 source: 731 modern parity
cases, all 219 original legacy archives, 284 workspace tests per profile and 14 probe
tests per profile pass. The [final comparison](../../validation/legacy-neon-29-final.md)
preserves 1,007 comparisons across 71 modern workloads, every original legacy archive,
six derived controls and 35 confirmations. ALZ mixed compression repeats 6.38–7.82%
less elapsed time versus campaign-start Rust, with targeted gains and remaining C
costs documented separately. Task 30 completes the README update from this evidence;
[documentation verification](../../validation/legacy-neon-30-final.md) preserves table,
link and provenance checks without rerunning codecs.

## Requested outcome

Improve the existing Rust implementation on the Apple M3 Max, preserving UHARC
behavior and compressed output. Execute one numbered task per user request.
First investigate UHA04 PPM costs, UHA02 arithmetic input and repeated-run model
updates, UHA04 LZP table size, and UHA04 ALZ plain copying. Then examine ARM NEON
opportunities individually. Finish with a complete Rust/C comparison and README
update. UHA02, UHA03 and UHA04 decoding remain in scope throughout validation.

The UHA02 input and run changes are separate tasks so their effects can be
measured independently. NEON tasks are experiments, not promises of speedups.
An evidence-backed rejection completes an experiment.

## Starting evidence

- [Previous campaign acceptance](../../validation/codec-performance-15.md): all
  eight modern modes, 731 modern parity cases, and 219 original legacy archives.
- [Upstream audit](../../validation/upstream-review-2026-11-26.md): portable
  optimization opportunities and verified upstream source identities.
- [Execution plan](../plans/2026-11-26-legacy-neon-performance.md): ordered tasks,
  source ownership, validation and benchmark requirements.

The starting implementation includes uncommitted previous-campaign work. A Git
commit alone cannot identify it; record the source manifest and working diff.
Historical evidence and binaries must remain intact.

## Compatibility and implementation constraints

- Preserve exact coder intervals, integer widths/wrapping, exclusions, symbol
  ordering, model reset points, solid-member behavior, progress and errors.
- Retain the core crate's `#![forbid(unsafe_code)]`, Rust production codecs and
  portable fallback. Start with safe code that the compiler can vectorize.
  Evaluate a safe Rust SIMD abstraction only where generated code and timings
  justify it; document dependency, license, compiler and feature requirements.
- Do not add C runtime/test-helper dependencies, new formats, multithreading,
  lossy preprocessing, or changed parser decisions in this campaign.
- Preserve corrected UHA02 directory mapping. Independent expected file trees
  outrank the known incorrect C directory interpretation for those archives.
- Independent valid UHA03 method-78/79 fixtures remain deferred at the user's
  request. Method-80/SFX derived tests do not establish original-fixture coverage.
- Keep GitHub Actions disabled. Commit each completed task before starting the
  next (user instruction, 2026-11-27). No automatic pushes or releases.

## Measurement contract

Use native ARM64 Rust and C on the same M3 Max. Compare every candidate with the
immediately preceding accepted Rust build. Final comparisons also use the
campaign-start Rust, frozen historical C, and separately pinned newer upstream
C where that reference passes correctness checks. Native ARM64 measurements do
not establish x86 SSE2 performance.

Preserve source/compiler/binary/input identities, effective options, raw samples,
elapsed and CPU times, peak RSS, archive sizes and correctness results. Exclude
warmups, use at least eight alternating measured pairs for retained claims, and
serialize timing runs. Verify outside timing. Keep unfavorable workloads visible.
Tiny differences around 1–2% are provisional unless repeatable above noise.

Inspect emitted code before attributing a change to NEON. Ordinary Rust may
already compile to vector instructions; changing table layout and adding SIMD
must not be reported as a single unexplained SIMD gain.

## Acceptance

Run focused tests and affected parity cases per task. Run the complete modern
and available-original legacy corpus at the final comparison, alongside debug
and release tests, formatting, Clippy and dependency review. Shared changes may
require broad replay earlier. Do not run codec tests for documentation alone.

The README must distinguish lower elapsed time from throughput increases,
compression from extraction, modern from legacy codecs, historical from current
C, and retained improvements from rejected or inconclusive experiments. Preserve
the existing provenance explaining our own unpacking/decompilation work and the
[seb3773/uharc reconstruction](https://github.com/seb3773/uharc).
