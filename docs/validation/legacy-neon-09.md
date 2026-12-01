# Legacy/NEON task 9 — cumulative probability updates

Date: 2026-11-27. Decision: **reject the tested update variants**.
Task 9 is complete. Tasks 10–28 remain pending.

Four-entry prefix chunks regress early-format workloads and produce no consistent
UHA04 LZP benefit. Eight-entry variable-row chunks improve some isolated kernels,
but their archive results are small, mixed or fail confirmation. Keep the accepted
production implementation and four new regression tests. No production gain is
claimed. The final CLI is byte-identical to task 8:
`ac2089d46add10f6aac36e198cb013038fe6495d09306c6f8057a403c094b402`,
1,418,576 bytes. No SIMD dependency, unsafe code, format change or new CPU
requirement is introduced. GitHub Actions remain disabled; this task is committed
separately, with no push or task-10 work.

## Baseline, hypothesis and generated code

Base `faa3380813586dda556e883806b417537d28ca00`, branch
`codex/legacy-neon-experiments`. Native Apple M3 Max, Rust 1.98.1 / LLVM 22.1.8,
ordinary thin LTO and one codegen unit; no native CPU flags or PGO.
The sandbox blocked a fresh CPU-brand sysctl query; the saved same-host task-8
environment supplies that hardware identity. Compiler and OS metadata are fresh.

An isolated diagnostic build verified 75 original trees and counted:

| Family | Archives | Literal/group adds | Variable cumulative updates | Prefixes touching 1–7 entries |
| --- | ---: | ---: | ---: | ---: |
| UHA02 | 24 | 8,433,912 | 447,095 | 34.08% |
| UHA03 | 36 | 3,305,118 | 32,341 | 47.47% |
| UHA04 LZP | 15 | 4,389,854 | — | 35.91% |

One in 128 calls is timed. Those times include instrumentation and do not
establish ordinary throughput or exact cycle attribution. Counts and length
buckets motivate the experiment. Most UHA03 variable updates (24,201) occur in
`single_text_m3.uha`; that fixture receives a separate confirmation below.

The ordinary baseline already uses eight-lane NEON for longer prefix updates
and four/eight-lane NEON for variable cumulative rows. Short literal prefixes
use scalar loops. This experiment evaluates different loop structure and vector
granularity, not a universally scalar-to-SIMD conversion. Search, arithmetic
coders, state layout, rescale algorithms and per-symbol rescale timing stay fixed.

| Probe | Mechanism | Observed result |
| --- | --- | --- |
| Masked prefix, range lanes | Add a masked increment across all 16 entries | Widened 64-bit comparisons; mostly slower |
| Masked prefix, u16 array lanes | Same update using fixed narrow lane constants | Mixed 32/16-bit comparisons; still slower at many lengths |
| Four-entry prefix chunks | Update complete groups of four, then the scalar tail | NEON `add.4h`; short-row wins but losses at 8/16 entries and mixed positions |
| Eight-entry variable chunks | Update the eligible suffix in groups of eight, then its tail | NEON `add.8h`; medium-row wins, short-tail regression and length-dependent results |

The first two forms remain isolated probes. Four-entry prefixes were integrated
sequentially in UHA02, UHA03 and UHA04 LZP. Variable-row chunks were then tested
separately in UHA02 and UHA03, with all prefix paths restored. A frozen temporary
method/import isolates the other decoder in each shared-model trial. There is
no combined production candidate, ISA dispatch, Fenwick rewrite or rescale change.

Actual caller assembly is saved, including the outlined UHA03
`Model::update_literal` and UHA04 `Lzp::update`. Candidate code contains packed
adds but also extra loop setup and tail paths; UHA02's prefix add becomes outlined.
Packed-instruction presence does not establish a speedup. Generic update windows
inside UHA03 `decode` are not mislabeled as its outlined literal-prefix update.

## Correctness and restoration

Four new tests passed the unchanged baseline in debug and release before
implementation. Three early-model tests cover all symbol positions, increments
including 64, unaligned starts, lengths and tails through 65 entries, untouched
guards, zero increments, floors 0/1/256 and threshold crossings. Expected models
are rebuilt from independent u32 frequencies. An overflow test preserves debug
panic/partial-state behavior and release wrapping. A fourth test covers every
LZP symbol, untouched neighboring rows and explicit u16 wrapping through 65535.
Existing frozen-model traces cover repeated rescaling, escapes, fallbacks and reset.

