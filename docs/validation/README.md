# Current Rust-native validation

[Current final acceptance](legacy-neon-29-final.md) validates the completed legacy/NEON
campaign: **731 modern parity cases, all 219 original legacy archives, 284 debug and
284 release workspace tests, and 14 probe tests in each profile**. The final four-way
comparison covers **71 modern workloads, 1,007 comparisons and 35 confirmations**,
with **16,112 measured samples and 2,014 excluded warmups**. All original legacy archives
and six separately labeled derived run controls are included. Newer C's 19 failed modern
directions and 12 UHA02 path failures receive no affected speed claim.
[Raw samples and identities](legacy-neon-29-final.json) preserve every result and
resumable checkpoint. [Task 30 verification](legacy-neon-30-final.md) checks the final
README tables, links and provenance. All 30 tasks are complete; GitHub Actions remain disabled.

The [historical pre-merge checkpoint](legacy-neon-29.md) and its
[README verification](legacy-neon-30.md) cover tasks 1–4 and remain unchanged. That earlier
baseline was merged through [PR 2](https://github.com/ghaschel/open-uharc/pull/2).
All 28 experiment decisions are recorded below; retained changes and evidence-backed
rejections are both complete.

All 27 tasks are complete within the macOS ARM64 scope.
[Final acceptance](rust-native-redesign.md) and [raw evidence](rust-native-redesign.json)
include tests, parity, dependency/source audits, mixed performance and deferred
native-platform checks.

[Codec performance task 13](codec-performance-13.md) reviews UHA02/UHA03/UHA04,
adds verified early-format decoding, and records family timing/RSS against pinned
C references. [Task 13a](codec-performance-13a.md) completes the missing UHA03 PPM
model and validates all 68 original UHA03 archives.
The legacy review is complete, not complete legacy-format support.

[Codec performance task 14](codec-performance-14.md) evaluates PGO and native
CPU tuning on held-out inputs. Both are rejected as defaults; the existing
portable settings remain. Separate Rust/C comparisons, regression repeats,
731 modern cases and 219 legacy fixtures per build, and 200 release tests per
experimental build are recorded with [raw evidence](codec-performance-14.json).
[Task 15 final acceptance](codec-performance-15.md) records the final portable
build, all 731 modern cases and 219 original legacy archives, 206 debug and
206 release tests, final Rust/start/C comparisons, review fixes, explicit
remaining gaps and scoped cleanup. [Raw evidence](codec-performance-15.json)
retains every sample and reproduction record.

[Legacy/NEON task 1](legacy-neon-01.md) retains direct excluded-mass cost
queries for UHA04 PPM. Separate eight-pair comparisons against previous Rust,
frozen C and newer C cover all 18 original PPM archives and seven controls.
All 219 original legacy trees and 40 debug/40 release tests pass; tiny,
unchanged and slower-than-C cases remain explicit. [Raw evidence](legacy-neon-01.json)
and resumable checkpoints are preserved. Its measurements remain separate from later experiments.

[Legacy/NEON task 2](legacy-neon-02.md) retains buffered UHA02 arithmetic input
and bulk normalization. Executable combined-family extraction improves about
7%, with a confirmed 3.1% small-image cost. Both implementation trials and
repeats, all 219 original trees, 41 debug/41 release checks, and newer C's known
path-mapping limitations are preserved in the [raw evidence](legacy-neon-02.json).
Task 2 introduced no run batching or reciprocal cache.

[Legacy/NEON task 3](legacy-neon-03.md) retains UHA02 stable-context run batching
with exact rescale and output-boundary behavior. Six separately labeled derived
controls confirm 7–9% lower extraction time for stable modes; originals are mostly
neutral, with a documented 3% random-data cost. Both trials pass 46 debug/46 release
checks, all 219 originals and six derived trees. The rejected outlining trial,
all samples, and resumable checkpoints are in the [raw evidence](legacy-neon-03.json).
Task 3 completed run batching only.

[Legacy/NEON task 4](legacy-neon-04.md) retains smaller UHA04 LZP group summaries,
saving 154.7 KiB of table storage. Most LZP workloads take 3–10% less extraction
time; isolated reset time falls about 44%. Near-1% changes remain provisional.
All 219 original trees, 46 debug/46 release checks, both C comparisons and complete
checkpoints are recorded in the [raw evidence](legacy-neon-04.json).
The pre-merge acceptance and README checkpoints (tasks 29–30) cover the source
after task 4.

[Legacy/NEON task 5](legacy-neon-05.md) retains batched plain ALZ match copying.
Text/password extraction takes about 4–7% less elapsed time across two runs;
multimedia updates stay byte-by-byte. Tiny controls fluctuate and are not claimed
as wins. All 219 original trees, 227 debug tests and ten focused release tests
pass. [Raw evidence](legacy-neon-05.json) preserves 222 comparisons, all repeats
and resumable checkpoints. Task 5 is committed as `edc6a58`.

[Legacy/NEON task 6](legacy-neon-06.md) establishes safe auto-vectorization as the
experiment path. Ordinary Rust already emits NEON in several hot kernels; both
bounded probe paths emit NEON without new dependencies or core changes. All 32
developer debug tests and 14 release example tests pass, and the production CLI
rebuild is byte-identical to task 5. Non-ARM compilation/execution remains untested
because target libraries are unavailable. [Evidence](legacy-neon-06.json) retains
assembly, 480 diagnostic batches, availability checks and checkpoints.
Completed tasks are now committed separately.

[Legacy/NEON task 7](legacy-neon-07.md) rejects the parallel UHA04 LZP search.
Small-dictionary extraction repeatedly takes about 5–11% longer and text 6–9%
longer. The safe candidates only partially vectorize; prefix work stays scalar.
Two oracle regression tests remain, and the production CLI is byte-identical to
task 6. The rejected candidate passed 229 debug tests, ten focused release tests
and all 219 original trees. [Evidence](legacy-neon-07.json) preserves 90 archive
comparisons, three isolated kernel variants and resumable checkpoints. Fresh
seven debug/seven release LZP tests and final build identity verify restoration.

[Legacy/NEON task 8](legacy-neon-08.md) rejects full-search and group-only UHA02/UHA03
literal-search variants, integrated and measured separately in each decoder.
The compact variant wins eight of twelve isolated kernel cases but takes about
5–22% longer on representative repeated archive workloads. Two independent
interval tests remain; the accepted production CLI is byte-identical to task 7.
All four candidates passed 219 original trees and 21 focused release tests;
the full-search UHA03 candidate also passed 231 workspace debug tests before
verified call-site-only formatting. Fresh four debug/four release model tests,
formatting, Clippy and build identity verify restoration. [Evidence](legacy-neon-08.json)
preserves 339 archive comparisons, both kernel variants and resumable checkpoints.

[Legacy/NEON task 9](legacy-neon-09.md) rejects alternative cumulative-update loops.
The baseline already emits NEON; four-entry prefix chunks regress early workloads
and have no consistent LZP gain. Eight-entry variable-row chunks improve some
kernels, but archive gains fail confirmation. Four regression tests remain, and
the production CLI is byte-identical to task 8. Five isolated builds each pass
all 219 original trees; the UHA02 prefix build also passes 235 workspace debug
tests. Fresh final model tests, formatting, Clippy and an exact executable hash
verify restoration after the hash guard caught stale Cargo artifacts from restored
timestamps. [Evidence](legacy-neon-09.json) preserves 450 archive comparisons,
all confirmations, three kernel programs and resumable checkpoints.
Tasks 15–28 remain pending.

[Legacy/NEON task 10](legacy-neon-10.md) retains early legacy frequency rescaling:
UHA02 executable extraction repeatedly improves, with mixed small-input results
reported separately. The modern LZP split pass is rejected. Seven new independent
rounding/wrapping/tree tests, four 219-original validations and all 91 affected
modern parity cases pass. [Evidence](legacy-neon-10.json) preserves 483 archive
comparisons, seven kernel controls, source checkpoints and final caller assembly.
GitHub Actions remain disabled.

[Legacy/NEON task 11](legacy-neon-11.md) retains direct masked ALZ encoder totals:
12 MiB mixed compression elapsed time falls 6.76% / 5.89% / 4.95% for `m1` / `m2`
/ `m3`, with small random-input costs and RSS variation recorded. Both PPM vector
rewrites are rejected; the baseline already vectorizes. Five independent tests,
66 debug/66 release core tests per candidate, all 219 original trees per candidate,
112 modern PPM parity cases and 290 final ALZ parity cases pass.
[Evidence](legacy-neon-11.json) preserves 232 archive comparisons, 156 kernel
comparisons, source/binary identities and resumable checkpoints.

[Legacy/NEON task 12](legacy-neon-12.md) retains fused fallback-row construction
only in UHA03/UHA04 LZP. Four larger UHA04 extraction cases use 35.55–41.98% less
elapsed time and 36.81–42.85% less CPU time. Small-input results remain mixed;
unchanged modern `mx` compression costs 2.76–3.52% more CPU time. Separate PPM/ALZ
integrations are rejected. Two independent tests, 68 debug/68 release core tests,
all 219 original trees and 249 release workspace tests pass on the final build.
[Evidence](legacy-neon-12.json) preserves 629 archive comparisons, 36 valid kernel
comparisons, the separately invalidated probe, actual caller assembly and source
checkpoints. GitHub Actions remain disabled.

[Legacy/NEON task 13](legacy-neon-13.md) retains detached NEON fallback search in
UHA03/UHA04 LZP and scalar block skipping in UHA04 ALZ. Four larger UHA04 LZP cases
use 4.15–10.76% less CPU across final passes; two larger-dictionary ALZ cases use
2.46–5.04% less CPU. Small results remain mixed. The initial 5.27% CPU cost on a
modern PPM extraction control does not repeat (−0.41%); neither a persistent modern
gain nor regression is claimed. Other integrations are rejected. Five independent
tests, 73 debug/73 release core tests, all 219 original trees and 254 release
workspace tests pass on the final build. [Evidence](legacy-neon-13.json) preserves
934 archive comparisons, 120 kernel comparisons, all 14 candidate identities,
source/assembly audits and resumable checkpoints.

[Legacy/NEON task 14](legacy-neon-14.md) retains bounded 16-byte ALZ match comparison
after the first eight-byte check. Repetitive-data compression uses 4.04–9.85% less
CPU across final passes, and best-mode mixed compression improves about 2%.
Fast/normal mixed inputs remain near baseline; unchanged repetitive best-mode
extraction costs 2.78% then 1.18% more CPU. Two new tests and 49,128 frozen search
decisions cover bounds, lanes, inclusion and padding. All 75 debug/75 release core
tests, 290 affected modern ALZ parity cases, 219 original archives and 256 release
workspace tests pass. [Evidence](legacy-neon-14.json) preserves 124 archive
comparisons, 66 kernel comparisons, actual NEON assembly and resumable checkpoints.

[Legacy/NEON task 15](legacy-neon-15.md): retains guarded word comparisons, reducing CPU time by 30.71–31.07% on 14 MiB repetitive compression and 13.06–14.09% on 896 KiB. Mixed-data gains are small and provisional; a decoding-control cost did not repeat. The vector integration is rejected in favor of the faster portable implementation.
Two new tests cover 237,600 boundary cases and 16,384 frozen state decisions.
All 77 debug/77 release core tests, 91 affected modern LZP parity cases, 219
original archives and 258 release workspace tests pass.
[Evidence](legacy-neon-15.json) preserves the scalar/vector comparison controls,
raw samples, assembly and checkpoints.

[Legacy/NEON task 16](legacy-neon-16.md) rejects the RLE vector scan: long kernels
improve about 37% and literal-heavy archives 3.61–5.48%, but mixed gains are small and
escape-heavy costs are inconsistent (up to +5.56% CPU). The original eight-byte scanner
is restored exactly; two independent tests and all evidence remain.
Two new tests cover all escape values, exact tails and 65,535-byte boundaries.
Both candidates pass 78 core and five RLE encoder tests in debug/release, 71
affected parity cases and all 219 originals. The restored source passes 260
release workspace tests and reproduces the prior CLI hash exactly.
[Evidence](legacy-neon-16.json) preserves 156 archive comparisons, 175 kernel
comparisons and resumable checkpoints.

[Legacy/NEON task 17](legacy-neon-17.md) retains guarded word-based RLE run counting:
4/16 MiB runs use 26.07–26.26% / 34.95–35.41% less compression CPU, with exact bytes and
frozen progress traces. Short runs improve 2.25–2.60%; mixed gains remain small and
provisional. The NEON alternative is rejected after direct archive comparisons; its
small extra long-run gain costs more on escape-heavy input.
Two new tests cover 540,672 token cases and 2,432 frozen progress traces. Both
candidates pass 78 core and seven RLE tests in debug/release, 71 affected parity
cases and all 219 originals. Final release workspace validation passes 262 tests.
[Evidence](legacy-neon-17.json) preserves 240 archive comparisons, 48 kernel comparisons
and resumable checkpoints.

[Legacy/NEON task 18](legacy-neon-18.md) rejects the UHA02 marker-scan integrations:
real NEON improves original-member kernels by 14.33–44.35%, but archive gains are small
or inconsistent and dense-marker kernels cost 12.43–20.17% more CPU. The original scalar
scan is restored exactly. Two new tests preserve 15,527 frozen transform cases and
hand-derived relocation boundaries.
Two new tests include 15,527 frozen full-transform cases. Three integrations pass
80 focused tests in debug/release and all 219 originals; final release workspace
validation passes 264 tests.
[Evidence](legacy-neon-18.json) preserves 108 valid archive comparisons, 50 explicitly
invalid reference comparisons, 56 kernel comparisons and resumable checkpoints.

[Legacy/NEON task 19](legacy-neon-19.md) retains portable word scanning in both modern
executable-transform directions: sparse/marker-free LZP compression uses 7.62–10.54%
less CPU and extraction 9.30–10.56% less CPU. Real-executable archive changes remain
near noise. Table-heavy extraction costs 1.43–2.68% more CPU; that tradeoff is recorded
explicitly. The NEON integration is rejected after a larger table-heavy cost. One new
test preserves 8,872 frozen complete outputs across 2,218 inputs.
Three integrations pass 83 focused tests in debug/release, 50 affected modern parity
cases and all 219 originals; final release workspace validation passes 265 tests.
[Evidence](legacy-neon-19.json) preserves 294 valid archive comparisons, 80 kernel
comparisons, reference interoperability limitations and resumable checkpoints.

[Legacy/NEON task 20](legacy-neon-20.md) rejects relocation byte-plane shuffling as low
value: the candidate emits NEON ld4/st4, but maximum-table LZP extraction costs
4.48–5.27% more CPU and ALZ extraction 2.89–4.85% more CPU. Real-executable changes
remain near noise. The exact task 19 production source is restored; two independent
tests and all evidence remain.
Two independent tests add 2,368 complete valid-transform outputs and 36 rejection
checks. Both integrations pass 85 focused tests in debug/release, 50 affected modern
parity cases and all 219 originals; final release workspace passes 267 tests.
[Evidence](legacy-neon-20.json) preserves 126 valid archive comparisons, 60 kernel
comparisons and resumable checkpoints.

[Legacy/NEON task 21](legacy-neon-21.md) retains bounded forward multimedia filtering
for strides 1/2/3. Final-candidate LZP compression uses 9.64–9.87%, 1.79–2.22% and
11.17–11.28% less CPU respectively; mixed media uses 4.79–5.50% less. Stride 2 remains a
small provisional gain. Stride 4 is rejected after 47.92–55.16% kernel regressions.
Inverse behavior is unchanged, and all negative/control samples are preserved.
One independent test checks 512 direction transitions and 12,288 complete outputs.
Each integration passes 86 focused tests in debug/release, 102 affected modern
parity cases and all 219 originals; final release workspace passes 268 tests.
[Evidence](legacy-neon-21.json) preserves 480 valid archive comparisons, 52 kernel
comparisons and resumable checkpoints.

[Legacy/NEON task 22](legacy-neon-22.md) retains inverse sign/byte prefix reconstruction
only for stride 3 (24-bit BMP). LZP extraction uses 13.94–14.56% less CPU and LZ78
5.73–6.35% less; recognized-noise/long-toggle LZP gains are 4.45%/12.62%. This is a
portable prefix improvement, not a new NEON gain. Strides 1/2 are closed as low value
and stride 4 regresses; task-21 forward code remains unchanged. Small mixed gains and
all control costs remain explicit.
One independent test checks 18,432 complete arbitrary-encoded-input outputs.
Each integration passes 87 focused tests in debug/release, 102 affected modern
parity cases and all 219 originals; final release workspace passes 269 tests.
[Evidence](legacy-neon-22.json) preserves 344 valid archive comparisons, 60 kernel
comparisons and resumable checkpoints.

[Legacy/NEON task 23](legacy-neon-23.md) rejects all predictor-arithmetic rewrites:
modern ALZ/PPM changes stay near noise, and legacy has no consistent gain. Baseline
production is restored exactly, with three complete-state tests retained.
Three independent tests check complete state after 24,576 prediction steps.
Each caller integration passes 96 focused tests in debug/release, 102 affected modern
parity cases and all 219 originals; final release workspace passes 272 tests.
[Evidence](legacy-neon-23.json) preserves 156 modern, 44 original-archive and 10 kernel
comparisons. Actions remain disabled.

[Legacy/NEON task 24](legacy-neon-24.md) rejects all error-accumulation rewrites:
existing folds/adds already vectorize, archive changes are inconsistent, and a PPM media
gain falls from 2.09% to 0.63% in confirmation. Production is restored exactly; three
complete-state tests and all measurements remain.
Three new tests cover 24,576 complete error-state transitions. Each caller passes 99
focused tests in debug/release, 102 affected parity cases and all 219 originals. The
final release workspace passes 275 tests; [evidence](legacy-neon-24.json) preserves
128 modern, 44 original-archive and 10 kernel comparisons.
Actions remain disabled.

[Legacy/NEON task 25](legacy-neon-25.md) rejects the attempted tag and symbol lookup
rewrites. Scalar and packed tag changes stay small and mixed in complete archives; the
eight-symbol NEON kernel gains do not carry through. Legacy tag packing and
twelve-symbol packing regress captured-query controls. Production is restored exactly,
with three independent tests and all evidence retained.
Three new tests preserve 71,754 tag lookups and 8,192 record-state transitions. Each
caller passes 102 focused tests in debug/release, 103 affected parity cases and all
219 originals. The final release workspace passes 278 tests;
[evidence](legacy-neon-25.json) preserves 60 modern archive and 31 kernel comparisons.
Actions remain disabled.

[Legacy/NEON task 26](legacy-neon-26.md) retains a portable batched fax transpose.
Original UHA03/UHA04 LZP fax extraction uses 2.78–5.15% less CPU and LZ78 1.88–3.25%
less across initial and repeat runs. PPM gains remain small or inconclusive. The UHA03
zero-filled control costs 0.95–1.49% more CPU. This narrow-format result is not a new
NEON gain; the retained implementation compiles to scalar instructions.
Two new tests cover bit coordinates, image boundaries, full patterns and exact size
guards. Each revised candidate passes 104 focused tests in debug/release, 102 modern
parity cases and all 219 originals. The final release workspace passes 280 tests.
[Evidence](legacy-neon-26.json) preserves 156 archive comparisons, 36 kernel comparisons
and 24 explicit C preflight failures covering 12 distinct combinations.
Actions remain disabled.

[Legacy/NEON task 27](legacy-neon-27.md) retains bounded library copies and output spans
in modern LZP. Repeated extraction CPU reductions are 35.00–35.09% on a long initialized
source, 31.42–31.86% on dictionary/block wrap, and 18.69–19.85% on a 31-byte period.
General-data gains remain small or inconclusive; the incompressible repeat costs 1.53%
more CPU. Modern and legacy ALZ manual copies are rejected. The main gain is
history/state batching; packed output inversion is present, but does not justify
attributing the whole gain to NEON.
Two new tests cover 6,165 copy/state cases. Five integrated candidates each pass
125 focused tests in debug/release, 91 modern parity cases and all 219 originals.
The final release workspace passes 282 passed, 2 intentionally ignored.
[Evidence](legacy-neon-27.json) preserves 340 archive comparisons, 52 kernel
comparisons, generated code and checkpoints.
Actions remain disabled.

[Legacy/NEON task 28](legacy-neon-28.md) rejects LZ78 phrase-emission rewrites. Modern
long-phrase gains of 2–3% CPU cost 5.16% on incompressible input and 4.02% on executable
input. Legacy fax improves 3.92%, but dictionary controls cost up to 4.47%. Baseline
loops already vectorize. Production is restored exactly, with two direct original-vector
boundary tests retained.
Each candidate passes 112 focused tests in debug/release, 74 modern parity cases
and all 219 originals. Restored production passes 284 release workspace tests and
110 focused tests. [Evidence](legacy-neon-28.json) preserves 81 valid archive
comparisons, 50 kernel comparisons, excluded C cases and immutable checkpoints.
Fresh final acceptance and the README update follow; Actions remain disabled.

[Performance steps 1–2](rust-performance-01-02.md) record the subsequent codec
profiling and LZP encoder optimization against that committed baseline.
[Performance step 3](rust-performance-03.md) follows with PPM cost evaluation
and separate paired measurements against Rust and C.
[Performance step 4](rust-performance-04.md) records the RLE decoder optimization
and checks for literal-heavy and run-heavy input.
[Performance step 5](rust-performance-05.md) evaluates range-output preallocation
and byte emission; both experiments were discarded after measurement.
[Performance step 6](rust-performance-06.md) reduces archive creation copies
through owned results, reused payload storage and earlier metadata validation.

[Codec performance task 1](codec-performance-01.md) starts the next campaign with
a fresh all-mode C/Rust baseline, expanded payload timing and isolated stage
profiles. That task did not change production codec code. [Raw evidence](codec-performance-01.json)
retains all samples, identities, validation logs and reproduction sources.

[Codec performance task 2](codec-performance-02.md) retains bounded word
comparisons in ALZ match search and rejects a slower node-pair representation.
All four measured ALZ workloads improve against both preceding Rust and C;
290 selected frozen cases pass. [Raw evidence](codec-performance-02.json)
retains paired timing/memory samples, exact-decision checks and the full replay.

[Codec performance task 3](codec-performance-03.md) profiles ALZ parsing and
rejects in-place density prefix sums and skipped deferred cost evaluation after
screening. Task-2 production source and executable are retained exactly.
[Raw evidence](codec-performance-03.json) includes both trials, profile counts,
timing/memory samples, equivalence checks and restoration verification.

[Codec performance task 4](codec-performance-04.md) bounds ALZ density storage to
75 KiB and reduces peak creation memory by 32–39% against previous Rust. Normal
mode takes about 3% more time in two eight-pair comparisons; the memory benefit
is retained with that tradeoff explicit. Histogram views were rejected after
confirmation. All 290 selected frozen ALZ cases pass.
[Raw evidence](codec-performance-04.json) preserves profiling, both trials,
paired Rust/C comparisons, the normal-mode repeat and validation logs.

[Codec performance task 5](codec-performance-05.md) profiles ALZ decoding and
rejects match-tree counter removal and literal-lookup specialization after
eight-pair confirmations. The restored CLI exactly matches task 4; two decoder
edge-case tests are retained. Fresh extraction measurements use 7–12% less time
than C, reflecting existing improvements.
[Raw evidence](codec-performance-05.json) preserves path counts, both trials,
all timing samples, input/archive pins, validation and restoration checks.

[Codec performance task 6](codec-performance-06.md) retains contiguous LZP
encoder escape sums, reducing mixed-workload creation time by 22.3% against
preceding Rust and 35.5% against C without changing archive bytes or creation
RSS versus Rust. The decoder trial was rejected; fresh extraction measured
3.0% slower than C. All 98 selected reference cases and 18 debug/release checks
pass. [Raw evidence](codec-performance-06.json) preserves profiling, all three
trials, timing samples, full selected replay and validation logs.

[Codec performance task 7](codec-performance-07.md) groups PPM record candidates
contiguously while retaining logical indices and 8 MiB storage. The mixed repeat
uses 4.6% less creation time and 6.0% less extraction time than preceding Rust;
the earlier conflicting extraction median is preserved. Five workloads receive
separate Rust/C comparisons; all 112 selected PPM cases and 14 debug/release
checks pass. [Raw evidence](codec-performance-07.json) preserves both rejected
query trials, the retained layout, profiling, every sample and full replay.

[Codec performance task 8](codec-performance-08.md) retains an LZ78 literal-root
child index with lazy row clearing, using 128.5 KiB of encoder state. Mixed
creation takes 37.2% less time than preceding Rust and 35.0% less than C.
Whole-table clearing was rejected after a confirmed Mozilla regression; the
retained strategy improves that workload too. Decoder source is unchanged,
and Mozilla extraction remains 8.1% slower than C. All 100 selected reference
cases and eight focused checks in each build mode pass.
[Raw evidence](codec-performance-08.json) preserves both rejected trials,
seven-workload comparisons, reset-cost profiles and the full selected replay.

[Codec performance task 9](codec-performance-09.md) retains bulk RLE literal
output and bounded direct stores for escaped singleton/pair tokens. Mixed
creation takes 50.9% less time than preceding Rust and 53.2% less than C; mixed
extraction takes 14.7% less time than C. Four-byte-run creation remains 3.7%
slower than preceding Rust, and C still wins on the escape-heavy stress input.
All 71 selected reference cases and 12 focused checks in each build mode pass.
[Raw evidence](codec-performance-09.json) preserves all rejected variants,
seven-workload Rust/C comparisons, 16 MiB diagnostics and the selected replay.

[Codec performance task 10](codec-performance-10.md) borrows validated UHA06
STORE payloads instead of allocating and copying another decoded buffer.
On 128 MiB input, extraction takes 12.3% less time than preceding Rust and
peak RSS falls from 262 to 134 MiB. C extraction time is effectively tied;
small-file extraction still takes 32.2% longer than C. Writer, serialization,
metadata and atomic publication are unchanged. All 67 STORE reference cases
and 48 checks in each build mode pass.
[Raw evidence](codec-performance-10.json) preserves baseline I/O profiles,
paired Rust/C samples, all-mode controls, separate metadata/SFX measurements
and the full selected replay.

[Codec performance task 11](codec-performance-11.md) evaluates four range-coder
arithmetic and inlining variants. The strongest variant confirms modest ALZ
extraction gains, but LZP extraction takes 2.6% longer and ALZ-best creation
3.5% longer, without a memory benefit. All variants are rejected; production
source and rebuilt CLI match task 10 exactly. Four new regression tests remain,
with nine range checks passing in both debug and release after restoration.
[Raw evidence](codec-performance-11.json) preserves profiles, generated ARM64
code, all variants, 258 benchmark archive/tree checks and the confirmation.

[Codec performance task 12](codec-performance-12.md) retains constant-stride
multimedia loops: filtered LZP creation/extraction takes 6.1%/10.1% less time
than preceding Rust on the transform-heavy workload. Frame-based variants
regress mono encoding and are rejected. CRC, readers, executable/fax filters
and crypto remain unchanged. All 731 modern reference cases and 33 focused
checks in each build mode pass. Rust still trails C on LZ78 extraction here.
[Raw evidence](codec-performance-12.json) preserves component timings, isolated
CLI profiles, paired Rust/C samples, controls, trial sources and full parity.

Tasks 23–26 acceptance: [Rust test coverage](rust-native-task-23.json),
[fixture/parity tooling](rust-native-task-24.json),
[benchmark tooling](rust-native-task-25.json),
[packaging and retirement](rust-native-task-26.json).
The [retirement manifest](rust-native-retirement.json) preserves hashes of every
retired source/tool file.

Reports below are historical snapshots. Source paths and commands in them refer
to their recorded revision, not the maintained Rust workflow. Use the current
[development guide](../development.md) and [tool guide](../../tools/uharc-dev/README.md).

# Saved validation records

These small reports preserve the evidence from earlier validation runs. Paths
inside the reports describe their original run locations; the old build trees,
binaries, extracted copies and generated archives were removed during cleanup.
They are historical evidence, not a claim that every result describes the current
source revision. See [development](../development.md) and
[parity coverage](../original-compression-parity.md) for scope and remaining gates.

- `compatibility.json`: original/native cross-decoding results.
- `refactor-compatibility.json`: cross-decoding after the module refactor.
- `refactor-equivalence.json`: comparisons against the pre-refactor native binary.
- `native-metadata-roundtrip.json`: direct ROSilicon metadata and signature verification.
- [Root layout verification](root-layout.md): clean build/tests after relocation,
  retained inputs, and the remaining manual Git attachment step.
- [Initial direct parity run](original-parity-initial.md) and its
  [JSON report](original-parity-initial.json): 32 original/native comparisons,
  four decoding directions and the remaining container differences.
- [Container corrections](original-parity-container-fixes.md) and its
  [JSON report](original-parity-container-fixes.json): fixes for the three
  initial differences, rerun parity, and macOS regression/sanitizer validation.
- [Expanded parity](original-parity-expanded.md) and its
  [JSON report](original-parity-expanded-reviewed.json): 374 cases, effective
  dictionary assertions, boundary/media/solid/password coverage and option fixes.
- [Solid witness recheck](solid-witness-recheck.json): current checked-in `ALL`
  payloads versus the pinned direct original-generated archives.

- [C reference gate and replay](c-reference.md): 731 normalized archive matches,
  16 separate full-path cases and 2,988 passing cross-decoding checks. Links the
  frozen reference, acceptance replay and deliberate scope differences for Rust.
  The completed corpus report records its checkpoint/resumed execution segments;
  historical incomplete and failing runs remain preserved separately.

- [Complete Rust implementation](rust-complete.md): current Rust acceptance status,
  source/binary identity, platform scope and compatibility evidence.
- [C versus Rust performance](c-vs-rust-performance-2026-11-20.md): repeated native
  macOS measurements of compression, extraction, archive size and process memory,
  with raw samples and exact binary/input hashes.
- [Rust-native redesign baseline](rust-native-baseline.json) and its
  [readable inventory](../refactoring/rust-native-inventory.md): Task 1 source,
  binary, reference/corpus identities and migration assignments, verified by
  inspection and hashes without rerunning executable tests or benchmarks.
- [Rust-native Task 2](rust-native-task-02.json): typed core options, errors,
  contexts and progress contracts; focused debug/release tests, workspace
  compilation and unchanged production codec sources/binary identities.
- [Rust-native Tasks 3–8](rust-native-tasks-03-08.md): owned core algorithms, integrated production paths, focused
  acceptance, resumed parity and measured timing/memory.

- [Owned ALZ decoding](rust-native-task-11.md)
- [Owned ALZ encoding](rust-native-task-12.md)

- [Task 13: owned PPM model](rust-native-task-13.md)
- [Task 14: safe PPM decoder](rust-native-task-14.md)

- [Rust-native Task 15: PPM encoder](rust-native-task-15.md) — owned encoding, frozen option replay, isolation and measured compression results.

- [Rust-native Task 16: legacy basic codecs](rust-native-task-16.md) — owned 0.4 dispatch, 40 original archives, and explicit remaining PPM failures.

- [Rust-native Task 17: owned legacy ALZ/PPM](rust-native-task-17.md)

- [Tasks 18](rust-native-task-18.md), [19](rust-native-task-19.md), [20](rust-native-task-20.md): safe archive/platform implementation and evidence; final CLI adapter cleanup pending.
