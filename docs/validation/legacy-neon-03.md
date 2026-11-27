# Legacy/NEON task 3 — UHA02 batched run updates

Date: 2026-11-26. Decision: **retain trial A**. Task 3 only is complete.

Batching a continuing run after its context settles reduces extraction elapsed
time by **7.1–8.6%** on the repeated derived mode-0/1/5 controls, with **10.5–13.2%
lower CPU time**. These are separately labeled derived archives. The available
original archives contain little batchable run work, so **no broad original-corpus
speedup is claimed**. The three mixed executable controls remain near neutral.

The tradeoff is explicit: original random2/random3 take **3.6%/2.9% more elapsed
time** in confirmation (about **0.17/0.13 ms**, CPU +2.1%/+2.4%). Image STORE and
multimedia STORE repeat at +2.1%/+2.4% (about 0.07/0.14 ms). Those paths do not
execute the new batch, so the experiment does not establish the underlying cause;
they remain measured costs, not a claimed codec mechanism. Peak RSS differences
versus task 2 range from -16 to +32 KiB in the primary series; no model storage was
added. One large LZ78 sound outlier reversed on repeat.

An additional `inline(never)` trial did not demonstrate a reliable independent
improvement and is rejected. Both trials and every sample remain available.
This report does not add earlier task percentages or claim a NEON improvement.

## Implementation and exact behavior

Production changes are limited to `decoders/legacy02/model.rs::Model::run` and
the new decoder-private `LiteralModel::add_repeated` in
`decoders/legacy_probability.rs`.

- The 255 dictionary bytes are filled in at most two bounded slices across wrap.
  Position and the dictionary's usable-byte saturation match scalar insertion.
- The initial five transformed bytes, sign/history changes and literal updates
  remain scalar. For modes 0/1/5, one further scalar update establishes a fixed
  context before batching. In mode 1 this matters when the fourth transformed
  symbol differs from the final repeated symbol.
- Modes 2/3/4 keep their per-byte updates because context depends on the advancing
  counter. The counter uses the same wrapping addition in the batched branch.
- Every batch stops at the next 0x4000 rescale. Counts and suffix summaries round
  upward at exactly the same points as repeated scalar additions; no rounding
  or rescale is deferred across a threshold.
- Runs reaching or passing the output limit preserve the existing five initial
  updates and skip subsequent literal updates. `written` still advances by the
  full run length; output writes remain bounded. This behavior was preserved,
  not changed as an incidental fix.

Task 2's `Range`, all other model operations, decoder dispatch, progress,
allocation/error behavior, filters, public APIs and the core `forbid(unsafe_code)`
policy remain unchanged. Existing `LiteralModel::add`/`halve` production text is
unchanged. UHA03 is the other consumer of that decoder-only model and is checked
below. There is no encoder caller or opposite encoding direction affected by the
new helper; full modern 731-case acceptance remains task 29.

## Baseline profile and derived controls

A separate instrumented copy of the accepted task-2 sources profiled all 24
combined UHA02 originals. It timed entire run calls, without a per-update timer.
Every diagnostic extraction matched its independent tree. Diagnostic times are
not interchangeable with the ordinary release comparisons.

- EXE1/2/3 each contain four continuing mode-0 runs: 9,414–9,417 post-initial
  updates in total. Run time was roughly 0.04 ms, too little for a substantial
  archive-level gain.
- MED1/2/3 each contain one continuing mode-3 run, with 1,017 updates; that mode
  retains its scalar context sequence.
- ZERO1/2/3 each contain one terminal 100,000-byte run. Remaining model updates
  are already skipped. Other combined originals had no runs in this profile.

Six **derived** controls replace only the combined payload of R02ZERO1. An
independent Python integer-interval writer emits a mode control, a 99,744-byte
continuing zero run, then a 256-byte terminal zero run. Original metadata, member
CRC, expected file path and all 100,000 zero bytes are preserved. Header packed
size and its checksum are adjusted. The expected output comes from the original
fixture, never from the candidate. Task-2 Rust, retained A, rejected B and pinned
newer C all independently extract the expected tree in every mode. These six
controls do not increase the 219-original coverage count.

The baseline diagnostic recorded 99,739 post-initial updates per derived control;
run time was 0.23–0.38 ms. The script, derived archive bytes, source-archive hashes,
expected trees and checks are retained in `build/legacy-neon-03/derived*`.