| Integration | Debug tests | Focused release tests | Independent original trees |
| --- | --- | --- | --- |
| Prefix / UHA02 | 235 workspace | 7 model + 8 arithmetic/state + 9 early integration | 219/219 |
| Prefix / UHA03 | 7 model + 8 arithmetic/state | Same 24 | 219/219 |
| Prefix / UHA04 LZP | 8 LZP | 8 LZP + 3 basic | 219/219 |
| Variable / UHA02 | 7 model + 8 arithmetic/state | Same 24 | 219/219 |
| Variable / UHA03 | 7 model + 8 arithmetic/state | Same 24 | 219/219 |

Each original-tree pass covers 48 UHA02, 68 UHA03 and 103 UHA04 archives.
Every candidate also passes formatting and all-target/all-feature workspace
Clippy with warnings denied. Existing early integration tests cover malformed
inputs, canaries, reset/reuse, concurrent jobs, passwords, paths, filters and progress.

After rejection, all production code and staging call sites are restored exactly.
The first restoration preserved old file timestamps, causing Cargo to reuse the
last candidate. The final hash guard caught this before publication. That attempt
and all its validation statuses are preserved and invalidated for restoration
claims. Restoring with fresh timestamps forces recompilation; all final checks
below are rerun, and the accepted CLI identity is required before reporting success.
The final full source manifest equals the initial baseline-with-new-tests
checkpoint. Fresh 15 debug/15 release model tests, formatting, Clippy and the
ordinary release build pass; the executable matches the accepted hash above.
The completion gate also passes all 54 core library tests in release mode.
The full 235-test debug result remains scoped to the UHA02 prefix candidate;
no fresh full-workspace replay is claimed for the byte-identical restored CLI.
Modern 731-case parity and non-ARM execution/compilation were not rerun.
Original UHA03 method-78/79 fixture acquisition remains deferred.

## Archive measurements and decisions

Each comparison has one excluded warmup per binary and eight alternating
measured pairs. Native child wall time, CPU time and peak RSS are saved; cleanup
and independent tree verification occur outside timing. Archive sizes and input
hashes are fixed and verified. No build, test or profiler overlaps timed batches.

| Integration | Primary comparisons | Repeats | Confirmation | Quarantined C attempts |
| --- | ---: | ---: | ---: | ---: |
| Prefix / UHA02 | 59 | 13 | — | 7 |
| Prefix / UHA03 | 89 | 18 | — | 1 |
| Prefix / UHA04 LZP | 73 | 18 | — | 0 |
| Variable / UHA02 | 59 | 11 | — | 7 |
| Variable / UHA03 | 89 | 13 | 8 | 1 |

Total: **450 valid comparisons, 7,200 measured processes and 900 excluded warmups**.
All independently verified output trees match. An additional 16 newer-C attempts
reproduce each fixture's documented UHA02 path-mapping error; they have no speed
ratios. Frozen C covers UHA04, its supported legacy version, as established in
[pre-merge acceptance](legacy-neon-29.md). Newer C remains pinned to upstream
`dde87c26501855069580ea44359b00519f9e4eaf`. Both C binaries and their identities
are preserved. All C timings and raw pairs are in the [structured evidence](legacy-neon-09.json).

Prefix/UHA02 repeats include executable costs of 1.93–2.89% wall time and an
image cost of 4.25% wall / 8.40% CPU. Prefix/UHA03 image repeats cost 5.27% and
9.24% wall. UHA04 LZP has no consistent win: the small archive changes from
−3.39% to +2.57%, while multimedia-on costs 3.13% on repeat. Favorable and
unfavorable control movement is retained and not attributed to the changed kernel.

Variable/UHA02 is mostly within 1–2% and image gains flip. Variable/UHA03 initially
improves its update-heavy text fixture, prompting a third run rather than an early
decision. Its wall/CPU changes are −2.95%/−1.83% initially, −5.73%/−6.14% on repeat,
then **−0.54%/+2.54% on confirmation**. Other apparent gains and costs also flip.
This does not establish a robust archive benefit, so the variable form is rejected.

Tables show elapsed-time change versus preceding Rust; positive means slower.
Every affected original is listed. CPU/RSS, confirmation cases and unchanged
store/RLE/LZ78/ALZ/PPM/other-version controls remain separately available in JSON.
There is no combined speedup average or multiplication of earlier task percentages.


### UHA02

