# Legacy/NEON task 7 — UHA04 LZP search experiment

Date: 2026-11-27. Decision: **reject the parallel search**. Retain two regression
tests and the evidence; restore the accepted production decoder. Task 7 is
complete as an evidence-backed rejection. Tasks 8–28 remain pending.

The integrated candidate repeatedly increases extraction time for small-dictionary
LZP archives by about **5–11%** and text by **6–9%**. Its safe source formulation
only partially vectorizes. Two isolated layout revisions vectorize group
comparisons but still produce scalar prefix scans and slower kernel results.
These results do not establish that all possible NEON implementations would lose;
they provide no reason to retain these candidates or add a SIMD dependency.

The final release CLI is byte-identical to accepted task 6 (and task 5):
`ac2089d46add10f6aac36e198cb013038fe6495d09306c6f8057a403c094b402`,
1,418,576 bytes. No production throughput gain is claimed. The two new tests are
the only changes under `crates/` or `tools/`; dependencies, safety policy,
arithmetic updates, archive formats and CLI behavior remain unchanged.

## Method and generated code

Base: `cd325ba29c0f133ed6b09146d8b78372b76eeb92`, branch
`codex/legacy-neon-experiments`. Apple M3 Max, native aarch64-apple-darwin,
Rust 1.98.1 / LLVM 22.1.8, ordinary thin LTO and one codegen unit. No native
CPU flags, PGO, nightly, unsafe code or new SIMD dependency. Task 6's stable
std::simd limitation remains applicable; no explicit SIMD candidate was selected.

The hypothesis was that comparing all 16 group suffixes, then scanning and
comparing 16 symbol counts in parallel, would reduce dependent search branches.
Descending intervals, excluded mass, fallback/escape selection and range removal
stay exact. Counts and cumulative-model updates are unchanged. The preceding
implementation uses four group decisions and a bounded symbol walk.

A separate baseline diagnostic build observes **3,295,080 primary searches**
across all 15 original UHA04 LZP archives, with one timed sample per 128 calls
(25,751 samples). It includes range removal and timing overhead; these diagnostic
durations are not ordinary throughput measurements. Its source and binary stay
separate from the four ordinary executables used for archive comparisons.

| Variant | Assembly observation | Disposition |
| --- | --- | --- |
| Accepted search | Scalar group decisions and within-group walk | Retained production implementation |
| A: integrated fixed-array prefix stages | Scalar group search and prefix work; `cmhi.4s` and packed reductions for final comparisons | Full codec validation and archive measurements; rejected |
| B: boolean masks, bulk row load, looped prefix stages | NEON group comparison/masks; scalar prefix loop | Isolated kernel only; rejected |
| C: four independent lane scans and carry propagation | NEON group comparisons; compiler reassociates prefix work into scalar additions | Isolated kernel only; rejected |

The actual ordinary candidate CLI was inspected, not just the standalone probe.
Its LZP symbol stack frame grows from 656 to 832 bytes; no heap allocation is
added. Whole-function NEON counts include unrelated fallback reductions and do
not prove the prefix scan vectorized. Complete selected assembly, all three
safe candidate sources and the integrated patch are embedded in the
[structured evidence](legacy-neon-07.json).

## Correctness and retained tests

Two new full-symbol tests first passed against the unchanged baseline and then
the candidate in debug and release. They enumerate every valid point in dense,
sparse, singleton, empty/fallback and rescaled rows across literal and length
contexts, including group edges, zero plateaus and exclusions at 0/15/16/127/
128/240/255. Independent descending intervals determine the expected symbol;
the task-4 frozen decoder also checks model state, reader position and future
uniform reads. Invalid points at the coder total and maximum code preserve
errors and future reader behavior. Existing tests cover updates, rescaling,
dictionary wrap, solid members, reuse, truncation and partial output/state.

The integrated candidate passed **229 debug workspace tests**, seven focused
release LZP tests, three release basic UHA04 tests, formatting and workspace
all-target/all-feature Clippy with warnings denied. All **219 original archive
trees** verify independently: 48 UHA02, 68 UHA03 and 103 UHA04. Every timed
extraction also verifies its complete expected tree outside child timing.