## Correctness and checkpoints

Five new source-local tests first passed against the original scalar operations,
then against the candidate. The plan explicitly permits baseline-first equivalence
for a behavior-preserving optimization; no artificial failure was introduced.

- Every symbol, all increments 2/8/32/128, totals immediately below 0x4000,
  updates just before/at/after rescaling, zero updates and multiple rescalings.
  Tests compare all 256 counts, 16 suffixes and subsequent interval answers.
- Full `Model` equality, including every literal row, dictionary byte, counters,
  history, sign, contexts, recent distances and coder tables. The frozen scalar
  run oracle covers all six modes/four orders, transform-byte boundaries,
  counter wrap, output ending within the first five bytes or at/around the run
  boundary, dictionary wrap/saturation and repeated rescales.
- Long continuing runs through 131,072 bytes and a maximum encoded terminal run
  of 16,777,471 bytes exercise member-limit behavior without excessive writes.
- Each candidate passed **37 core library + 9 early-format CLI tests in debug and
  release: 46 + 46**, formatting, all-target workspace Clippy with warnings denied,
  and whitespace checks. CLI checks include list/test/extract, malformed input,
  canaries, reset, progress, filters and independent operations.
- Each exact release executable extracted **219/219 original trees**: 48 UHA02,
  68 UHA03 and 103 UHA04, plus the six separately counted derived trees.
  All 134 pinned newer-C source hashes remain unchanged.

Before production edits, `initial/` saved the complete source archive, all
uncommitted files/diff, index, branch and HEAD. `implementation/` is A before its
lengthy tests; `implementation-b/` is the outlining trial before its tests.
`trial-a/` and `trial-b/` retain exact binaries, sources, scripts, validation logs
and measurements. Final A sources and `target/release/uharc` were restored to
those exact already-validated hashes. No repeated validation was needed after
byte-identical restoration; the completion guard rechecks all identities.

## Ordinary release extraction measurements

Native Apple M3 Max/macOS ARM64, ordinary portable release, thin LTO, one codegen
unit. No native CPU flags, PGO or concurrent build/test/profile during timing.
Each comparison uses one excluded warmup per executable, then eight alternating
measured pairs. Filesystem cleanup and independent SHA-256 tree verification run
outside each timed child process. `wait4` records elapsed/user/system/CPU/RSS.
Every sample, archive size, command, source/input/compiler/binary identity and
verification result is in [structured evidence](legacy-neon-03.json).

A has 112 primary comparisons plus 16 confirmations. B has 112 primary comparisons
plus 26 confirmations. The separate B-vs-A control has 16 comparisons. Total:
**282 comparisons, 4,512 measured process samples, 564 excluded warmups**.
Duplicate copies of accepted A evidence are not counted twice.

Negative deltas mean less elapsed/CPU time, not a throughput percentage. Differences
near 1–2% remain provisional. Primary and confirmation results are both visible.

### Derived continuing runs versus task 2

| Workload | Task 2 ms | Candidate ms | Elapsed Δ | CPU Δ | RSS Δ KiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| run-continuing-mode0.uha | 4.246 | 3.904 | -8.1% | -10.2% | +32 |
| run-continuing-mode1.uha | 4.316 | 3.991 | -7.5% | -11.1% | +32 |
| run-continuing-mode2.uha | 4.287 | 4.346 | +1.4% | +1.0% | +16 |
| run-continuing-mode3.uha | 4.263 | 4.325 | +1.5% | +1.0% | +0 |
| run-continuing-mode4.uha | 4.219 | 4.281 | +1.5% | +2.4% | +16 |
| run-continuing-mode5.uha | 4.301 | 4.214 | -2.0% | -8.9% | +32 |

Confirmation:

| Workload | Task 2 ms | Candidate ms | Elapsed Δ | CPU Δ | RSS Δ KiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| run-continuing-mode0.uha | 3.787 | 3.517 | -7.1% | -10.5% | +32 |
| run-continuing-mode1.uha | 3.839 | 3.508 | -8.6% | -13.2% | +32 |
| run-continuing-mode2.uha | 3.785 | 3.774 | -0.3% | +0.5% | +16 |
| run-continuing-mode3.uha | 3.752 | 3.726 | -0.7% | +1.4% | +0 |
| run-continuing-mode4.uha | 3.702 | 3.748 | +1.2% | -1.0% | +16 |
| run-continuing-mode5.uha | 3.785 | 3.511 | -7.2% | -10.9% | +32 |

