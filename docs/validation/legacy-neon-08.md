# Legacy/NEON task 8 — UHA02/UHA03 literal search

Date: 2026-11-27. Decision: **reject both search variants in both decoders**.
Task 8 is complete as an evidence-backed rejection. Tasks 9–28 remain pending.

The full parallel search substantially regresses both legacy combined families.
A smaller group-only version improves eight of twelve isolated kernel cases but
still slows representative archive extraction by about **5–22% on repeat**.
The accepted production implementation is restored. Two independent interval
tests, the frozen search oracle and all positive/negative experimental evidence
are retained.

The final CLI is byte-identical to task 7's accepted executable:
`ac2089d46add10f6aac36e198cb013038fe6495d09306c6f8057a403c094b402`,
1,418,576 bytes. No production speedup is claimed. Arithmetic coders, model
updates/rescaling, data layout, compression output, safety policy and dependencies
remain unchanged. The architecture discussion preceding this task was informational
and did not change its scope.

## Hypothesis, candidates and generated code

Base `571c5735ffa8355d0805e63a1daa3c633e79f7e0`, branch
`codex/legacy-neon-experiments`. Native Apple M3 Max, aarch64-apple-darwin,
Rust 1.98.1 / LLVM 22.1.8; ordinary thin LTO and one codegen unit, no native
CPU flags, PGO, nightly, custom unsafe code or SIMD dependency.

Unlike task 7, this model starts with a reverse linear scan over group suffixes.
Exclusion removes symbols 0–127. The hypothesis was that parallel group and
within-group comparisons would reduce branch/search cost. A separate baseline
profile records 3,901,094 interval calls in 24 UHA02 combined archives and
2,772,089 calls in 36 UHA03 combined archives. One in 128 calls is timed; sampled
durations include instrumentation and are not ordinary throughput evidence.

| Version | Search mechanism | Observed native code |
| --- | --- | --- |
| Accepted baseline | Reverse group scan, then an early-exit 16-symbol walk | Scalar selection loops in the actual callers |
| A: full search | Compare 16 suffixes; construct 16 prefix sums; compare all symbol intervals | NEON group/final comparisons, but scalar prefix additions and extra temporary loads/stores |
| B: group only | Compare the allowed 8 or 16 suffixes; retain the original symbol walk | Compact `cmhi.8h`, `sub.8h`, `addv.8h` reduction in the actual callers |

The baseline selection windows start at `0x10008d250` in UHA02 and
`0x100096150` in UHA03. Both use descending halfword loads and scalar branches
for group selection, then scalar subtract/compare loops for symbol selection.
Other saved windows contain already-vectorized summary rebuilding; those are
not the selection loop being compared here.

A first group-only spelling used iterator `count()`, which LLVM widened into
64-bit reduction lanes. Its untimed source, binary and assembly remain preserved.
The measured B uses a bounded u16 count (at most 16), avoiding that widening.
No actual vector prefix scan is claimed for A. The scalar symbol walk in B is
intentional. Array reductions and instruction presence alone do not establish a
codec speedup; both candidates were measured in their real decoder callers.

Each candidate was integrated **first into UHA02 alone, then into UHA03 alone**.
A temporary exact baseline method served the other caller. Every source/binary
pair has its own checkpoint. Staging methods and changed call sites are removed
from the final tree. No combined candidate or untested per-input dispatch is kept.

## Correctness and final restoration

Two new tests first passed the unchanged baseline in debug and release, then
each candidate. They enumerate every valid point using independent descending
intervals and compare the frozen baseline search, including first/last symbols,
group edges, zero groups/plateaus, empty alphabets, lower-half exclusion, counts
up to 65535, real repeated updates, threshold-triggered rescaling and repeated
halving. Invalid points include the total, total+1, 65535, 65536 and u32::MAX.
The tests also verify the model is unchanged by lookup. Four shared-model tests
include the two existing update/rescale tests.

| Candidate build | Debug validation | Release validation | Independent original trees |
| --- | --- | --- | --- |
| A / UHA02 only | 4 model + 8 arithmetic/state tests | 4 model + 8 arithmetic + 9 early-format integration tests | 219/219 |
| A / UHA03 only | 231 workspace tests | Same 21 focused tests | 219/219 |
| B / UHA02 only | 4 model + 8 arithmetic/state tests | Same 21 focused tests | 219/219 |
| B / UHA03 only | 4 model + 8 arithmetic/state tests | Same 21 focused tests | 219/219 |