| Original combined archive | Prefix primary Δ | Prefix repeat Δ | Variable primary Δ | Variable repeat Δ |
| --- | ---: | ---: | ---: | ---: |
| `R02EXE1.UHA` | +2.89% | +2.89% | -0.02% | -1.10% |
| `R02EXE2.UHA` | +2.84% | — | +0.61% | — |
| `R02EXE3.UHA` | +1.66% | +1.93% | -0.49% | — |
| `R02IMAG1.UHA` | +7.98% | -3.10% | +1.57% | -1.89% |
| `R02IMAG2.UHA` | +4.96% | +4.25% | -1.35% | +2.37% |
| `R02IMAG3.UHA` | -0.67% | +4.12% | -1.83% | +0.39% |
| `R02MED1.UHA` | +1.38% | — | -0.27% | — |
| `R02MED2.UHA` | +2.74% | -0.34% | -0.03% | — |
| `R02MED3.UHA` | +0.65% | — | -1.27% | -0.32% |
| `R02ONE1.UHA` | +1.44% | — | +3.48% | — |
| `R02ONE2.UHA` | -0.20% | — | +0.03% | — |
| `R02ONE3.UHA` | -6.13% | +1.55% | +1.81% | +1.96% |
| `R02RAND1.UHA` | +0.14% | — | -1.80% | — |
| `R02RAND2.UHA` | -0.23% | — | +0.24% | — |
| `R02RAND3.UHA` | -0.66% | — | +1.98% | +1.04% |
| `R02SOUN1.UHA` | +1.24% | +4.59% | -0.14% | -1.34% |
| `R02SOUN2.UHA` | -0.75% | — | -0.66% | — |
| `R02SOUN3.UHA` | +0.74% | — | +0.12% | — |
| `R02TEXT1.UHA` | +2.07% | +2.25% | -0.43% | -0.01% |
| `R02TEXT2.UHA` | +1.61% | — | -0.31% | — |
| `R02TEXT3.UHA` | +7.68% | +1.77% | +0.18% | — |
| `R02ZERO1.UHA` | +1.28% | — | -0.03% | — |
| `R02ZERO2.UHA` | -0.15% | — | -2.05% | — |
| `R02ZERO3.UHA` | +3.63% | — | +4.10% | +1.02% |

### UHA03

| Original combined archive | Prefix primary Δ | Prefix repeat Δ | Variable primary Δ | Variable repeat Δ |
| --- | ---: | ---: | ---: | ---: |
| `alz_mm_b24_wav.uha` | +3.46% | +1.97% | +1.18% | — |
| `alz_mm_c32_bmp.uha` | +2.81% | +5.27% | -0.72% | — |
| `alz_mm_c3_wav.uha` | +0.92% | — | +0.17% | — |
| `alz_mm_g16_bmp.uha` | +0.22% | — | -0.69% | — |
| `alz_mm_g8_bmp.uha` | +1.29% | — | +0.29% | — |
| `alz_mm_m16_wav.uha` | +1.86% | — | +0.23% | — |
| `alz_mm_m16b_wav.uha` | +1.93% | — | +3.12% | +1.80% |
| `alz_mm_m8_wav.uha` | +2.57% | -1.42% | +1.09% | — |
| `alz_mm_pic24_bmp.uha` | +0.86% | — | -1.05% | — |
| `alz_mm_pic8_bmp.uha` | -0.61% | — | -0.35% | — |
| `alz_mm_s8_wav.uha` | +4.62% | +1.94% | +0.36% | — |
| `alz_mm_small_wav.uha` | -0.05% | — | -2.00% | -3.82% |
| `alz_mm_snd_voc.uha` | -5.44% | +0.10% | +1.47% | — |
| `alz_mm_sound_wav.uha` | -0.26% | — | +1.80% | — |
| `alz_mm_st8_wav.uha` | +0.32% | — | -1.30% | -3.28% |
| `md1_m1.uha` | -1.91% | +0.86% | -2.05% | -1.26% |
| `pw_m2.uha` | -3.94% | +2.89% | +1.25% | -1.46% |
| `pwph_m2.uha` | +1.50% | +1.97% | +0.57% | — |
| `single_image_m1.uha` | -3.54% | +0.43% | +2.15% | +0.95% |
| `single_image_m2.uha` | +4.69% | +9.24% | -0.58% | — |
| `single_image_m3.uha` | -4.38% | -0.53% | -1.59% | +3.63% |
| `single_one_m1.uha` | -6.24% | -0.13% | +0.98% | — |
| `single_one_m2.uha` | +0.48% | — | +2.40% | -0.31% |
| `single_one_m3.uha` | +0.01% | — | +0.49% | — |
| `single_random_m1.uha` | +2.42% | +0.80% | +0.41% | — |
| `single_random_m2.uha` | +1.09% | — | -1.16% | — |
| `single_random_m3.uha` | -1.01% | — | +0.33% | — |
| `single_sound_m1.uha` | -0.26% | — | +0.18% | — |
| `single_sound_m2.uha` | +0.51% | — | +0.55% | — |
| `single_sound_m3.uha` | +1.03% | — | +2.22% | — |
| `single_text_m1.uha` | -2.40% | +1.26% | -2.16% | +0.35% |
| `single_text_m2.uha` | -0.37% | +3.02% | -0.63% | — |
| `single_text_m3.uha` | -1.94% | — | -2.95% | -5.73% |
| `single_zeros_m1.uha` | +2.33% | — | -1.05% | — |
| `single_zeros_m2.uha` | +4.70% | — | +3.38% | -0.27% |
| `single_zeros_m3.uha` | -4.60% | +2.14% | -2.63% | +0.48% |