### All original controls versus task 2

The table includes all 48 UHA02 originals, UHA03/UHA04 LZP controls and three
UHA03 combined-family controls. UHA03's combined classes use fourteen method
values per family. An early runner display label used twelve; the raw samples
are preserved and the structured evidence supplies corrected display labels.
This labeling issue changes no command, archive, sample or result.

| Workload | Task 2 ms | Candidate ms | Elapsed Δ | CPU Δ | RSS Δ KiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| R02EXE0.UHA | 6.829 | 6.778 | -0.7% | +0.3% | +16 |
| R02EXE1.UHA | 38.662 | 39.045 | +1.0% | +0.4% | +16 |
| R02EXE2.UHA | 38.452 | 38.431 | -0.1% | -0.1% | +0 |
| R02EXE3.UHA | 38.607 | 38.419 | -0.5% | -0.2% | +0 |
| R02EXE4.UHA | 8.621 | 8.692 | +0.8% | -0.1% | +16 |
| R02EXE5.UHA | 17.741 | 17.512 | -1.3% | -0.7% | +16 |
| R02IMAG0.UHA | 3.473 | 3.550 | +2.2% | +0.1% | +32 |
| R02IMAG1.UHA | 4.899 | 4.987 | +1.8% | +2.4% | +16 |
| R02IMAG2.UHA | 4.920 | 4.842 | -1.6% | -0.2% | +16 |
| R02IMAG3.UHA | 4.876 | 4.947 | +1.4% | +0.8% | +16 |
| R02IMAG4.UHA | 3.582 | 3.580 | -0.0% | +0.9% | +32 |
| R02IMAG5.UHA | 3.957 | 3.839 | -3.0% | -2.7% | +24 |
| R02MED0.UHA | 6.031 | 6.181 | +2.5% | +1.5% | +8 |
| R02MED1.UHA | 19.278 | 19.293 | +0.1% | +0.0% | -16 |
| R02MED2.UHA | 19.880 | 19.458 | -2.1% | -2.2% | -8 |
| R02MED3.UHA | 19.572 | 19.895 | +1.6% | +1.6% | +0 |
| R02MED4.UHA | 6.322 | 6.448 | +2.0% | +1.5% | +16 |
| R02MED5.UHA | 8.836 | 8.938 | +1.2% | -0.3% | +8 |
| R02ONE0.UHA | 3.650 | 3.623 | -0.8% | -1.2% | +32 |
| R02ONE1.UHA | 3.604 | 3.646 | +1.2% | +1.4% | +16 |
| R02ONE2.UHA | 3.668 | 3.682 | +0.4% | -0.8% | +16 |
| R02ONE3.UHA | 3.682 | 3.650 | -0.9% | -0.1% | +16 |
| R02ONE4.UHA | 3.628 | 3.539 | -2.5% | -1.6% | +24 |
| R02ONE5.UHA | 3.627 | 3.670 | +1.2% | +0.6% | +32 |
| R02RAND0.UHA | 3.762 | 3.624 | -3.7% | -2.4% | +32 |
| R02RAND1.UHA | 4.700 | 4.698 | -0.0% | +0.4% | +16 |
| R02RAND2.UHA | 4.704 | 4.808 | +2.2% | +0.8% | +16 |
| R02RAND3.UHA | 4.709 | 4.806 | +2.1% | +1.4% | +8 |
| R02RAND4.UHA | 3.815 | 3.827 | +0.3% | +0.8% | +32 |
| R02RAND5.UHA | 4.029 | 4.019 | -0.3% | -1.6% | +32 |
| R02SOUN0.UHA | 3.838 | 3.882 | +1.2% | +2.2% | +32 |
| R02SOUN1.UHA | 8.046 | 8.021 | -0.3% | -0.2% | +16 |
| R02SOUN2.UHA | 8.118 | 8.111 | -0.1% | -1.5% | +16 |
| R02SOUN3.UHA | 8.115 | 8.176 | +0.7% | -0.2% | +16 |
| R02SOUN4.UHA | 3.855 | 3.823 | -0.8% | -0.4% | +32 |
| R02SOUN5.UHA | 4.813 | 5.130 | +6.6% | +5.4% | +32 |
| R02TEXT0.UHA | 3.797 | 3.771 | -0.7% | +0.4% | +32 |
| R02TEXT1.UHA | 7.459 | 7.432 | -0.4% | -0.2% | +16 |
| R02TEXT2.UHA | 6.444 | 6.409 | -0.5% | -1.0% | +16 |
| R02TEXT3.UHA | 6.198 | 6.230 | +0.5% | +0.2% | +16 |
| R02TEXT4.UHA | 3.880 | 3.839 | -1.1% | -1.1% | +24 |
| R02TEXT5.UHA | 4.771 | 4.691 | -1.7% | +0.1% | +32 |
| R02ZERO0.UHA | 3.833 | 3.875 | +1.1% | +1.9% | +32 |
| R02ZERO1.UHA | 3.959 | 3.915 | -1.1% | +1.4% | +16 |
| R02ZERO2.UHA | 3.997 | 4.004 | +0.2% | -1.9% | +16 |
| R02ZERO3.UHA | 3.913 | 3.960 | +1.2% | +2.9% | +16 |
| R02ZERO4.UHA | 4.058 | 3.938 | -3.0% | -0.3% | +32 |
| R02ZERO5.UHA | 4.007 | 3.955 | -1.3% | -1.4% | +32 |
| filt_fax_mz.uha | 12.868 | 13.475 | +4.7% | +1.2% | +16 |
| filt_exe_mz.uha | 94.287 | 95.372 | +1.2% | +0.8% | +0 |
| md1_m1.uha | 8.651 | 8.517 | -1.5% | -1.4% | +24 |
| pw_m2.uha | 9.023 | 9.133 | +1.2% | +2.1% | +16 |
| single_text_m3.uha | 6.851 | 6.743 | -1.6% | +0.1% | +16 |

