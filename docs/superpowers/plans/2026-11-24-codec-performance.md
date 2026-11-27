# Codec performance execution plan

Date: 2026-11-24. Status: tasks 1–15 complete, including UHA03 PPM follow-up 13a; available-corpus acceptance on macOS ARM64.

Task 1 evidence: [baseline and profiling report](../../validation/codec-performance-01.md).
Task 2 evidence: [ALZ match-search report](../../validation/codec-performance-02.md).
The bounded word comparison is retained; the node-pair representation was
rejected after screening.
Task 3 evidence: [ALZ parsing report](../../validation/codec-performance-03.md).
Both parsing experiments were rejected; the task-2 implementation is retained.
Task 4 evidence: [ALZ models and memory report](../../validation/codec-performance-04.md).
Bounded density storage is retained for 32–39% lower peak creation memory, with
about 3% more normal-mode creation time explicitly accepted; histogram views
were rejected.
Task 5 evidence: [ALZ decoding report](../../validation/codec-performance-05.md).
Both decoding trials were rejected; the task-4 executable is retained exactly,
with two new decoder tests.
Task 6 evidence: [LZP escape-query report](../../validation/codec-performance-06.md).
Contiguous encoder escape sums are retained: 22.3% less creation time than
preceding Rust and 35.5% less than C on the mixed workload; all 98 selected
reference cases pass. The decoder trial was rejected; extraction measured 3.0%
slower than C.
Task 7 evidence: [PPM record-layout report](../../validation/codec-performance-07.md).
Grouped first-order records retain logical indices and 8 MiB storage, with
4.6% less mixed creation time and 6.0% less extraction time versus previous Rust
in the repeat. The earlier conflicting extraction median remains documented.
All 112 selected PPM reference cases pass; both query trials were rejected.
Task 8 evidence: [LZ78 dictionary report](../../validation/codec-performance-08.md).
Literal-root indexing with lazy row clearing reduces mixed creation time by
37.2% versus preceding Rust and 35.0% versus C, using 128.5 KiB of encoder state.
All 100 selected reference cases pass. Whole-table clearing and writer batching
were rejected; decoder source is unchanged.
Task 9 evidence: [RLE encoding and decoder report](../../validation/codec-performance-09.md).
Bulk literals and direct escaped-token stores reduce mixed creation time by
50.9% versus previous Rust, and 53.2% versus C; mixed extraction takes 14.7% less
time than C. Four-byte-run creation remains 3.7% slower than previous Rust, and C
still wins the escape-heavy stress case. All 71 selected reference cases pass.
Task 10 evidence: [STORE and archive I/O report](../../validation/codec-performance-10.md).
Borrowing validated STORE payloads removes a full decoded allocation/copy.
Large 128 MiB extraction takes 12.3% less time than preceding Rust with peak RSS
falling from 262 to 134 MiB; C extraction time is effectively tied. Small-file
extraction has no established speed gain and remains 32.2% slower than C.
All 67 selected STORE cases pass.
Task 11 evidence: [shared range-coder experiments](../../validation/codec-performance-11.md).
Four arithmetic/inlining variants were rejected. The first confirms modest ALZ
extraction gains but adds 2.6% to LZP extraction and 3.5% to ALZ-best creation;
there is no memory benefit. The task-10 executable and production sources are
restored exactly; four additional range tests remain.
Task 12 evidence: [CRC, filters and encryption review](../../validation/codec-performance-12.md).
Constant-stride multimedia loops reduce filtered LZP creation/extraction time by
6.1%/10.1% versus preceding Rust on the transform-heavy workload. Frame-based
variants regress mono encoding and are rejected. CRC, executable/fax filters
and encryption stay unchanged. All 731 modern parity cases and 33 focused
checks per build mode pass; fresh C comparisons retain the LZ78 extraction gap.
Task 13 evidence: [legacy version/family review](../../validation/codec-performance-13.md)
and [completed UHA03 PPM follow-up](../../validation/codec-performance-13a.md).
All 48 UHA02, 68 UHA03 and 103 UHA04 original archives extract to independent
expected trees. The earlier review checkpoint left UHA03 PPM unsupported; task
13a implements it and passes all 10 original PPM cases. Both full workspace
suites pass (200 debug and 200 release tests), plus the five final affected debug
tests. Separate C timings and profiles are recorded. Methods 78/79 still lack
independent valid original fixtures; method 80 and SFX have derived checks.
Task 14 evidence: [build tuning experiments](../../validation/codec-performance-14.md).
PGO and native tuning were rejected as defaults after separate eight-pair
Rust/C comparisons and regression confirmations. The current thin-LTO,
one-codegen-unit portable build is retained. Each build passes 731 modern
parity cases and 219 original legacy fixtures; the two experimental release
suites each pass 200 tests. Recipes, build costs, profiles and raw samples
are preserved. Task 15 is next; final campaign acceptance remains pending.