Each 219-tree pass covers 48 UHA02, 68 UHA03 and 103 UHA04 originals. The early
integration suite additionally checks list/test/extract, malformed inputs,
canaries, reset/reuse, concurrency, passwords, progress and filters. Formatting
and all-target/all-feature workspace Clippy with warnings denied pass.

The full debug suite for A/UHA03 passed before the formatter changed two staged
call-site line wraps. Saved source manifests and exact non-whitespace equality
prove that narrow difference. Focused releases and all subsequent checks ran
again on the formatted source; the lengthy debug corpus was not repeated for
whitespace. The failed format checks and benchmark-runner correction are retained.

After rejecting all four integrations, the original production model and both
call-site files were restored exactly. Fresh four debug/four release model tests,
formatting and Clippy pass, and release reproduces the accepted CLI hash above.
The final source manifest also matches the initial baseline-with-new-tests
manifest. Full candidate-suite results retain their original scope; no fresh
full-suite replay is claimed for the byte-identical restored executable.
Modern 731-case parity and non-ARM native execution were not rerun. Original
UHA03 methods 78/79 remain deferred, with no claim of complete format coverage.

## Ordinary archive comparisons

Every comparison has one excluded warmup per binary and eight alternating
measured pairs. Native child wall/CPU time and peak RSS are measured. Destination
cleanup and independent tree hashing occur outside timing. Builds, tests,
profilers and disassembly do not overlap measured batches. Archive bytes and
input hashes remain fixed and are checked on every extraction.

| Integration | Primary valid comparisons | Repeated Rust comparisons | Quarantined C attempts |
| --- | ---: | ---: | ---: |
| A / UHA02 | 59 | 13 | 7 |
| A / UHA03 | 89 | 8 | 1 |
| B / UHA02 | 59 | 10 | 7 |
| B / UHA03 | 89 | 12 | 1 |

Total: **339 comparisons, 5,424 measured processes and 678 excluded warmups**,
all with verified independent output trees. An additional 16 newer-C attempts
fail documented UHA02 path mapping and have no speed ratios. The runner initially
expected that limitation only for EXE fixtures; MEDIA reproduced the same issue.
It now quarantines only exact matches to each fixture's documented erroneous C
tree, and rejects every other failure. Completed pairs were resumed, not discarded.

Primary sets include every affected combined archive plus store/RLE/LZ78,
unmodified early-family and UHA04 ALZ/LZP controls. Newer C is compared wherever
its tree verifies; frozen C covers the two UHA04 controls. As recorded in
[pre-merge acceptance](legacy-neon-29.md), frozen C supports UHA04 only among
these legacy versions. Both pinned C binaries and their full identities remain
preserved; newer C stays at upstream `dde87c26501855069580ea44359b00519f9e4eaf`.

Tables below show wall-time change versus preceding Rust; positive means slower.
All individual CPU times, RSS, C comparisons, repetitions, input identities and
raw pairs are in the [structured evidence](legacy-neon-08.json). No combined
average or multiplication of earlier task percentages is used.


### UHA02