### Confirmation of original outliers and mixed executables

| Workload | Task 2 ms | Candidate ms | Elapsed Δ | CPU Δ | RSS Δ KiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| R02IMAG0.UHA | 3.441 | 3.515 | +2.1% | +0.7% | +32 |
| R02MED0.UHA | 5.971 | 6.115 | +2.4% | +0.9% | +0 |
| R02MED4.UHA | 6.258 | 6.215 | -0.7% | -1.9% | +16 |
| R02RAND2.UHA | 4.602 | 4.768 | +3.6% | +2.1% | +0 |
| R02RAND3.UHA | 4.642 | 4.776 | +2.9% | +2.4% | +16 |
| R02SOUN5.UHA | 4.364 | 4.285 | -1.8% | -0.8% | +32 |
| filt_fax_mz.uha | 12.359 | 12.565 | +1.7% | -0.3% | +16 |
| R02EXE1.UHA | 38.660 | 38.912 | +0.7% | +0.3% | +16 |
| R02EXE2.UHA | 39.112 | 38.857 | -0.7% | +0.6% | +8 |
| R02EXE3.UHA | 38.653 | 38.762 | +0.3% | +0.1% | +16 |

### Separate comparisons against newer C

Newer C is pinned to `dde87c26501855069580ea44359b00519f9e4eaf`.
It emits the wrong directory paths for all six `R02EXE[0-5]` and six
`R02MED[0-5]` archives. Their extracted file-content multiset agrees, but only
207/219 original filesystem trees match. Those twelve are explicitly excluded
from valid filesystem extraction speed claims. EXE1/2/3 also have separately
labeled `t` comparisons measuring decode plus CRC only. Their Rust filesystem
extraction remains independently checked. Historical frozen C rejects UHA02;
there is no fabricated frozen-C timing result.