Task 15 evidence: [final acceptance and comparisons](../../validation/codec-performance-15.md).
All 731 modern cases, 219 original legacy archives, 206 debug and 206 release tests pass.
Final eight-pair comparisons and fresh review are complete; normalized archives,
negative results, deferred coverage and one raw-API limit minor are documented.
Actions remain disabled and the branch remains local and uncommitted.

## Ordered work

| Task | Area | Deliverable |
| --- | --- | --- |
| 1 | Baseline and profiling | Current encode/decode matrix for all eight modes; extended diagnostic coverage |
| 2 | ALZ match search | Faster candidate comparison/traversal, preserving exact match decisions |
| 3 | ALZ parsing | Less repeated literal-cost and parse work, preserving token choices |
| 4 | ALZ models and state | Less model/classification/reset overhead and measured memory behavior |
| 5 | ALZ decoding | Faster plain and multimedia decoding with safe overlap handling |
| 6 | LZP | Review remaining history, probability and escape costs in both directions |
| 7 | PPM | Review prediction, context lookup and model maintenance in both directions |
| 8 | LZ78 | Review dictionary lookup, bit emission and phrase reconstruction |
| 9 | RLE | Faster encoding and a measured review of remaining decoding costs |
| 10 | STORE and archive I/O | Reduce remaining full-buffer work where end-to-end measurement supports it |
| 11 | Shared range coding | Review normalization, probability lookup boundaries and output emission |
| 12 | CRC, filters and encryption | Review shared byte-processing costs and preserve exact transformations |
| 13 | Legacy UHA02/UHA03/UHA04 decoding | Establish version-specific compatibility, then profile and selectively optimize each decoder family |
| 14 | Build tuning | Compare portable, PGO and optional native-CPU builds on held-out inputs |
| 15 | Acceptance | Final all-mode speed/memory/size comparison, parity and local validation |

Execute in order. Task 1 may reprioritize later work based on measured cost;
record the reason without dropping any mode's review. Tasks 2–5 cover `-m1`,
`-m2` and `-m3` separately, not just best mode. A completed task means a retained
improvement **or** a recorded, evidence-backed decision to keep current code.

## Measurement and completion rules

1. Pin input hashes, effective options, source revision/diff, compiler, build
   flags, executable hashes and host details. Preserve an immutable copy of the
   immediately preceding Rust executable before changing code.
2. Establish a profile and one hypothesis. Change one mechanism at a time.
   Temporary instrumentation may perturb execution; only ordinary release builds
   establish speed gains. Keep historical diagnostic patches unchanged.
3. Run focused equivalence and boundary tests appropriate to the change, then
   selected independent C parity cases. Existing correctness tests may already
   pass before optimization; do not invent failing behavior or use unit-test
   wall-clock thresholds as performance gates.
4. Screen variants cheaply if useful, then use at least eight alternating pairs
   plus excluded warmups for retained claims. Never overlap timing with builds,
   tests, profilers or another controlled benchmark. Inspect individual workloads
   and sample variation; small changes around 1–2% are provisional without
   repeatable evidence. Repeat only to resolve an actual uncertainty.
5. Measure compression and extraction separately, including controls for the
   opposite direction when a shared model changes. Record CPU/wall time, peak
   RSS, compressed size and hashes. No averaging away a reproducible regression.
   A memory-only improvement is labeled as such, with its time cost explicit.
6. After accepting or rejecting the experiment, write a new report and retain
   raw samples/reproduction details under `docs/validation/codec-performance-NN.*`.
   Mark the task complete and link its report. Preserve earlier evidence. Stage
   or commit only when requested; planning itself does not authorize a push.

Use the existing nine end-to-end workloads: eight modes on the mixed 12-MiB
input and full Mozilla with a 32-MiB dictionary in ALZ best mode. Supplement
diagnostics with independently pinned text, executable/binary, multimedia,
repetitive and incompressible data, tiny inputs, dictionary wrap and solid-member
boundaries. Synthetic cases explain a mechanism; they do not replace corpus
results. Use independent reference outputs for parity, not new expected bytes
generated by the candidate. Keep PGO training and held-out evaluation disjoint.

Full 731-case replay is required at the final gate and after broad changes to
shared serialization, range coding or transformations. A local codec edit starts
with its relevant modes/edge cases. Documentation-only changes require no codec
tests or benchmarks. Compare the selected case IDs with the manifests rather
than assuming one name glob covers every dictionary, filter and member boundary.