After rejection, only the production LZP source was restored. Fresh seven debug
and seven release LZP tests, formatting and Clippy pass, and an ordinary release
rebuild reproduces the accepted CLI hash above. The full workspace/corpus run
describes the rejected candidate; it was not replayed against an identical
restored executable. The 731 modern cases and non-ARM execution were not rerun.
No broader format/platform coverage is claimed.

## Archive measurements

Primary: all 15 LZP archives, eight other UHA04 controls and two early-format
controls. Compare preceding Rust, frozen C and newer C for UHA04; preceding
Rust and newer C for the two early controls: **73 comparisons**. Repeat all
15 LZP cases plus the PPM and random-store controls against preceding Rust:
**17 comparisons**. Each comparison has an excluded warmup per binary and eight
alternating measured pairs: **1,440 measured processes and 180 warmups**.
Builds, tests and profiling finish before timing. Native child wall/CPU time and
peak RSS are measured; destination cleanup, tree hashing and verification are
outside timing. All input archive sizes and hashes are unchanged and preserved.

Percentages below are candidate time relative to preceding Rust: positive is
slower. Separate runs are preserved, not pooled into a campaign speedup.

| Original LZP archive | Primary wall Δ | Repeat wall Δ | Primary CPU Δ | Repeat CPU Δ |
| --- | ---: | ---: | ---: | ---: |
| `filt_exe_mz.uha` | -0.66% | +5.99% | -0.27% | +5.02% |
| `filt_fax_mz.uha` | +3.51% | +5.78% | +3.82% | +6.24% |
| `filt_media_mz.uha` | +0.75% | +3.17% | +0.97% | +3.16% |
| `full_mz_mmoff.uha` | +1.56% | -0.67% | +1.80% | -0.59% |
| `full_mz_mmon.uha` | +2.80% | +2.39% | +2.42% | +2.70% |
| `lzp_md1.uha` | +8.81% | +10.56% | +9.69% | +11.83% |
| `lzp_md32m.uha` | +2.56% | +4.70% | +2.76% | +4.25% |
| `lzp_small.uha` | +1.11% | -1.17% | +1.01% | -0.65% |
| `lzp_small_md1.uha` | +5.99% | +4.98% | +5.92% | +5.68% |
| `single_image_mz.uha` | +0.36% | +2.28% | -2.04% | +0.83% |
| `single_one_mz.uha` | +1.68% | +0.17% | +1.05% | -0.07% |
| `single_random_mz.uha` | +0.02% | +0.54% | -0.18% | +0.54% |
| `single_sound_mz.uha` | +1.68% | +2.17% | +1.80% | +2.79% |
| `single_text_mz.uha` | +5.77% | +8.90% | +10.87% | +12.10% |
| `single_zeros_mz.uha` | +0.97% | +1.34% | +1.39% | +0.51% |

Tiny/near-zero differences are not gains. The unchanged PPM control's initial
−5.41% wall result shrinks to −0.95% on repeat; the random-store control changes
from +4.32% to +0.58%. Such movement does not establish a search improvement.
RSS median differences versus preceding Rust range from −8 KiB to +248 KiB;
the largest difference is the repeated fax case. Both CLI files are 1,418,576
bytes, with distinct hashes. No memory or size improvement is claimed.

The candidate's wall-time deltas against both pinned C references are retained
below for every affected archive. These describe the **rejected candidate**.
The complete 73 rows include all controls, CPU times, RSS, hashes and raw pairs.