| Workload | Operation | Newer C ms | Retained A ms | Elapsed Δ | CPU Δ | A RSS KiB | Archive bytes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| R02EXE1.UHA | t | 30.865 | 37.579 | +21.7% | +22.8% | 7088 | 541818 |
| R02EXE2.UHA | t | 30.948 | 36.101 | +16.7% | +17.9% | 7088 | 540683 |
| R02EXE3.UHA | t | 29.656 | 35.191 | +18.7% | +19.4% | 7072 | 538749 |
| R02IMAG0.UHA | x | 3.186 | 3.527 | +10.7% | +16.9% | 2800 | 90129 |
| R02IMAG1.UHA | x | 4.397 | 4.920 | +11.9% | +16.9% | 3008 | 3710 |
| R02IMAG2.UHA | x | 4.405 | 4.865 | +10.4% | +13.6% | 3024 | 3710 |
| R02IMAG3.UHA | x | 4.508 | 4.946 | +9.7% | +15.9% | 3008 | 3710 |
| R02IMAG4.UHA | x | 3.176 | 3.545 | +11.6% | +17.3% | 2800 | 90446 |
| R02IMAG5.UHA | x | 3.883 | 3.936 | +1.4% | +3.6% | 2896 | 96203 |
| R02ONE0.UHA | x | 3.182 | 3.586 | +12.7% | +20.5% | 2704 | 73 |
| R02ONE1.UHA | x | 3.211 | 3.637 | +13.3% | +23.3% | 2768 | 77 |
| R02ONE2.UHA | x | 3.298 | 3.602 | +9.2% | +16.5% | 2768 | 77 |
| R02ONE3.UHA | x | 3.284 | 3.620 | +10.2% | +16.9% | 2768 | 77 |
| R02ONE4.UHA | x | 3.424 | 3.751 | +9.6% | +17.8% | 2704 | 73 |
| R02ONE5.UHA | x | 3.328 | 3.645 | +9.5% | +19.2% | 2720 | 73 |
| R02RAND0.UHA | x | 3.405 | 3.646 | +7.1% | +15.4% | 2768 | 50076 |
| R02RAND1.UHA | x | 4.425 | 4.742 | +7.2% | +12.0% | 2960 | 50100 |
| R02RAND2.UHA | x | 4.262 | 4.750 | +11.4% | +17.0% | 2960 | 50104 |
| R02RAND3.UHA | x | 4.244 | 4.706 | +10.9% | +16.7% | 2960 | 50104 |
| R02RAND4.UHA | x | 3.440 | 3.737 | +8.6% | +15.5% | 2768 | 50459 |
| R02RAND5.UHA | x | 3.749 | 4.065 | +8.4% | +12.2% | 2832 | 53371 |
| R02SOUN0.UHA | x | 3.351 | 3.764 | +12.3% | +16.5% | 2896 | 160119 |
| R02SOUN1.UHA | x | 7.315 | 8.037 | +9.9% | +13.7% | 3296 | 100743 |
| R02SOUN2.UHA | x | 7.420 | 8.097 | +9.1% | +12.8% | 3296 | 100743 |
| R02SOUN3.UHA | x | 7.328 | 8.113 | +10.7% | +14.4% | 3296 | 100743 |
| R02SOUN4.UHA | x | 3.554 | 3.750 | +5.5% | +12.7% | 2896 | 160922 |
| R02SOUN5.UHA | x | 4.670 | 4.756 | +1.8% | -1.4% | 3040 | 170165 |
| R02TEXT0.UHA | x | 3.560 | 3.814 | +7.1% | +14.5% | 3088 | 246535 |
| R02TEXT1.UHA | x | 6.481 | 7.344 | +13.3% | +18.1% | 3328 | 40760 |
| R02TEXT2.UHA | x | 5.585 | 6.397 | +14.5% | +19.7% | 3328 | 35688 |
| R02TEXT3.UHA | x | 5.412 | 6.280 | +16.0% | +19.3% | 3312 | 31207 |
| R02TEXT4.UHA | x | 3.662 | 3.824 | +4.4% | +10.3% | 3088 | 246535 |
| R02TEXT5.UHA | x | 4.584 | 4.896 | +6.8% | +12.0% | 3008 | 38007 |
| R02ZERO0.UHA | x | 3.503 | 3.848 | +9.8% | +15.9% | 2816 | 100075 |
| R02ZERO1.UHA | x | 3.685 | 4.029 | +9.3% | +15.6% | 3008 | 85 |
| R02ZERO2.UHA | x | 3.583 | 4.003 | +11.7% | +16.8% | 3008 | 85 |
| R02ZERO3.UHA | x | 3.662 | 4.041 | +10.3% | +18.9% | 3008 | 85 |
| R02ZERO4.UHA | x | 3.503 | 3.899 | +11.3% | +15.0% | 2704 | 85 |
| R02ZERO5.UHA | x | 3.784 | 4.107 | +8.5% | +13.2% | 2816 | 87 |
| filt_fax_mz.uha | x | 13.118 | 13.158 | +0.3% | +1.1% | 7696 | 67017 |
| filt_exe_mz.uha | x | 100.655 | 95.453 | -5.2% | -5.3% | 12912 | 613114 |
| md1_m1.uha | x | 11.927 | 8.943 | -25.0% | -30.3% | 6192 | 36338 |
| pw_m2.uha | x | 12.395 | 9.039 | -27.1% | -31.9% | 6192 | 36191 |
| single_text_m3.uha | x | 7.122 | 6.662 | -6.5% | -6.0% | 6176 | 31235 |
| run-continuing-mode0.uha | x | 3.879 | 3.975 | +2.5% | +12.9% | 3024 | 97 |
| run-continuing-mode1.uha | x | 3.886 | 3.962 | +1.9% | +6.0% | 3024 | 97 |
| run-continuing-mode2.uha | x | 3.883 | 4.271 | +10.0% | +18.2% | 3008 | 97 |
| run-continuing-mode3.uha | x | 3.762 | 4.170 | +10.9% | +20.9% | 3008 | 97 |
| run-continuing-mode4.uha | x | 3.665 | 4.280 | +16.8% | +21.3% | 3008 | 97 |
| run-continuing-mode5.uha | x | 3.584 | 4.071 | +13.6% | +18.9% | 3024 | 97 |