## Task 1 — Pin the current baseline and complete diagnostic coverage

**Files:** `tools/uharc-dev/examples/codec_timing.rs`,
`tools/uharc-dev/src/benchmark.rs`, `tools/uharc-dev/tests/benchmark.rs`,
`bench/profiling.md`, `tools/uharc-dev/README.md`.
Create `docs/validation/codec-performance-01.md` and its machine-readable evidence.

- [x] Verify the frozen C binary against `references/c/baseline.json`, audit the
  retained bundle, and locate the independently pinned Silesia inputs. Record
  the baseline main revision and fresh Rust release executable identity.
- [x] Run the existing nine-workload C/Rust benchmark with eight pairs. Preserve
  this Rust executable separately for later Rust/Rust comparisons. Refresh all
  eight modes and both directions, including ALZ fast/normal and LZ78, which were
  not included in the most recent step 6 timing matrix.
- [x] Extend payload timing beyond the current `lzp-encode`, `lzp-decode`,
  `ppm-decode` and `rle-decode`. Planned selectors are `alz1-encode/decode`,
  `alz2-encode/decode`, `alz3-encode/decode`, `ppm-encode`,
  `lz78-encode/decode` and `rle-encode` (each slash denotes two selectors).
  STORE stays an archive/I/O measurement, not an artificial codec kernel.
- [x] Generalize input selection to support the full Mozilla workload as well
  as mixed prefixes. Reconstruct effective options, member order and filters
  from pinned archives. Every encoder result must equal its reference payload;
  every decoder result must equal independently pinned prepared input.
- [x] Preserve the declared timing boundary: fresh codec state/output and state
  cleanup included; preparation, filters, file I/O and output checks excluded.
  Do not label the example's wall samples as CPU time or peak RSS. Add focused
  checks rejecting unknown selectors, incomplete reports and tampered inputs,
  plus independent short-fixture equality for new directions; retain
  benchmark-runner tests if its implementation changes.
- [x] Profile ALZ stages first, then establish a coarse cost breakdown for the
  remaining modes. Use host profiling where available or safe isolated counters
  otherwise. Record setup/reset, match/context lookup, models and coding costs
  without adding overlapping inclusive timings into a false total.

**Done when:** the current comparison matrix and reproducible diagnostic entry
points exist, every added direction verifies independently, and tasks 2–14 have
measured priorities. Tooling changes alone do not require a full codec rewrite
or a new full parity replay.

Commands already supported, run from the checkout root after supplying the
actual bundle and corpus locations (output paths must be new):

```sh
cargo build --release --locked -p uharc-cli -p uharc-dev
target/release/uharc-dev audit \
  --baseline "$C_REFERENCE_DIR" \
  --index docs/validation/c-reference-2026-11-19.json
target/release/uharc-dev benchmark \
  --baseline-binary references/c/macos-arm64/uharc \
  --binary target/release/uharc \
  --corpus "$CORPUS_DIR" \
  --output build/parity/codec-performance-01-c \
  --repetitions 8
```

The selectors are now implemented. The large workload uses
`alz3-32m-mozilla-encode` and `alz3-32m-mozilla-decode`; see the
[profiling guide](../../../bench/profiling.md) for current commands and limits.

## Task 2 — ALZ match search

**Files:** `crates/uharc-core/src/shared/alz/search.rs`, with callers in
`shared/alz/parser.rs` (all shortened core paths below are relative to
`crates/uharc-core/src/`).
**Tests:** core `alz_encode`, `alz_state`; selected ALZ reference cases.

- [x] Measure tree traversal, recent-distance scanning, comparison lengths and
  reset work separately for all three levels and the large dictionary.
- [x] Test a safe bounded word-at-a-time equality path for long candidate
  matches, resolving the exact first mismatching byte. Keep a small-tail path
  and account for overlapping inputs and dictionary boundaries.
- [x] Only if traversal remains dominant, test a separate layout/locality
  change. Preserve search depth, visited candidates, match lengths, distances,
  comparison order and tie breaking. Do not combine it with the comparison
  experiment before measuring each independently.
- [x] Exercise 0–255-byte comparison boundaries, repeated prefixes, equal-cost
  candidates, member boundaries and dictionary wrap. Benchmark `m1`, `m2`, `m3`
  and full Mozilla, with decode controls and peak memory.

**Done when:** exact decisions and bytes remain stable and the report establishes
which search experiment to retain or reject on each level.

**Result:** bounded eight-byte comparison retained. Eight-pair compression time
changes versus preceding Rust: −7.5%, −5.4%, −12.3% and −7.9% for fast, normal,
best and full Mozilla respectively; fresh C comparisons are −14.2%, −8.7%, −8.9%
and −4.2%. All 290 selected frozen ALZ cases pass. See the report for raw samples,
decode/memory controls, exact-decision checks and the rejected layout experiment.