### UHA04 LZP

| Original archive | Prefix primary wall Δ | Repeat wall Δ | Repeat CPU Δ |
| --- | ---: | ---: | ---: |
| `filt_exe_mz.uha` | +0.04% | +1.24% | +1.24% |
| `filt_fax_mz.uha` | -0.37% | +0.79% | +1.07% |
| `filt_media_mz.uha` | +1.44% | +1.21% | +1.09% |
| `full_mz_mmoff.uha` | +0.84% | -4.54% | -4.61% |
| `full_mz_mmon.uha` | +1.64% | +3.13% | +3.14% |
| `lzp_md1.uha` | +3.15% | -0.20% | +0.97% |
| `lzp_md32m.uha` | +1.02% | +1.41% | +1.79% |
| `lzp_small.uha` | -3.39% | +2.57% | +2.87% |
| `lzp_small_md1.uha` | +3.09% | -0.98% | -1.71% |
| `single_image_mz.uha` | +1.67% | +2.97% | +1.84% |
| `single_one_mz.uha` | +0.23% | +2.15% | +1.05% |
| `single_random_mz.uha` | +0.17% | -0.24% | -0.70% |
| `single_sound_mz.uha` | -0.94% | +2.76% | +3.85% |
| `single_text_mz.uha` | +4.30% | -0.96% | -0.75% |
| `single_zeros_mz.uha` | -0.45% | -1.14% | -1.27% |

RSS median differences versus preceding Rust span -64 to +32 KiB. No allocation or memory improvement is claimed. CLI sizes by isolated candidate: 02: 1,418,704 bytes, 03: 1,418,576 bytes, 04: 1,418,576 bytes, 02s: 1,418,688 bytes, 03s: 1,418,688 bytes.

## Kernel evidence and continuation checkpoints

Three standalone programs each compare 17 prefix cases (all 16 boundaries plus
varying positions) and 12 variable-row cases. Both functions are outlined equally.
Each has eight measured pairs plus one warmup pair, with 1,000,003 updates per batch.
Across programs: **1,392 measured batches and 174 warmups**. All 1,566 checksums
were independently recomputed. Before timing, scalar u32 arithmetic validates
all group positions, offsets, lengths/tails and wrap boundaries with guard regions.
These probes isolate wrapping additions without codec rescaling; real model
tests separately verify checked arithmetic and rescale timing.

Medium variable-row kernels repeatedly improve about 20–55% in selected cases,
while three-entry tails cost about 11–14%. An initial ~31% long-row loss does not
repeat; it is preserved, not treated as decisive. That review prompted the separate
variable-row archive trials. Archive evidence controls the final rejection.
This result applies to the measured safe forms on this compiler and host, not
every possible SIMD implementation or other architecture.

`build/legacy-neon-09/` preserves the initial full source snapshot, five separate
implementation/binary/validation checkpoints, profiling clone, kernels and
assembly, every timing sample and log, decisions, restoration checks and final
source checkpoint. `RESUME.md` and `COMMITTED.md` identify the continuation point.
The JSON embeds experimental sources and runners. No rejected code needs to be
reconstructed. All earlier task artifacts remain intact.

Use the cached absolute offline Cargo home recorded in the environment. Restore
the matching saved source snapshot in an isolated checkout before replaying a
candidate; runners reject a source-manifest mismatch. Representative commands:

```sh
cargo test --locked -p uharc-core --lib decoders::legacy_probability::tests::
cargo test --release --locked -p uharc-core --lib decoders::legacy04::lzp::tests::
cargo test --release --locked -p uharc-cli --test legacy_early_corpus
cargo test --workspace --all-features --locked
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --all-features --locked -- -D warnings
cargo build --release --locked -p uharc-cli
python3 build/legacy-neon-09/validate-stage.py 03s
python3 build/legacy-neon-09/benchmark.py 03s confirm
```

Author self-review checked lane bounds, untouched entries, overflow/partial-state
semantics, rescale timing, frozen caller isolation, actual generated code, source
bindings, independent trees, reference limitations, all repeats and complete
restoration. No unresolved finding; this is not an independent review. Task 10
remains untouched and GitHub Actions were freshly verified disabled.