| Original combined archive | A primary wall Δ | B primary wall Δ | B repeat wall Δ | B repeat CPU Δ |
| --- | ---: | ---: | ---: | ---: |
| `R02EXE1.UHA` | +26.89% | +6.64% | +4.57% | +5.92% |
| `R02EXE2.UHA` | +28.07% | +6.87% | — | — |
| `R02EXE3.UHA` | +26.33% | +6.43% | +5.66% | +6.16% |
| `R02IMAG1.UHA` | +46.16% | +13.94% | — | — |
| `R02IMAG2.UHA` | +47.18% | +14.27% | +18.30% | +22.70% |
| `R02IMAG3.UHA` | +38.79% | +17.02% | — | — |
| `R02MED1.UHA` | +41.79% | +12.21% | — | — |
| `R02MED2.UHA` | +46.88% | +17.45% | +13.30% | +14.73% |
| `R02MED3.UHA` | +39.07% | +11.02% | — | — |
| `R02ONE1.UHA` | -1.87% | +1.95% | — | — |
| `R02ONE2.UHA` | +1.45% | -5.71% | +3.37% | +3.09% |
| `R02ONE3.UHA` | +11.48% | -0.05% | — | — |
| `R02RAND1.UHA` | +3.35% | +1.31% | — | — |
| `R02RAND2.UHA` | +0.29% | -1.23% | — | — |
| `R02RAND3.UHA` | -1.13% | +1.10% | — | — |
| `R02SOUN1.UHA` | +33.50% | +13.46% | +11.02% | +12.54% |
| `R02SOUN2.UHA` | +34.93% | +9.15% | — | — |
| `R02SOUN3.UHA` | +36.49% | +11.50% | — | — |
| `R02TEXT1.UHA` | +26.24% | +5.56% | +5.42% | +8.52% |
| `R02TEXT2.UHA` | -0.91% | -0.29% | — | — |
| `R02TEXT3.UHA` | -2.18% | -0.42% | — | — |
| `R02ZERO1.UHA` | +6.82% | -8.71% | -4.08% | -1.13% |
| `R02ZERO2.UHA` | -1.51% | -5.06% | — | — |
| `R02ZERO3.UHA` | -5.84% | -1.40% | — | — |

### UHA03

| Original combined archive | A primary wall Δ | B primary wall Δ | B repeat wall Δ | B repeat CPU Δ |
| --- | ---: | ---: | ---: | ---: |
| `alz_mm_b24_wav.uha` | +10.27% | +0.97% | — | — |
| `alz_mm_c32_bmp.uha` | +40.20% | +11.64% | +15.97% | +20.48% |
| `alz_mm_c3_wav.uha` | -2.42% | +5.62% | +1.63% | -0.21% |
| `alz_mm_g16_bmp.uha` | +25.10% | +15.20% | — | — |
| `alz_mm_g8_bmp.uha` | +23.47% | +5.45% | — | — |
| `alz_mm_m16_wav.uha` | +18.58% | +10.51% | — | — |
| `alz_mm_m16b_wav.uha` | +21.54% | +6.26% | — | — |
| `alz_mm_m8_wav.uha` | +17.09% | +5.29% | — | — |
| `alz_mm_pic24_bmp.uha` | +42.55% | +12.13% | — | — |
| `alz_mm_pic8_bmp.uha` | +0.90% | -2.61% | — | — |
| `alz_mm_s8_wav.uha` | +19.04% | +4.56% | — | — |
| `alz_mm_small_wav.uha` | -4.70% | +4.67% | — | — |
| `alz_mm_snd_voc.uha` | +14.53% | +1.63% | — | — |
| `alz_mm_sound_wav.uha` | +28.58% | +11.76% | +12.51% | +14.53% |
| `alz_mm_st8_wav.uha` | +22.80% | +1.99% | — | — |
| `md1_m1.uha` | +66.88% | +20.50% | +18.71% | +22.81% |
| `pw_m2.uha` | +66.47% | +17.63% | +16.91% | +20.56% |
| `pwph_m2.uha` | +71.04% | +19.45% | +16.40% | +22.59% |
| `single_image_m1.uha` | +37.94% | +15.75% | — | — |
| `single_image_m2.uha` | +48.20% | +15.51% | +19.67% | +25.81% |
| `single_image_m3.uha` | +48.37% | +19.42% | +20.49% | +22.56% |
| `single_one_m1.uha` | +4.70% | +3.38% | — | — |
| `single_one_m2.uha` | +5.45% | -2.79% | — | — |
| `single_one_m3.uha` | -3.47% | +9.32% | -2.37% | -1.36% |
| `single_random_m1.uha` | -2.22% | +5.66% | — | — |
| `single_random_m2.uha` | +3.81% | +2.48% | — | — |
| `single_random_m3.uha` | -1.09% | -2.49% | — | — |
| `single_sound_m1.uha` | +38.26% | +11.36% | — | — |
| `single_sound_m2.uha` | +35.50% | +14.28% | +7.53% | +10.85% |
| `single_sound_m3.uha` | +33.29% | +9.78% | — | — |
| `single_text_m1.uha` | +64.56% | +18.46% | — | — |
| `single_text_m2.uha` | +72.44% | +20.44% | +21.51% | +23.81% |
| `single_text_m3.uha` | -1.59% | -0.76% | — | — |
| `single_zeros_m1.uha` | -2.56% | +1.84% | -3.89% | -1.91% |
| `single_zeros_m2.uha` | -0.71% | +3.13% | — | — |
| `single_zeros_m3.uha` | +0.31% | +4.49% | — | — |