## Task 3 — ALZ parsing and literal costs

**Files:** `shared/alz/parser.rs`, `shared/alz/live.rs`,
`shared/alz/scoring_tables.rs` only if measured lookup work warrants it.
**Tests:** core `alz_encode`, `alz_state`; selected ALZ reference cases.

- [x] Profile repeated density summation in `Parser::accept`, lookahead and
  candidate evaluation after task 2. Identify reuse before adding a cache.
- [x] Trial bounded prefix sums or reusable cost queries with exactly the same
  wrapping arithmetic, rounding and model-update timing. Prefer a bounded live
  window; account explicitly for memory if a full-input structure is proposed.
- [x] Preserve parse horizon, token decisions and cost ties. Cover model/block
  transitions, short final blocks, long literal stretches and solid members.
- [x] Compare all ALZ levels and the large dictionary; reject a local cost-query
  win that causes a reproducible end-to-end or memory regression without an
  explicitly justified tradeoff.

**Done when:** the report separates reduced parsing work from search/model work,
and accepted output is byte-identical.

**Result:** in-place selected-block prefix sums and skipped deferred cost
evaluation were both rejected. Two-pair screens showed no consistent gain;
full-Mozilla creation medians increased 2.4% and 1.8% respectively. No new speedup
is claimed. All trial archives match the frozen C hashes; arithmetic, bounded
decision-equivalence and existing ALZ tests pass. Final source and rebuilt CLI
exactly match task 2, so its accepted C/Rust comparison remains current.

## Task 4 — ALZ probability models, classification and state

**Files:** `shared/alz/live.rs`, `byte_model.rs`, `models.rs`, `codec.rs`,
`state.rs`, `storage.rs`, `arena2d.rs`, `arena_c4.rs`, `multimedia.rs`, and
`encoders/alz.rs`; edit only the measured subset.
**Tests:** core `alz_encode`, `alz_decode`, `alz_state`, `member_priority`;
engine `operation_isolation` if allocation reuse changes lifetimes.

- [x] Attribute time/memory to five-transform histogram/class selection,
  256-frequency row copies, table clearing, arena access and input-sized density
  storage. Separate per-operation setup from per-byte processing.
- [x] Trial one change at a time: reduce redundant copies/initialization, reuse
  capacity with full logical reset, or improve hot-table locality. Reduce the
  density lifetime/window only after proving which entries parsing can revisit.
- [x] Preserve every class score and selection fallback, model update/rescale,
  arena index and state reset. Include existing Mozilla, Samba and ZIP witnesses
  alongside multimedia, ordinary literals, repeated reuse and concurrent jobs.
- [x] Benchmark encode and decode separately for all levels; report setup,
  steady-state and peak RSS rather than claiming fewer allocations prove speed.

**Done when:** state lifetime and classification behavior remain correct and the
report identifies a measured benefit or a justified no-change outcome.

**Result:** density costs now occupy at most 75 KiB, reducing peak creation RSS
by 36.1%, 36.0%, 39.1% and 32.4% on fast, normal, best and full Mozilla. This is
retained as a memory improvement: normal-mode creation takes 3.0% more time in
the main eight-pair Rust comparison and 2.9% more in a focused repeat. Other
timing effects are mixed; no general speedup is claimed. Histogram views were
rejected after their screen gain disappeared in eight-pair confirmation. All
290 frozen ALZ cases and 20 focused checks in each build profile pass. The report
records fresh C comparisons, extraction controls and instrumentation limits.

## Task 5 — ALZ decoding

**Files:** `decoders/alz.rs`, `shared/alz/coding.rs`, `codec.rs`, `paths.rs`,
`multimedia.rs`, `storage.rs`, and `shared/bytes.rs` only where necessary.
**Tests:** core `alz_decode`, `alz_state`, `alz_encode` for shared model edits.

- [x] Profile plain literals, plain matches, multimedia matches and range/model
  work separately. Account for the existing bulk plain-match path before
  proposing another copy optimization.
- [x] Optimize the measured common case using safe slices and bounded chunks.
  Preserve overlap expansion, ring wrap and output limits. Multimedia matches
  must advance predictors for every output byte; a plain bulk copy is not an
  equivalent replacement.
- [x] Cover distance-one runs, overlapping and nonoverlapping matches, wrap,
  truncated inputs, invalid distances and reset/reuse after failures.
- [x] Measure extraction for archives produced by every ALZ level and the large
  dictionary; verify encoder controls for any shared-model changes.

**Done when:** independent outputs/errors remain correct and extraction results
are recorded separately from encoding results.

