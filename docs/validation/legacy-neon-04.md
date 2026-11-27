# Legacy/NEON task 4 — UHA04 LZP smaller probability tables

Date: 2026-11-26. Decision: **retain**. Only task 4 is complete in this request.

The 330-row summary table shrinks from 168,960 to 10,560 bytes: **158,400 bytes
(154.7 KiB) less table storage**, with all 256 per-symbol counts per row retained.
Twelve of the fifteen original LZP workloads use **3.4–10.5% less extraction elapsed
time**; the random-data control shows -2.5%.
Image and zero-filled controls are near -1.1% and remain provisional. The nine
other-codec controls range from -1.9% to +1.9%; no broad gain is attributed to them.
LZP CPU changes track the substantial elapsed gains. No throughput percentage is
substituted for lower elapsed time, and no earlier task percentage is added.

Observed peak RSS falls **144–336 KiB** across the LZP cases. This is measured
process RSS, distinct from the exact 154.7-KiB table-storage reduction. The larger
RSS differences on two cases are not claimed to equal a single table allocation.
The isolated reused-model reset batch takes **1.349 → 0.762 μs/reset**
(**43.5% less time**). It does not replace the archive-level results.

## Implementation and invariants

Only production file `crates/uharc-core/src/decoders/legacy04/lzp.rs` changed.
Each row has sixteen suffix totals at symbol-group boundaries in place of the
256-entry cumulative tree; element zero remains the complete row total. Updates
add to the affected suffixes with the original u16 wrapping. Rescaling retains
`wrapping_add(1) >> 1` for every count and rebuilds suffixes with wrapping sums.
Fallback rows 328/329 still begin with count eight for every symbol. Primary rows
remain zero-filled, escape counts and decision seeds remain unchanged.

Symbol lookup uses four comparisons to locate a 16-symbol group, followed by a
bounded scan of that group's counts. It retains descending wire symbol order,
excludes the selected dictionary symbol from both group and individual intervals,
and skips zero-frequency plateaus. The escape/novel fallback branch remains
unchanged. Dictionary handling, file clocks/reset triggers, filters, errors,
progress, public APIs and the core `forbid(unsafe_code)` policy are preserved.
The reservation order and allocation-error variant remain unchanged while the
summary row payload is smaller.

UHA02/03's positive-count helper is not reused: UHA04 has zero-frequency contexts
and its own exclusion semantics. Modern models and all encoders are untouched;
there is no opposite encoding direction affected by this decoder-only layout.
No explicit SIMD dependency, intrinsics or unsafe code were added, and no NEON
performance attribution is made. Later vector tasks should start from this
retained grouped representation.

## Independent correctness and boundary checks

Five new tests ran successfully against the original tree before the layout
change, then against the candidate. Baseline-first equivalence follows the plan;
no artificial failing test was introduced. A frozen copy of the pre-task-4 decoder
is kept under `lzp/tests/frozen.rs`; only test visibility and formatting differ.
It is compiled only for tests. `lzp/tests.rs` adds independent linear interval
expectations rather than deriving expected symbols from the new summaries.

- Every symbol interval's first/last threshold, all 256 exclusions and no
  exclusion, dense/sparse/singleton/all-zero rows, group edges, zero plateaus,
  both fallback rows and escape/novel-symbol intervals. Coder consumption and
  subsequent uniform reads also match the frozen implementation.
- All 328 primary contexts, fallback learning, repeated rescales, resets and
  explicit u16 wrapping. All counts, escapes, decisions and group sums are checked.
- Full model/history equality on original streams with solid members, reset
  clocks, repeated reuse and 1-KiB dictionary wrap. Dictionary bytes, hashes,
  pairs, match lengths, all model counts and every scalar field are compared.
- Malformed/truncated input, partial output, errors and output canaries against
  the frozen decoder. Existing independent basic fixtures also check resets,
  mixed modes, concurrent instances and output preservation.

**46 debug and 46 release checks pass**: 42 library tests, three legacy04 basic
fixture tests and the complete original-04 CLI test. The exact candidate executable
also independently extracts **219/219 original trees**: 48 UHA02, 68 UHA03,
103 UHA04. Formatting, all-target workspace Clippy with warnings denied and
whitespace checks pass. No fixtures were added or regenerated. Full 731-modern
parity and whole-workspace acceptance remain reserved for task 29.

## Baseline profile and reset timing