The large regressions reproduce in elapsed and CPU time. Small/tiny apparent
wins do not justify retention: B/UHA02's one-byte case moves from −5.71% to
+3.37% wall, and B/UHA03's one-byte case moves from +9.32% to −2.37%.
The unchanged UHA04 LZP control is about 3% faster with A/UHA02 across two runs,
but approximately neutral in B/UHA02's repeat. Such control movement is recorded
separately and does not establish a benefit in the modified search.

RSS median differences versus preceding Rust span -56 to
+48 KiB across comparisons. All four candidate CLI files and the
baseline are 1,418,576 bytes, with distinct candidate hashes. No heap allocation
is introduced by the searches and no RSS/file-size improvement is claimed.

## Kernel evidence and limits

Both measured variants use identical fixed models: uniform, first-symbol skew,
last-symbol skew, middle-symbol skew, varied dense and sparse rows, each with
and without lower-half exclusion. Every valid point and representative invalid
point is checked against independent linear intervals before timing. Both
functions are outlined equally. Each case has eight measured pairs plus one
excluded warmup pair, with 262,144 calls per batch.

Across A and B: **384 measured batches and 48 warmup batches**. All 432
checksums were also recomputed independently from the saved input models.
A loses all 12 cases; B wins 8 and loses 4. The untimed wide-count precursor is
not included in those counts. Illustrative batch medians below use no exclusion;
each cell gives that run's preceding / candidate nanoseconds per call.

| Model | A ns/call | B ns/call |
| --- | ---: | ---: |
| Uniform | 8.18 / 22.20 | 9.75 / 7.95 |
| First-symbol skew | 5.92 / 13.29 | 6.44 / 2.62 |
| Last-symbol skew | 6.57 / 13.77 | 5.97 / 8.67 |
| Middle-symbol skew | 3.71 / 13.57 | 3.58 / 2.49 |
| Varied dense | 7.80 / 20.04 | 7.15 / 6.89 |
| Sparse | 7.60 / 17.63 | 8.11 / 7.73 |

Actual adaptive decoder workloads do not reproduce B's kernel advantage. The
generated code shows added comparison/reduction work; A also computes prefix
values beyond the scalar walk's stopping point. Exact cycle attribution is not
inferred from instruction counts. This rejects these measured safe forms on
this host; it does not rule out every SIMD implementation or other architectures.

## Checkpoints, reproduction and review

`build/legacy-neon-08/` preserves the initial full archive, each implementation
snapshot, source-bound validation statuses, four ordinary candidate executables,
baseline/C binaries, isolated profile and kernel sources, disassembly, every
comparison checkpoint, formatting-equivalence proof, rejected harness spelling,
rejection checkpoint and final restoration checks. `RESUME.md` and the separate
post-commit record identify the continuation point. The JSON embeds experimental
sources, actual caller assembly and runners; no rejected code must be reconstructed.

Use the cached absolute Cargo home recorded in the environment with offline
dependencies. Historical runners deliberately reject a mismatched current source
manifest. Restore the relevant saved snapshot in an isolated checkout before
replaying a candidate; the final production tree is the accepted baseline.

```sh
cargo test -p uharc-core --lib decoders::legacy_probability::tests::
cargo test --release -p uharc-core --lib decoders::legacy_probability::tests::
cargo test --release -p uharc-core --lib decoders::legacy02::model::tests::
cargo test --release -p uharc-cli --test legacy_early_corpus
cargo test --workspace --all-features --locked
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --all-features --locked -- -D warnings
cargo build --release --locked -p uharc-cli
python3 build/legacy-neon-08/benchmark.py 02b
python3 build/legacy-neon-08/benchmark.py 03b repeat
```

Author self-review checked descending intervals, lower-half exclusion, cast and
sum bounds, zero groups, invalid points, immutable lookup state, unchanged coder
and update paths, sequential caller integration, actual assembly, independent
trees, quarantined C failures and complete restoration. No unresolved finding;
this is not an independent review. GitHub Actions remain disabled. Commit this
task separately per the user's instruction; no push or task-9 work is included.