**Result:** the existing plain bulk-copy path remains appropriate; multimedia
matches contribute only about 3% of measured output. Match-tree counter removal
and literal lookup without per-node exclusion checks were each screened and
confirmed with eight pairs, then rejected for lack of repeatable gains. Final
production source and rebuilt CLI reproduce task 4. Two decoder boundary tests
are retained; 17 focused checks pass in each build profile. Fresh eight-pair
extraction comparisons use 7–12% less time than C, reflecting prior work.
Encoding and the full reference replay were not repeated for an identical
executable; the report distinguishes those historical results from fresh checks.

## Task 6 — LZP encoding and decoding

**Files:** `encoders/lzp.rs`, `decoders/lzp.rs`, `shared/lzp/model.rs`,
`shared/lzp/mod.rs` and its tables as justified by profiling.
**Tests:** core `lzp`, `member_priority`; selected LZP reference cases.

- [x] Reprofile with the existing Fenwick prefix-query optimization retained.
  Separate history hits/misses, common probability queries, escapes, model
  updates/rescaling and decoder symbol-tree traversal.
- [x] Trial a measured history/layout or escape/query improvement separately
  for encoder and decoder. Avoid caching frequencies across updates unless
  invalidation is exact and its bookkeeping is included in measurements.
- [x] Preserve predictor indices, update order, history wrap, member resets,
  symbol selection and all filter options; cover incompressible data as well as
  repetitive input, truncation and reused decoder state.
- [x] Report both directions versus preceding Rust and C, including memory.

**Done when:** the remaining bottlenecks and keep/reject decisions are documented
without attributing the earlier prefix-query gain to new work.

**Result:** direct contiguous escape sums retained in the encoder; materialized
weight-table trials rejected independently in both directions. Creation RSS is
unchanged against preceding Rust. Original decoding remains; no new extraction
gain is claimed. Independent interval coverage, 98 selected reference cases,
18 debug/release checks and eight-pair Rust/C measurements pass. See the
[task-6 report](../../validation/codec-performance-06.md) for raw-evidence links
and measurement limits.

## Task 7 — PPM prediction and model maintenance

**Files:** `encoders/ppm.rs`, `decoders/ppm.rs`, `shared/ppm/predict.rs`,
`model.rs`, `state.rs`, `records.rs`, `cost.rs`, `coding.rs`, `fenwick.rs`,
`selection.rs`, `blocks.rs`, `post.rs`, and `shared/probability.rs` as measured.
**Tests:** core `ppm_encode`, `ppm_decode`, `ppm_state`, private
`shared/ppm/encoding_tests.rs`; concurrent operation coverage for state changes.

- [x] Profile encoder and decoder independently after the existing excluded-mass
  optimization. Separate remaining row scans, context lookup, prediction,
  record maintenance/pruning and range coding.
- [x] First trial reduced repeated work in the hottest lookup/update path.
  Test compact hot records or cached aggregates only as separate experiments
  with exact invalidation and explicit memory measurements.
- [x] Preserve exclusion deduplication, integer costs, frequency totals,
  promotions/pruning, context transitions and text/multimedia selection. Do not
  replace the adaptive predictor with a cheaper but different model.
- [x] Exercise dictionary pressure, rescaling, text/binary/media transitions,
  malformed streams and reuse. Measure both directions on diverse inputs;
  shared probability edits also require affected LZP/ALZ controls.

**Done when:** encoding and decoding have their own profile and measured decision;
the existing PPM advantage over C is not silently traded away on another class.

**Result:** grouped record candidates retained; excluded-prefix and interval-reuse
trials rejected. Five workloads received eight-pair Rust and C comparisons;
mixed extraction was repeated to resolve conflicting noisy samples. Creation
uses 40–50% less time than C, while extraction results vary by input. All 112
selected cases, 14 debug/release checks, lint and formatting pass. See the
[task-7 report](../../validation/codec-performance-07.md) for individual results,
memory measurements and raw evidence. No shared probability/range changes.

## Task 8 — LZ78 dictionary and bitstream work

**Files:** `encoders/lz78.rs`, `decoders/lz78.rs`, `shared/lz78.rs`.
**Tests:** core `lz78`; CLI `lz78_fixtures`; selected LZ78 reference cases.

- [x] Measure sibling-chain child lookup, pruning/reset, bit emission and
  decoder phrase expansion. Refresh current speed before relying on older data.
- [x] If sibling lookup dominates, trial an auxiliary child index or a compact
  lookup structure that leaves dictionary numbering, insertion and pruning
  order unchanged. Include allocation, clear/reset and memory costs.
- [x] Separately trial buffered bit emission or phrase copying only if their
  profiles warrant it. Preserve code widths, bit order and terminal padding.