A separate instrumented copy of accepted task-3 sources profiled all fifteen
original UHA04 LZP cases; every extraction matched its independent tree. It counts
all LZP invocations within the CLI, including table/content decoding. For example,
`full_mz_mmoff` recorded 736,422 symbol/update calls, 2,137 rescales and seven model
resets; `lzp_small_md1` recorded 141,618 symbol/update calls and five resets. Sparse
1024-call timing and whole-reset timers diagnose the mechanism; instrumented CLI
times are not used as ordinary release throughput results.

The reset experiment uses two private source copies with identical diagnostic
hooks. Each process resets an already prepared model 4,096 times per preparation,
uses `black_box` around the model, and records the last completed batch. It reports
that batch's time and summary-row byte size. Original one-byte archive extraction
and its exact expected tree are verified after every process. One excluded warmup
and eight alternating measured pairs produce these medians:

| Implementation | Summary row storage | Median μs/reset |
| --- | ---: | ---: |
| Task-3 tree | 168,960 bytes | 1.349 |
| Task-4 groups | 10,560 bytes | 0.762 |

This measures model reset after allocation, not allocation/whole-prepare cost.
The raw per-process timings are retained separately from the reset batch timings.

## Ordinary release extraction results

Native Apple M3 Max/macOS ARM64, ordinary portable release, thin LTO and one
codegen unit; no native flags or PGO. Every comparison has one excluded warmup
per executable followed by eight alternating measured pairs. Builds, tests and
profilers are outside measurement runs. Cleanup and independent SHA-256 tree
checks occur outside each timed child. `wait4` supplies CPU and peak RSS. Every
sample succeeds and matches the expected tree.

There are **70 archive comparisons**: all fifteen LZP originals plus seven other
UHA04 codec controls against task-3 Rust/newer C/frozen C, and two early-format
controls against task-3 Rust/newer C. Including the separate reset comparison:
**1,136 measured process samples and 142 excluded warmups**. Raw wall/user/system/
CPU/RSS, archive sizes, commands, hashes and logs are in the
[structured evidence](legacy-neon-04.json). Negative deltas mean less time or RSS.
Small differences around 1–2% are provisional; no extra repeat was warranted by
the observed control results.

### Versus preceding accepted Rust

| Workload | previous-rust ms | Candidate ms | Elapsed Δ | CPU Δ | RSS Δ KiB | Archive bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| filt_exe_mz.uha | 95.019 | 90.699 | -4.5% | -4.6% | -152 | 613114 |
| filt_fax_mz.uha | 12.961 | 12.517 | -3.4% | -3.5% | -336 | 66788 |
| filt_media_mz.uha | 47.220 | 44.757 | -5.2% | -5.5% | -152 | 306333 |
| full_mz_mmoff.uha | 89.313 | 84.886 | -5.0% | -4.7% | -160 | 582321 |
| full_mz_mmon.uha | 66.031 | 62.049 | -6.0% | -5.7% | -160 | 436661 |
| lzp_md1.uha | 9.307 | 8.330 | -10.5% | -11.1% | -160 | 34066 |
| lzp_md32m.uha | 40.062 | 37.570 | -6.2% | -6.3% | -336 | 323846 |
| lzp_small.uha | 18.145 | 16.754 | -7.7% | -8.4% | -144 | 43036 |
| lzp_small_md1.uha | 19.452 | 18.111 | -6.9% | -7.0% | -160 | 51937 |
| single_image_mz.uha | 4.023 | 3.977 | -1.1% | -0.9% | -160 | 181 |
| single_one_mz.uha | 4.058 | 3.874 | -4.5% | -4.4% | -160 | 78 |
| single_random_mz.uha | 17.878 | 17.438 | -2.5% | -2.2% | -160 | 52569 |
| single_sound_mz.uha | 12.213 | 11.660 | -4.5% | -4.4% | -160 | 96184 |
| single_text_mz.uha | 7.710 | 6.921 | -10.2% | -12.8% | -160 | 26591 |
| single_zeros_mz.uha | 4.098 | 4.050 | -1.2% | -0.4% | -160 | 90 |
| full_m2_mmoff.uha | 71.441 | 71.534 | +0.1% | +0.2% | +8 | 530925 |
| alz_mm_all.uha | 64.331 | 64.489 | +0.2% | +0.2% | -16 | 449214 |
| filt_exe_mw.uha | 21.648 | 21.271 | -1.7% | -1.0% | +0 | 1280362 |
| ppm_cant.uha | 256.355 | 261.106 | +1.9% | +1.8% | +24 | 376846 |
| full_m0_mmoff.uha | 7.097 | 7.170 | +1.0% | +1.8% | -160 | 1263004 |
| full_m1_mmoff.uha | 71.801 | 72.088 | +0.4% | +0.1% | +16 | 534672 |
| full_mr.uha | 7.553 | 7.407 | -1.9% | -1.8% | -160 | 1128738 |
| R02TEXT1.UHA | 7.271 | 7.296 | +0.4% | -1.1% | +0 | 40760 |
| pw_m2.uha | 8.674 | 8.716 | +0.5% | +0.7% | +0 | 36191 |