| Original LZP archive | Versus frozen C | Versus newer C |
| --- | ---: | ---: |
| `filt_exe_mz.uha` | -14.88% | -6.01% |
| `filt_fax_mz.uha` | +1.35% | +18.98% |
| `filt_media_mz.uha` | -17.91% | -10.66% |
| `full_mz_mmoff.uha` | -14.72% | -7.28% |
| `full_mz_mmon.uha` | -13.72% | -4.39% |
| `lzp_md1.uha` | +3.28% | +27.96% |
| `lzp_md32m.uha` | -8.51% | +7.46% |
| `lzp_small.uha` | +15.21% | +44.77% |
| `lzp_small_md1.uha` | +14.64% | +39.67% |
| `single_image_mz.uha` | +1.95% | +12.66% |
| `single_one_mz.uha` | -1.16% | +14.83% |
| `single_random_mz.uha` | -24.87% | -22.42% |
| `single_sound_mz.uha` | -3.48% | +19.56% |
| `single_text_mz.uha` | +4.00% | +25.95% |
| `single_zeros_mz.uha` | +0.96% | +9.01% |

Frozen C SHA-256 begins `12e9b242`; newer C begins `ae4c54e3` and is pinned to
upstream `dde87c26501855069580ea44359b00519f9e4eaf`. Full binary identities and
sizes are in the JSON. Both pass the selected independent output checks.

## Isolated kernels

Each variant has 12 cases: singleton, sparse, uniform-dense and varied-dense
rows, each with no exclusion, exclusion 0 or exclusion 127. Every valid point is
checked against independent descending intervals before timing. Each case has
one excluded warmup pair and eight alternating measured pairs of 262,144 calls;
both functions have the same outlined boundary. Across three variants, this is
576 measured batches and 72 warmup batches. Pair checksums agree.

A is slower in 11 of 12 cases; its one sparse/excluded win does not survive as
an archive benefit. B and C are slower in all 12 cases. Representative no-exclusion
values below are per-call batch medians, not independent nanosecond observations.
Each cell shows that run's preceding-search / candidate values; runs are separate.

| Row | A ns/call | B ns/call | C ns/call |
| --- | ---: | ---: | ---: |
| Singleton | 3.32 / 16.48 | 2.44 / 45.82 | 2.79 / 22.57 |
| Sparse | 7.33 / 11.30 | 7.59 / 45.89 | 7.26 / 18.56 |
| Uniform dense | 4.74 / 11.17 | 4.60 / 45.33 | 4.69 / 19.16 |
| Varied dense | 5.23 / 11.88 | 5.40 / 44.34 | 5.20 / 19.55 |

B and C were rejected at the isolated-kernel gate and never integrated into
the decoder; the 219-tree and coder-state claims apply to A. This experiment
did not achieve a vector prefix scan on the pinned compiler. The rejection is
specific to these safe forms and this host, not a general SIMD impossibility.

## Reproduction, checkpoints and review

Raw artifacts remain under `build/legacy-neon-07/`: initial full snapshot,
implementation source/diff, baseline and candidate checks, ordinary binaries,
isolated profiler and kernel sources, disassembly, validation checkpoint before
timing, each benchmark pair, rejection checkpoint and final restoration checks.
`RESUME.md` records the decision and exact resume point. The JSON embeds scripts
and experimental source so a fresh chat need not reconstruct rejected work.
The cached absolute Cargo home is recorded with the environment; dependencies
were used offline. To replay historical candidates, use their saved source and
binary identities, not the final accepted tree. The runner intentionally rejects
a source-manifest mismatch instead of mixing revisions.

```sh
cargo test --workspace --all-features --locked
cargo test -p uharc-core --lib decoders::legacy04::lzp::tests::
cargo test --release -p uharc-core --lib decoders::legacy04::lzp::tests::
cargo test --release -p uharc-core --test legacy04_basic
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --all-features --locked -- -D warnings
cargo build --release --locked -p uharc-cli
python3 build/legacy-neon-07/benchmark.py
python3 build/legacy-neon-07/benchmark.py repeat
```

Author self-review checked descending intervals, exclusion/fallback behavior,
arithmetic bounds, model preservation, error/coder equivalence, actual caller
assembly, source-bound checks and measurement ordering. No unresolved finding;
this is not an independent review. GitHub Actions remain disabled. Commit this
completed task per the user's instruction; no push or task-8 work is included.