- [x] Cover dictionary-full transitions, code-width changes, repeated prefixes,
  escaped literals, truncated streams and exact original-binary fixtures.

**Done when:** both directions are compared and any lookup speed gain has an
explicit space/reset cost and independent byte-parity evidence.

## Task 9 — RLE encoding and decoder follow-up

**Files:** `encoders/rle.rs`, `decoders/rle.rs`.
**Tests:** core `rle_encode`, `rle_decode`, `raw_oracle`.

- [x] Profile encoder run discovery, ordinary literal emission and capacity
  growth. Trial bulk literal copying or bounded word comparisons while retaining
  exact escape rotation, run selection and short/extended token forms.
- [x] Cover zero/tiny inputs, every byte/alignment, runs near format thresholds,
  maximal/split runs and final tails. Preserve progress within long runs.
- [x] Reprofile decoding with the existing eight-byte literal fast path intact.
  Only revisit it if remaining overhead is measurable; preserve accepted
  zero-length runs, output limits, trailing-input behavior and partial output on
  malformed input.
- [x] Use long enough diagnostic workloads to distinguish codec work from
  startup, then confirm end-to-end encode/decode performance against Rust and C.

**Done when:** encoding has a measured outcome and decoding has an explicit
review outcome, without presenting startup noise as a codec improvement.

## Task 10 — STORE and archive I/O

**Files:** `crates/uharc-engine/src/encoders/dispatch.rs`,
`decoders/dispatch.rs`, `archive/writer.rs`, `archive/container.rs`,
`archive/wire.rs`, `app/create.rs`, `app/read.rs`, `app/restore.rs`;
platform abstractions only if actual I/O ownership requires them.
**Tests:** engine `archive_write`, `archive_read`, `metadata_format`,
`filesystem`, `operation_isolation`; CLI `commands`, `metadata_cli`,
`selection`, `terminal_progress`, `process` as affected.

- [x] Measure solid-input aggregation, framing moves, archive reads and output
  writes after the completed ownership improvements. Include both large files
  and many small members; distinguish CPU copying from filesystem time.
- [x] Remove the largest remaining redundant buffer or pass first. Consider a
  STORE-specific streaming writer only if its measured benefit warrants the
  larger change. Keep the public owned-result API and share serialization logic
  with any streaming path.
- [x] Preserve member order/CRC, metadata preflight validation, encryption section
  boundaries, SFX framing, error handling and atomic publication. Validate before
  writing and retain failure-cleanup behavior; do not stream invalid metadata
  into a partially published destination.
- [x] Measure metadata-off C-comparable cases separately from metadata/SFX
  workloads. Include all-mode controls when shared archive code changes and
  verify peak memory on large inputs.

**Done when:** the result describes the actual copy/I/O reduction and its effects
on time/RSS, with full parity after broad serialization changes. No unmeasured
claim of zero-copy or metadata speedup.

## Task 11 — Shared range coder

**Files:** `shared/rangecoder.rs` and affected codec call sites only as needed.
**Tests:** core `rangecoder`, affected ALZ/LZP/PPM tests, engine
`metadata_format` and independent frozen cases.

- [x] Reprofile normalization, carry/pending-byte handling and range operations
  after codec work. Read the rejected step 5 experiments before choosing a new
  hypothesis; output preallocation alone is not an established opportunity.
- [x] Trial reduced repeated arithmetic/state loads or a justified call-boundary
  change. Inspect generated code when needed to determine whether work actually
  disappears. Keep renormalization, carry and finalization byte-exact.
- [x] Exercise long pending carries, boundary frequencies, empty/final streams,
  bounded reads and malformed/truncated inputs. Verify every affected user,
  including metadata coding, rather than only the fastest microbenchmark case.
- [x] Run all affected encode/decode controls and full parity before retaining a
  shared change. Reject a microbenchmark-only win with end-to-end regressions.

**Done when:** new evidence supports a retained implementation or explains why
the current range coder remains preferable.

Result: all variants rejected; the rebuilt CLI matches task 10 byte for byte.
The conditional full-parity gate does not apply to an unchanged executable;
whole-campaign acceptance remains task 15. See the task-11 report for all trials.

## Task 12 — CRC, filters and encryption

**Files:** `shared/crc32.rs`, `shared/bytes.rs`, `shared/filter/mod.rs`,
`shared/filter/executable.rs`, `shared/filter/fax.rs`,
`shared/filter/multimedia.rs`, `shared/crypto.rs`.
**Tests:** core `crc32`, `transforms`; engine `archive_write`, `archive_read`,
`metadata_format`; selected filtered/encrypted fixtures and full parity after
broad transformation changes.