### Versus newer upstream C

| Workload | newer-c ms | Candidate ms | Elapsed Δ | CPU Δ | RSS Δ KiB | Archive bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| filt_exe_mz.uha | 100.116 | 91.244 | -8.9% | -8.6% | +3152 | 613114 |
| filt_fax_mz.uha | 10.820 | 12.580 | +16.3% | +17.2% | +2576 | 66788 |
| filt_media_mz.uha | 50.129 | 44.916 | -10.4% | -11.0% | +928 | 306333 |
| full_mz_mmoff.uha | 95.201 | 85.506 | -10.2% | -10.3% | +2480 | 582321 |
| full_mz_mmon.uha | 67.200 | 62.033 | -7.7% | -7.8% | +2480 | 436661 |
| lzp_md1.uha | 7.165 | 8.252 | +15.2% | +19.9% | +416 | 34066 |
| lzp_md32m.uha | 35.875 | 37.441 | +4.4% | +4.5% | +2848 | 323846 |
| lzp_small.uha | 12.368 | 16.614 | +34.3% | +39.6% | +840 | 43036 |
| lzp_small_md1.uha | 13.675 | 18.269 | +33.6% | +38.4% | +576 | 51937 |
| single_image_mz.uha | 3.648 | 4.067 | +11.5% | +19.5% | +464 | 181 |
| single_one_mz.uha | 3.484 | 3.865 | +10.9% | +20.8% | +688 | 78 |
| single_random_mz.uha | 22.837 | 17.452 | -23.6% | -25.1% | +528 | 52569 |
| single_sound_mz.uha | 9.946 | 11.607 | +16.7% | +20.3% | +496 | 96184 |
| single_text_mz.uha | 6.098 | 6.969 | +14.3% | +17.7% | +592 | 26591 |
| single_zeros_mz.uha | 3.759 | 3.990 | +6.1% | +13.9% | +432 | 90 |
| full_m2_mmoff.uha | 84.015 | 71.588 | -14.8% | -14.6% | +2096 | 530925 |
| alz_mm_all.uha | 63.350 | 64.386 | +1.6% | +1.6% | +2168 | 449214 |
| filt_exe_mw.uha | 20.479 | 21.400 | +4.5% | +4.7% | +2272 | 1280362 |
| ppm_cant.uha | 241.360 | 261.465 | +8.3% | +8.8% | +2640 | 376846 |
| full_m0_mmoff.uha | 5.436 | 7.212 | +32.7% | +43.7% | +880 | 1263004 |
| full_m1_mmoff.uha | 84.200 | 72.349 | -14.1% | -14.3% | +2096 | 534672 |
| full_mr.uha | 6.287 | 8.011 | +27.4% | +31.2% | +896 | 1128738 |
| R02TEXT1.UHA | 6.357 | 7.287 | +14.6% | +19.7% | +240 | 40760 |
| pw_m2.uha | 11.870 | 8.746 | -26.3% | -31.0% | +768 | 36191 |

### Versus historical frozen C