C comparisons use their own alternating pairs; do not combine their candidate
medians with those from a different pair series. All six derived trees are valid
for C. Stable-mode A remains near or slower than C on these tiny end-to-end
controls; no claim of beating C is made.

## Rejected outlining trial B

The release symbol audit shows the run handler was inlined into the decoder in
both task 2 and A. B added only `#[inline(never)]` to `Model::run`; disassembly and
symbols confirm a separate call. B passed identical correctness checks. Its
paired comparisons with A were mostly near noise and did not reliably eliminate
small-control costs. Keeping that annotation has no established independent
benefit, so it was removed by restoring exact A sources. No SIMD attribution is
made from the disassembly.

B versus A (negative means B takes less time):

| Workload | Elapsed Δ | CPU Δ |
| --- | ---: | ---: |
| R02IMAG0.UHA | -3.9% | -3.0% |
| R02MED0.UHA | -2.0% | -0.9% |
| R02MED4.UHA | +0.7% | +0.8% |
| R02RAND2.UHA | +0.4% | +0.1% |
| R02RAND3.UHA | -0.8% | +0.4% |
| R02SOUN5.UHA | -1.7% | +0.8% |
| filt_fax_mz.uha | +0.2% | +0.4% |
| R02EXE1.UHA | -0.0% | +0.2% |
| R02EXE2.UHA | +0.4% | +0.4% |
| R02EXE3.UHA | -0.4% | -0.6% |
| run-continuing-mode0.uha | +1.7% | +0.8% |
| run-continuing-mode1.uha | -0.9% | +0.5% |
| run-continuing-mode2.uha | +0.1% | -0.0% |
| run-continuing-mode3.uha | +0.7% | +1.0% |
| run-continuing-mode4.uha | -2.6% | -2.0% |
| run-continuing-mode5.uha | +0.8% | -0.1% |

B confirmation versus task 2 (rejected; not the retained result):