- [x] Measure each component separately on representative data, then identify
  which modes/options spend a material fraction of time there.
- [x] Trial one safe block-processing, table-layout or redundant-pass reduction
  at a time. Preserve CRC polynomial/init/final conventions; an instruction for
  a different CRC polynomial is not an equivalent acceleration.
- [x] Preserve executable/fax/multimedia alignment and tails, forward/inverse
  transformations and cipher state reset at each existing section boundary.
  Do not fuse passes whose ordering changes CRCs, filtering or encryption.
- [x] Measure plain, filtered, payload-encrypted and header-encrypted cases with
  appropriate independent references. Report benefits only for options actually
  exercised; rerun other affected modes as controls.

**Done when:** each shared component has a measured review and any retained
change preserves exact bytes and its format-specific edge cases.

## Task 13 — Legacy UHA02, UHA03 and UHA04 decoding

Scope expanded at the user's request on 2026-11-25. A decoder family means the
algorithm/model within a format version: STORE, RLE, LZ78, LZP, PPM, ALZ or an
older combined model, where applicable. The same method number or algorithm
name does not establish identical wire semantics across versions.

**Files:** existing `decoders/legacy04/` modules; new version-specific UHA02 and
UHA03 modules as needed; `options.rs`, engine `archive/container.rs` and decoder
dispatch for version recognition, headers, tables and transforms. Share code
only after equivalence is demonstrated; keep implementations in safe Rust.
**Tests:** existing core `legacy04_basic`, `legacy04_models` and CLI
`legacy04_corpus`; add independent UHA02/UHA03 fixture manifests, core and CLI
coverage, plus affected archive-read/metadata/isolation and modern-format checks.