| Workload | frozen-c ms | Candidate ms | Elapsed Δ | CPU Δ | RSS Δ KiB | Archive bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| filt_exe_mz.uha | 109.467 | 90.846 | -17.0% | -17.1% | +736 | 613114 |
| filt_fax_mz.uha | 13.379 | 13.371 | -0.1% | -1.0% | -32 | 66788 |
| filt_media_mz.uha | 55.523 | 45.278 | -18.5% | -19.2% | -1744 | 306333 |
| full_mz_mmoff.uha | 104.138 | 85.835 | -17.6% | -17.7% | -160 | 582321 |
| full_mz_mmon.uha | 75.292 | 62.130 | -17.5% | -16.8% | -160 | 436661 |
| lzp_md1.uha | 9.179 | 8.696 | -5.3% | -6.4% | -2208 | 34066 |
| lzp_md32m.uha | 41.919 | 37.617 | -10.3% | -11.0% | +208 | 323846 |
| lzp_small.uha | 15.725 | 17.518 | +11.4% | +13.0% | -1904 | 43036 |
| lzp_small_md1.uha | 16.387 | 17.937 | +9.5% | +11.0% | -2040 | 51937 |
| single_image_mz.uha | 4.001 | 4.008 | +0.2% | +1.1% | -2160 | 181 |
| single_one_mz.uha | 3.884 | 3.927 | +1.1% | +1.9% | -2080 | 78 |
| single_random_mz.uha | 23.851 | 17.532 | -26.5% | -28.1% | -2208 | 52569 |
| single_sound_mz.uha | 12.306 | 11.599 | -5.7% | -6.8% | -2064 | 96184 |
| single_text_mz.uha | 7.320 | 7.041 | -3.8% | -4.4% | -2016 | 26591 |
| single_zeros_mz.uha | 4.058 | 4.046 | -0.3% | +1.7% | -2176 | 90 |
| full_m2_mmoff.uha | 85.204 | 71.357 | -16.3% | -16.6% | -576 | 530925 |
| alz_mm_all.uha | 69.714 | 64.671 | -7.2% | -7.4% | -496 | 449214 |
| filt_exe_mw.uha | 21.611 | 21.462 | -0.7% | -0.4% | -1112 | 1280362 |
| ppm_cant.uha | 247.809 | 262.002 | +5.7% | +5.9% | +1264 | 376846 |
| full_m0_mmoff.uha | 6.437 | 7.221 | +12.2% | +18.8% | -2128 | 1263004 |
| full_m1_mmoff.uha | 85.527 | 71.689 | -16.2% | -16.5% | -592 | 534672 |
| full_mr.uha | 7.475 | 7.725 | +3.3% | +7.0% | -2112 | 1128738 |

The C series use their own alternating pairs. Do not combine candidate medians
across different reference series. Newer C remains faster on many LZP workloads;
slower Rust results stay visible rather than being hidden in an average.

The newer reference remains `dde87c26501855069580ea44359b00519f9e4eaf`; all
134 audited source files retain their hashes. It passes 207/219 original trees
and has the same twelve known UHA02 EXE/MED directory-path failures, with matching
file-content multisets. None of those failing cases is used for a filesystem
speed claim here. Historical frozen C passes all 103 UHA04 trees and is used only
for supported UHA04 comparisons. It does not establish UHA02/03 performance.

## Checkpoints, reproduction and scope

Accepted candidate SHA-256: `28f77466d11ec29efc81b3469b116b9d4dc190f05d1ac7b5d7af22f0e9a11064`.
Preceding task-3 SHA-256:
`cb3ef83d36dbcc475b7fea533eeb6098c571af674e3a0bd9c5423e07a7430526`.
Newer C SHA-256:
`ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df`.
Frozen C SHA-256:
`12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000`.

`build/legacy-neon-04/initial/` preserves the complete initial source archive,
uncommitted diff, file hashes, index, branch and HEAD. `implementation/` preserves
the candidate before lengthy tests. The candidate binary, validation status/logs,
per-sample archive/reset checkpoints, frozen oracle, baseline tests and diagnostic
source/binary identities remain saved. Each successful validation step is hash
checked; rerunning the measurement scripts resumes completed samples. Use a fresh
evidence directory for an independent repetition, preserving the recorded inputs
and executable identities. Do not overwrite a completed source checkpoint.

From this performance worktree, the successful commands were:

```sh
CARGO_HOME="$PWD/../rust/build/cargo-home" CARGO_NET_OFFLINE=true cargo test --locked -p uharc-core --lib
CARGO_HOME="$PWD/../rust/build/cargo-home" CARGO_NET_OFFLINE=true cargo test --locked -p uharc-core --test legacy04_basic
CARGO_HOME="$PWD/../rust/build/cargo-home" CARGO_NET_OFFLINE=true cargo test --locked -p uharc-cli --test legacy04_corpus
# All three commands also passed with --release.
CARGO_HOME="$PWD/../rust/build/cargo-home" CARGO_NET_OFFLINE=true cargo fmt --all -- --check
CARGO_HOME="$PWD/../rust/build/cargo-home" CARGO_NET_OFFLINE=true cargo clippy --workspace --all-targets --locked -- -D warnings
python3 build/legacy-neon-04/verify-complete.py
```

Self-review checked descending interval search and exclusions, zero plateaus,
wrapping/rounding, fallback updates, row initialization, reservation order, full
history/reset equivalence, measurement separation and preservation of unrelated
work. No actionable correctness finding remains. Exact source scope, original
inputs, binary hashes, benchmark summaries, unmodified task-1–3 sources, index,
HEAD and task-5-onward plan text are checked at completion.

No commits, staging, pushes or workflow edits were made. GitHub Actions were read
back as disabled at task start and completion. All existing uncommitted work and
checkpoints remain preserved. Task 5 is untouched. Deferred original UHA03
method-78/79 fixture coverage remains deferred.