| Workload | Task 2 ms | Candidate ms | Elapsed Δ | CPU Δ | RSS Δ KiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| R02IMAG0.UHA | 3.509 | 3.677 | +4.8% | +5.4% | +16 |
| R02MED0.UHA | 6.217 | 6.139 | -1.3% | +1.3% | +8 |
| R02MED4.UHA | 6.251 | 6.118 | -2.1% | -1.0% | +0 |
| R02RAND2.UHA | 4.438 | 4.453 | +0.3% | +2.5% | +0 |
| R02RAND3.UHA | 4.493 | 4.399 | -2.1% | +1.9% | +0 |
| R02SOUN5.UHA | 4.360 | 4.311 | -1.1% | -0.3% | +16 |
| filt_fax_mz.uha | 12.315 | 12.462 | +1.2% | +0.9% | +16 |
| R02EXE1.UHA | 38.683 | 38.506 | -0.5% | -0.1% | +16 |
| R02EXE2.UHA | 38.289 | 38.228 | -0.2% | -0.1% | +16 |
| R02EXE3.UHA | 38.713 | 39.149 | +1.1% | +1.0% | +24 |
| run-continuing-mode0.uha | 3.828 | 3.547 | -7.3% | -12.8% | +16 |
| run-continuing-mode1.uha | 3.847 | 3.585 | -6.8% | -11.4% | +16 |
| run-continuing-mode2.uha | 3.729 | 3.730 | +0.0% | -1.1% | +0 |
| run-continuing-mode3.uha | 3.674 | 3.709 | +1.0% | +0.9% | +0 |
| run-continuing-mode4.uha | 3.748 | 3.710 | -1.0% | -0.5% | +0 |
| run-continuing-mode5.uha | 3.754 | 3.447 | -8.2% | -11.4% | +16 |
| R02EXE0.UHA | 7.043 | 7.281 | +3.4% | +1.3% | +8 |
| R02ONE1.UHA | 3.537 | 3.702 | +4.7% | +1.6% | +0 |
| R02ONE2.UHA | 3.365 | 3.344 | -0.6% | +0.0% | +0 |
| R02ONE5.UHA | 3.421 | 3.423 | +0.1% | +0.2% | +16 |
| R02TEXT5.UHA | 4.361 | 4.404 | +1.0% | +0.6% | +16 |
| R02ZERO0.UHA | 3.445 | 3.508 | +1.8% | -0.5% | +16 |
| R02ZERO1.UHA | 3.445 | 3.436 | -0.3% | -1.4% | +0 |
| R02ZERO4.UHA | 3.392 | 3.487 | +2.8% | -1.0% | +16 |
| R02ZERO5.UHA | 3.534 | 3.452 | -2.3% | -0.5% | +16 |
| pw_m2.uha | 8.657 | 8.904 | +2.9% | +1.9% | +40 |


## Reproduction and final scope

Accepted A binary SHA-256: `cb3ef83d36dbcc475b7fea533eeb6098c571af674e3a0bd9c5423e07a7430526`.
Task-2 baseline SHA-256:
`6177d2ca4bc1e7081fa29099631a81e47dcfda6273e9b70b79a6c072ad0f181c`.
Rejected B SHA-256:
`3d77c59fb04e0718d97fb9bedbee12c810e1426d04c118d46cf19ddce3ddcd61`.
Newer C SHA-256:
`ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df`.
Frozen C SHA-256:
`12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000`.

From this performance worktree, the successful validation commands were:

```sh
CARGO_HOME="$PWD/../rust/build/cargo-home" CARGO_NET_OFFLINE=true cargo test --locked -p uharc-core --lib
CARGO_HOME="$PWD/../rust/build/cargo-home" CARGO_NET_OFFLINE=true cargo test --locked -p uharc-cli --test legacy_early_corpus
# The same two commands with --release also passed.
CARGO_HOME="$PWD/../rust/build/cargo-home" CARGO_NET_OFFLINE=true cargo fmt --all -- --check
CARGO_HOME="$PWD/../rust/build/cargo-home" CARGO_NET_OFFLINE=true cargo clippy --workspace --all-targets --locked -- -D warnings
python3 build/legacy-neon-03/verify-complete.py
```

`validate.py` and `run.py` preserve hash-bound completed checks and timing samples;
rerunning resumes rather than overwrites them. An independent fresh timing run
must use a new evidence directory with the recorded binary/input identities.
Use the exact source snapshot for the chosen trial when reproducing a build.
Do not rerun `setup-profile.py`, `derive-runs.py`, or the test-writing script over
an existing completed artifact directory. The isolated diagnostic workspace's
first build needed `--offline` instead of `--locked` to create its own lockfile;
the ordinary candidate builds and checks used `--locked` throughout.

Self-review checked threshold arithmetic, mode-1 stabilization, transformed-byte
ordering, wrapping, dictionary split bounds, terminal update counts, unchanged
reader/shared scalar behavior, test independence, reference path limitations,
alternating schedules and unfavorable controls. No actionable correctness finding
remains. The retained performance tradeoff and rejected outlining trial are
explicit decisions, not hidden gains.

All unrelated uncommitted work, Git index and HEAD are preserved. No commits,
staging, pushes or workflow edits were made. GitHub Actions were read back as
**disabled** at task start and completion. Only task 3 is marked complete; task 4
and later remain untouched. Existing UHA03 original-method-78/79 coverage stays
deferred. The whole modern-corpus and whole-workspace gates remain task 29.