**Reference starting points:** upstream
[UHA02](https://github.com/seb3773/uharc/tree/main/src/uha02) and
[UHA03](https://github.com/seb3773/uharc/tree/main/src/uha03), especially their
`uha02_codec.c` and `uha03_codec.c` facades. Source inspection on 2026-11-25
found separate header, entry-table and stream dispatch paths. UHA03 has distinct
method ranges and a method-80 STORE alias. Source presence is not proof of
complete, independently validated support; pin an upstream commit and audit it
when this task starts. At task start, the Rust header/options gates accepted only 4 and 6.

- [x] Build a version-by-method coverage matrix for UHA02, UHA03 and UHA04:
  headers/SFX, directory tables, checksums, payload models, solid boundaries,
  filters and password handling where the format supports them. Map upstream
  entry points to current Rust coverage and explicit gaps; do not route 2 or 3
  through 4 merely because parts of the source look similar.
- [x] Pin independent original-format archives, expected member hashes and
  reference executable/source identities for UHA02/UHA03. Retain the existing
  103-archive UHA04 corpus. Verify original/reference behavior and upstream
  licensing/provenance before porting missing code. Treat unavailable methods
  or insufficient fixtures as explicit coverage gaps, not implied support.
- [x] Add missing Rust version/header/table/decoder support before optimizing
  those paths, with version-specific validation and bounded reads. Verify CLI
  list/test/extract, CRCs, malformed/truncated streams, model resets and
  concurrent instance isolation against independent outputs. No legacy encoder
  or new 0.6 archive-byte format is included in this extension.
- [x] Profile each applicable decoder family separately for each version.
  Record families with too little workload for a meaningful speed claim. Apply
  modern-code lessons only where semantics match; trial measured copying,
  lookup or state-layout changes individually without substituting 0.6 models.
- [x] Validate the complete available corpus for every affected legacy version
  after changes, plus UHA04/UHA06 regression coverage when shared code changes.
  Preserve output/error behavior, filter ordering, section boundaries and safe
  filesystem publication.
- [x] Report decoding time/RSS by version and family. Compare supported paths
  with preceding Rust and the frozen C decoder; new UHA02/UHA03 paths have no
  preceding-Rust speed baseline. If the frozen C binary lacks a version/method,
  use a separately pinned reference and label it. Never replace the campaign's
  frozen C binary or imply its existing parity results cover new versions.

**Done when:** the UHA02/UHA03/UHA04 coverage matrix records each applicable
family's compatibility, independent validation and performance outcome. Missing
support or blocked reference coverage remains explicit pending work and prevents
a claim of complete legacy support. Optimizations are retained only after the
relevant version-specific tests; this remains decode-only compatibility work.

**Review result:** the [initial measured matrix](../../validation/codec-performance-13.md)
left UHA03 PPM unimplemented. The [13a completion report](../../validation/codec-performance-13a.md)
closes that implementation gap. Original valid method 78/79 fixtures remain an
explicit validation limit; no complete historical-format coverage is claimed.

## Task 13a — Complete UHA03 PPM compatibility

Follow-up authorized by "Next step" after the legacy review. Implement the
[UHA03 PPM acceptance](../../validation/legacy03-ppm-pending.md) before task 14.

- [x] Pin task 13 Rust and unchanged C reference; require all 10 original PPM archives to extract and watch the missing-decoder test fail.
- [x] Port independent owned frequency/cost models, predictions, list/order cascade, matching, text and boundaries; verify intermediate decisions against C where needed.
- [x] Pass all 68 UHA03 originals, bounded malformed/truncated inputs, failure/reuse and concurrency, plus UHA02/UHA04/UHA06 shared regressions.
- [x] Measure ordinary release against separate legacy C, document limits and preserve frozen C, previous work and Actions settings.

**Done when:** the 10 PPM originals list/test/extract to independent hashes, the
unsupported gate is removed, safe model tests pass, and measurement evidence is recorded.

## Task 14 — Build tuning experiments

**Files:** `Cargo.toml` only for an accepted portable setting;
`bench/profiling.md`, `tools/uharc-dev/README.md`, and task report for reproducible
isolated build recipes. Production settings remain unchanged during trials.

- [x] Start from current thin LTO and one codegen unit; these are already
  enabled. Record compiler/LLVM versions and use separate target directories
  for the portable baseline, PGO collection/use and optional native-CPU builds.
- [x] Train PGO on balanced encode/decode workloads across modes. Evaluate on
  held-out files, types and sizes to expose overfitting; retain training hashes,
  profile data identity, merge/build commands and toolchain requirements.
- [x] Compare each build independently against the same portable Rust baseline
  and frozen C. Label native CPU results as host-specific; never silently ship
  a native-only binary as the portable package or replace the C reference.
- [x] Run full parity for a retained build configuration and report executable
  size, build cost, CPU/wall time and RSS. Keep an experiment optional if gains
  depend on a CPU or training corpus that general releases cannot assume.

**Done when:** there is evidence for adopting, offering optionally, or rejecting
each build variant. No new compiler dependency or default flag is assumed useful
before measurement.

## Task 15 — Final acceptance and comparison report

**Files:** create `docs/validation/codec-performance-15.md` plus raw/structured
evidence; update `docs/validation/README.md`, `docs/README.md`, and this plan's
status/report links. Modify benchmark tooling only to fix an actual evidence gap.

- [x] Audit the unchanged 741-artifact C bundle. Run all 731 normalized archive
  comparisons and both decoding checks per case, the existing UHA04 corpus and
  the UHA02/UHA03 corpora established in task 13, and affected
  metadata/SFX/progress/error/concurrent-operation checks. Publish the legacy
  version/method coverage matrix and any unresolved support gaps separately
  from the existing 731-case modern-format parity count.
- [x] Run the full local debug and release test suites, formatting check and
  Clippy with warnings denied. Clippy is Rust's static lint checker, not a
  performance test. Complete native platform checks only where hosts exist and
  state the remaining platform limits.
- [x] Benchmark the final portable build versus frozen C and the starting Rust
  build in separate eight-pair comparisons over all nine standard workloads.
  Add the established per-task edge/workload controls. Keep optional PGO/native
  results separate from portable results.
- [x] Publish per-mode compression and extraction CPU/wall time, peak RSS,
  compressed size and parity status, including negative/inconclusive results.
  Link intermediate reports, rejected experiments, source/build/input identities
  and all raw samples; do not combine independent percentages into a speed claim.
- [x] Remove only disposable experiment artifacts after evidence is retained.
  Confirm no temporary instrumentation leaked into production, no unsafe core
  code/new C dependency was introduced, and frozen references remain intact.
  GitHub Actions stay disabled; no hosted run, push or release is part of this
  acceptance task without a subsequent user request.

**Done when:** every mode has an honest final comparison, compatibility gates
pass, and remaining bottlenecks are documented for the next campaign. The plan
does not require Rust to beat C on every input to report completion accurately.

## Final execution review checklist

- [x] All eight current modes have encoding and decoding measurements; every
  ALZ level is covered explicitly. UHA02/UHA03/UHA04 are treated as decode-only,
  with version-specific compatibility, corpus coverage and remaining gaps.
- [x] Every retained optimization has independent correctness evidence and
  preceding-Rust/C comparisons appropriate to the change.
- [x] Memory, compressed size, build portability and error semantics are visible
  alongside throughput; no format/quality change is disguised as optimization.
- [x] Evidence distinguishes measured bottlenecks from proposed experiments,
  and a no-change result can complete a task without forced rewriting.
- [x] All work remains local and the user's disabled-Actions policy is intact.
