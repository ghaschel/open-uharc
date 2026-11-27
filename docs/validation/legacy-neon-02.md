# Legacy/NEON task 2 — UHA02 buffered arithmetic decoding

Date: 2026-11-26. **Complete; retain candidate B with a small-image tradeoff.**
Tasks 3–30 remain pending.

The final UHA02 reader takes 7.1–7.3% less elapsed time on the three executable
combined-family extraction controls versus task 1's accepted Rust executable.
A separate eight-pair confirmation measures 6.6–7.0% less time. Mixed-media
controls improve 4.7–5.5%, and sound controls 4.1–5.9%, in the primary series.
These are individual workload results, not an average or compounded campaign gain.

The tradeoff is explicit: `R02IMAG1.UHA` takes 3.4% more time in the primary
series and 3.1% more in confirmation, about **0.15 ms** extra in the latter
(4.71 → 4.85 ms). The other image variants are modestly slower or near noise.
Random data, one-byte and zero-run controls do not establish a gain. The larger
executable improvements save about 2.7–3.1 ms per extraction and repeat across
all three model families; retaining that benefit with the small-image cost is
the acceptance decision. Peak RSS is effectively unchanged (within 16 KiB versus
previous Rust in the primary comparisons); no memory reduction is claimed.

[Structured evidence](legacy-neon-02.json) contains every sample from both
implementations and all repeats, commands, warmups, CPU/RSS, sizes, input and
source hashes, binary identities, independent output checks, logs and scripts.
Raw artifacts and resumable checkpoints remain under `build/legacy-neon-02/`.

## Implementation and exactness

Only `Range` in `decoders/legacy02/model.rs` changes in production. It refills
up to four bounded bytes into a u64 reservoir, reads at most 16 bits per request,
and normalizes code/span with one shift. With nonzero `span <= 0x8000`, the exact
shift is `(span - 1).leading_zeros() - 16`: the resulting span is strictly greater
than 0x8000, including power-of-two boundaries. Interval multiplication/division,
rounding, point selection and error checks retain their previous order.

The reservoir never pads a truncated input. If there are too few bits for the
bulk operation, the existing one-bit normalization order consumes the available
tail and preserves the span shift immediately before the failing read. The
tests derive logical consumption from loaded bytes minus buffered bits. No
production-only accounting field is needed. Refills remain inside the input
slice; no unsafe code, SIMD, dependency, allocation policy or public API change.

The entire `Model` and `decode` suffix is checked byte-for-byte against the
starting snapshot. Literal updates, repeated-run batching, dictionary behavior,
progress, filters and reciprocal division caching are untouched. This is task 2
only; task 3 has not begun.

## Trials and investigation

Before editing, all production source hashes matched the accepted task-1 build.
An isolated diagnostic copy profiled sixteen verified UHA02 extractions. The
executable combined1 case made 4,332,370 individual bit reads and 1,380,352
arithmetic removals; random data made 400,190 reads, text 325,484, and zeros 80.
This supports testing buffered input while keeping run updates separate.
Instrumented nested spans have substantial overhead and correlated sampling;
their times overlap and do not establish absolute time shares or speedups.

Trial A introduced the reservoir and bulk normalization, retaining the old
logical-bit counter. Its first 94 comparisons showed executable gains but
possible image/random regressions and an unrelated RLE outlier. Thirteen
independent repeats confirmed executable gains of 5.3–7.9%; image1 and random3
remained 4.7% and 3.9% slower, while the large RLE/LZ78 outliers reversed.

Assembly showed a hot-path load/add/store for the old bit counter even though
refills no longer used it. Trial B removes only that redundant state/update.
The derived consumption check was first run on A, then rerun on B. A direct
13-case, eight-pair B-versus-A series is preserved. Most differences are near
1–2%, so no independent percentage gain is claimed for removing the counter.
B is the leaner retained implementation; its full comparison and repeat against
accepted Rust establish the final result and the remaining image tradeoff.
Both executables, complete sources, validation and unfavorable results remain.

## Validation

- Five source-local differential tests passed before the algorithm change,
  after A, and after B. The independent oracle retains the original bit-at-a-time
  reader. Tests compare consumed bits, code, span, returned intervals and errors
  across all 65,536 nonzero 16-bit spans with three code positions, every refill
  offset/tail in the tested inputs, initialization lengths 0–128, mixed symbol
  and uniform intervals, every truncation of the generated stream, invalid
  intervals, zero-width rounded intervals, and EOF partial-state mutations.
- **41 debug and 41 release tests pass on each candidate:** 32 core model/reader
  tests and nine early-format CLI tests. The CLI suite covers all 48 original
  UHA02 and 68 UHA03 archives, invalid inputs, reset/reuse, concurrent jobs,
  progress, SFX, passwords and publication failures. Existing UHA04 frozen
  model/cost traces remain in the core suite.
- The exact final executable independently extracts **219/219 original trees**:
  48 UHA02, 68 UHA03 and 103 UHA04, including corrected UHA02 directory names.
  Task 1's PPM optimization and all unrelated sources/evidence are preserved.
- Formatting, all-target workspace Clippy with warnings denied, and whitespace
  checks pass. The core still forbids unsafe code. Cargo files, dependencies,
  workflows, original fixture counts and the 731 modern cases are unchanged.
  A fresh full modern parity replay remains task 29; no such replay is claimed here.

## References and measurement protocol

Apple M3 Max, native ARM64, macOS 27.2.1, Rust 1.98.1 / LLVM 22.1.8. Ordinary
portable release builds use thin LTO and one codegen unit; no native tuning,
PGO, reciprocal cache or architecture-specific implementation. Newer C remains
the separately pinned `dde87c26501855069580ea44359b00519f9e4eaf` executable.
Historical frozen C rejects UHA02 and supplies no UHA02 speed comparison.

Each comparison uses one excluded warmup per binary/operation and eight
alternating measured pairs. All timings are serialized, with builds, tests and
profilers finished first. Archive hashing, output-directory resets and independent
extracted-tree hashing happen outside timed processes. Every timed `x` extraction
is verified against the original manifest. Warm caches; no CPU affinity or fsync.
Small process-startup-bound differences and changes around 1–2% are provisional.

Primary final coverage is all 48 UHA02 originals plus UHA03/UHA04 LZP controls:
50 `x` comparisons against previous Rust, 38 valid `x` comparisons against newer
C, and six separately labeled `t` comparisons for the three executable combined
families against both references. UHA02 has no separate LZP codec, hence those
two unchanged cross-version controls. STORE/RLE/LZ78 controls are separate from
combined-family results. Existing inputs cover tiny, random, runs, text,
executable, multimedia, dictionary sizes/wrap and multiple solid members.

### C directory limitation

Newer C passes independent tree checks for 207/219 originals. On all six EXE
and all six MED UHA02 archives, it writes some files under incorrect paths.
All bytes and the full content-hash multiset match the independently corrected
expected files, and the erroneous tree exactly matches the prior documented C
tree. These twelve cases are **not valid C filesystem-extraction comparisons**.
Their unavailable cells remain visible below; no reference was silently dropped.

For EXE combined1/2/3, separate `t` timings measure decoding plus CRC only, with
no filesystem extraction. They do not establish C path correctness. Final Rust
still takes 17.9–19.4% more time than newer C in these decoder-only comparisons.
The buffered input experiment narrows part of the gap; it does not eliminate it.

## Final combined-family extraction

Arrows are previous accepted Rust → final B. Median elapsed/CPU milliseconds;
peak RSS MiB. Negative change means less time. C columns give the final candidate's
elapsed change in a separate valid `x` comparison. Each comparison has its own
candidate samples. Archive sizes are the unchanged original input bytes.

| Archive | Bytes | Wall ms | Change | CPU ms | Peak RSS MiB | Versus newer C |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| R02EXE1.UHA | 541,818 | 42.93 → 39.89 | -7.1% | 41.50 → 38.31 | 6.97 → 6.98 | Invalid C paths |
| R02EXE2.UHA | 540,683 | 42.70 → 39.67 | -7.1% | 41.16 → 38.13 | 6.98 → 6.98 | Invalid C paths |
| R02EXE3.UHA | 538,749 | 42.65 → 39.54 | -7.3% | 41.15 → 38.01 | 6.95 → 6.95 | Invalid C paths |
| R02IMAG1.UHA | 3,710 | 4.89 → 5.05 | +3.4% | 3.45 → 3.63 | 2.94 → 2.92 | +11.6% |
| R02IMAG2.UHA | 3,710 | 4.78 → 4.90 | +2.7% | 3.45 → 3.55 | 2.94 → 2.93 | +11.4% |
| R02IMAG3.UHA | 3,710 | 4.88 → 4.92 | +0.8% | 3.56 → 3.60 | 2.94 → 2.92 | +10.8% |
| R02MED1.UHA | 311,369 | 20.88 → 19.74 | -5.5% | 19.51 → 18.31 | 4.05 → 4.05 | Invalid C paths |
| R02MED2.UHA | 311,357 | 21.10 → 20.10 | -4.7% | 19.73 → 18.58 | 4.05 → 4.05 | Invalid C paths |
| R02MED3.UHA | 311,365 | 21.04 → 20.04 | -4.7% | 19.58 → 18.54 | 4.05 → 4.06 | Invalid C paths |
| R02ONE1.UHA | 77 | 3.59 → 3.61 | +0.6% | 2.18 → 2.17 | 2.70 → 2.69 | +9.5% |
| R02ONE2.UHA | 77 | 3.65 → 3.63 | -0.6% | 2.19 → 2.22 | 2.70 → 2.69 | +9.1% |
| R02ONE3.UHA | 77 | 3.55 → 3.53 | -0.3% | 2.17 → 2.12 | 2.70 → 2.69 | +8.3% |
| R02RAND1.UHA | 50,100 | 4.67 → 4.68 | +0.2% | 3.19 → 3.21 | 2.89 → 2.88 | +9.1% |
| R02RAND2.UHA | 50,104 | 4.67 → 4.66 | -0.2% | 3.21 → 3.22 | 2.89 → 2.88 | +8.6% |
| R02RAND3.UHA | 50,104 | 4.66 → 4.70 | +0.9% | 3.22 → 3.23 | 2.89 → 2.88 | +9.7% |
| R02SOUN1.UHA | 100,743 | 8.54 → 8.11 | -4.9% | 7.02 → 6.69 | 3.22 → 3.20 | +10.4% |
| R02SOUN2.UHA | 100,743 | 8.64 → 8.28 | -4.1% | 7.13 → 6.76 | 3.22 → 3.20 | +11.1% |
| R02SOUN3.UHA | 100,743 | 8.78 → 8.27 | -5.9% | 7.28 → 6.82 | 3.22 → 3.20 | +7.1% |
| R02TEXT1.UHA | 40,760 | 7.69 → 7.45 | -3.2% | 6.02 → 5.93 | 3.25 → 3.23 | +12.7% |
| R02TEXT2.UHA | 35,688 | 6.60 → 6.48 | -1.8% | 5.01 → 4.93 | 3.25 → 3.23 | +14.8% |
| R02TEXT3.UHA | 31,207 | 6.34 → 6.40 | +1.0% | 4.86 → 4.83 | 3.23 → 3.23 | +14.4% |
| R02ZERO1.UHA | 85 | 3.81 → 3.87 | +1.7% | 2.30 → 2.30 | 2.94 → 2.92 | +11.4% |
| R02ZERO2.UHA | 85 | 3.91 → 3.88 | -0.7% | 2.31 → 2.33 | 2.94 → 2.92 | +7.0% |
| R02ZERO3.UHA | 85 | 3.82 → 3.80 | -0.4% | 2.27 → 2.25 | 2.94 → 2.92 | +9.8% |

## Unchanged family controls

These families do not call the changed reader. Startup, filesystem and code-layout
variation remain visible; improvements here are not credited to buffered UHA02
arithmetic. The last two rows are UHA03 and UHA04 LZP, respectively.

| Archive | Bytes | Wall ms | Change | CPU ms | Peak RSS MiB | Versus newer C |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| R02EXE0.UHA | 1,754,350 | 6.81 → 6.85 | +0.6% | 5.44 → 5.49 | 5.91 → 5.91 | Invalid C paths |
| R02EXE4.UHA | 1,689,375 | 8.51 → 8.57 | +0.6% | 7.10 → 7.15 | 5.85 → 5.84 | Invalid C paths |
| R02EXE5.UHA | 1,237,408 | 18.08 → 17.64 | -2.4% | 16.43 → 16.22 | 5.54 → 5.53 | Invalid C paths |
| R02IMAG0.UHA | 90,129 | 3.50 → 3.52 | +0.6% | 2.16 → 2.11 | 2.72 → 2.70 | +5.8% |
| R02IMAG4.UHA | 90,446 | 3.68 → 3.59 | -2.2% | 2.25 → 2.25 | 2.72 → 2.70 | +6.4% |
| R02IMAG5.UHA | 96,203 | 4.07 → 3.95 | -2.8% | 2.62 → 2.60 | 2.81 → 2.80 | +0.6% |
| R02MED0.UHA | 520,179 | 6.22 → 6.27 | +0.8% | 4.78 → 4.86 | 3.54 → 3.54 | Invalid C paths |
| R02MED4.UHA | 521,011 | 6.31 → 6.26 | -0.9% | 4.88 → 4.93 | 3.55 → 3.53 | Invalid C paths |
| R02MED5.UHA | 531,669 | 9.04 → 8.82 | -2.5% | 7.58 → 7.39 | 3.67 → 3.67 | Invalid C paths |
| R02ONE0.UHA | 73 | 3.60 → 3.65 | +1.3% | 2.19 → 2.18 | 2.62 → 2.62 | +7.4% |
| R02ONE4.UHA | 73 | 3.54 → 3.64 | +2.7% | 2.17 → 2.17 | 2.62 → 2.61 | +11.8% |
| R02ONE5.UHA | 73 | 3.62 → 3.65 | +0.7% | 2.17 → 2.18 | 2.64 → 2.64 | +11.0% |
| R02RAND0.UHA | 50,076 | 3.56 → 3.61 | +1.4% | 2.17 → 2.18 | 2.69 → 2.67 | +10.7% |
| R02RAND4.UHA | 50,459 | 3.67 → 3.63 | -0.9% | 2.23 → 2.23 | 2.69 → 2.67 | +8.1% |
| R02RAND5.UHA | 53,371 | 3.95 → 3.97 | +0.5% | 2.50 → 2.52 | 2.75 → 2.73 | +7.6% |
| R02SOUN0.UHA | 160,119 | 3.79 → 3.71 | -2.2% | 2.28 → 2.30 | 2.81 → 2.80 | +8.2% |
| R02SOUN4.UHA | 160,922 | 3.82 → 3.80 | -0.7% | 2.34 → 2.34 | 2.81 → 2.80 | +10.0% |
| R02SOUN5.UHA | 170,165 | 4.73 → 4.62 | -2.2% | 3.20 → 3.18 | 2.95 → 2.94 | -1.5% |
| R02TEXT0.UHA | 246,535 | 3.90 → 3.89 | -0.2% | 2.36 → 2.34 | 3.00 → 2.98 | +9.5% |
| R02TEXT4.UHA | 246,535 | 3.97 → 3.95 | -0.4% | 2.39 → 2.38 | 3.00 → 2.99 | +7.1% |
| R02TEXT5.UHA | 38,007 | 4.70 → 4.64 | -1.2% | 3.11 → 3.12 | 2.92 → 2.91 | +7.5% |
| R02ZERO0.UHA | 100,075 | 4.05 → 3.99 | -1.5% | 2.44 → 2.42 | 2.73 → 2.72 | +5.0% |
| R02ZERO4.UHA | 85 | 3.95 → 3.90 | -1.1% | 2.32 → 2.35 | 2.62 → 2.62 | +8.4% |
| R02ZERO5.UHA | 87 | 3.88 → 3.88 | -0.1% | 2.31 → 2.28 | 2.73 → 2.72 | +5.2% |
| filt_fax_mz.uha | 67,017 | 13.19 → 12.91 | -2.2% | 11.52 → 11.33 | 7.50 → 7.51 | -0.0% |
| filt_exe_mz.uha | 613,114 | 97.28 → 96.64 | -0.7% | 95.33 → 94.96 | 12.61 → 12.61 | -2.9% |

## Decoder-only executable comparisons

Operation `t`: decoding and CRC, without extraction. Do not mix these numbers
with `x`. Newer C's wrong directory mapping remains a separate limitation.

| Archive | Reference | Reference → B wall ms | Change | CPU ms | Peak RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: |
| R02EXE1.UHA | previous-rust | 39.81 → 36.76 | -7.7% | 38.39 → 35.45 | 6.91 → 6.89 |
| R02EXE1.UHA | newer-c | 30.77 → 36.73 | +19.3% | 29.36 → 35.32 | 6.34 → 6.89 |
| R02EXE2.UHA | previous-rust | 39.51 → 36.52 | -7.6% | 38.14 → 35.11 | 6.91 → 6.90 |
| R02EXE2.UHA | newer-c | 31.03 → 36.60 | +17.9% | 29.65 → 35.02 | 6.34 → 6.89 |
| R02EXE3.UHA | previous-rust | 39.14 → 36.37 | -7.1% | 37.71 → 35.06 | 6.89 → 6.88 |
| R02EXE3.UHA | newer-c | 30.50 → 36.42 | +19.4% | 29.16 → 35.02 | 6.33 → 6.88 |

## Confirmations and controlled trial comparison

Each column is its own eight-pair extraction series. Positive means slower.
Raw A primary samples, both confirmations, direct A/B samples, and all CPU/RSS
are retained. B-versus-A results near noise are not added to baseline gains.

| Archive | A confirmation vs accepted Rust | B vs A | B confirmation vs accepted Rust | B confirmation CPU change |
| --- | ---: | ---: | ---: | ---: |
| R02IMAG1.UHA | +4.7% | -1.0% | +3.1% | +2.9% |
| R02RAND3.UHA | +3.9% | -1.9% | -0.2% | -0.4% |
| R02EXE1.UHA | -5.3% | -0.6% | -6.6% | -7.2% |
| R02EXE4.UHA | -2.4% | -3.6% | +2.1% | +2.7% |
| R02IMAG2.UHA | +1.6% | -1.9% | +1.9% | +1.0% |
| R02RAND1.UHA | -2.7% | -2.1% | -1.5% | -0.3% |
| R02EXE2.UHA | -6.1% | -0.9% | -7.0% | -7.2% |
| R02ZERO5.UHA | -8.8% | +1.7% | +0.6% | +2.5% |
| R02IMAG3.UHA | -2.6% | -2.3% | +1.7% | +1.6% |
| R02RAND2.UHA | -2.7% | +0.2% | +0.0% | -0.3% |
| R02EXE3.UHA | -7.9% | -0.5% | -7.0% | -6.9% |
| filt_fax_mz.uha | +1.0% | +0.3% | +0.9% | +0.4% |
| filt_exe_mz.uha | +0.0% | -0.1% | -0.6% | -0.5% |

Elapsed change is `100*(candidate/reference - 1)`; throughput ratio is
`reference/candidate`. About 7% less elapsed time is about 1.075× throughput,
not exactly a 7% throughput increase. C comparisons include earlier Rust work;
only the comparisons with task 1's accepted executable isolate task 2.

## Identities and resumption

| Executable | SHA-256 |
| --- | --- |
| previous-rust | `8dcc7b931ca8b017e95b12a81d620e31c001b6b0dcb788f7354d15c7b846fe59` |
| newer-c | `ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df` |
| frozen-c | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |
| Trial A | `2006aca9a62752fe888a0513fa040f2e35a3ecfbf8f61bae17da71cc4850316a` |
| Retained B | `6177d2ca4bc1e7081fa29099631a81e47dcfda6273e9b70b79a6c072ad0f181c` |

`initial/` preserves all starting uncommitted work, source archive/manifest,
working diff and index. `implementation/` is trial A before long tests;
`implementation-b/` is B before its build and long validation. `trial-a/`
retains A's source, executable, scripts, every validation log/status, original
tree checks, primary timings and confirmation. Current candidate files describe B.
`candidate-build.json` binds B to its source manifest; `validation-complete.json`
records all passed checks. Every timing process is saved immediately in its
series. The exact final executable is `binaries/candidate-rust`.

The ledger is `.superpowers/sdd/2026-11-26-legacy-neon-performance/progress.md`.
Read its latest checkpoint before doing further work. Completed results can be
verified/resumed without rebuilding or rerunning unchanged tests. Reproduction
scripts, actual commands and source hashes are embedded in the structured report.

```sh
# From the performance worktree; current completed steps are identity-checked.
python3 build/legacy-neon-02/validate.py build
python3 build/legacy-neon-02/validate.py validate
python3 build/legacy-neon-02/compare-trials.py
python3 build/legacy-neon-02/run.py candidate
python3 build/legacy-neon-02/confirm.py
python3 build/legacy-neon-02/collect.py
python3 build/legacy-neon-02/write-report.py
```

Build/test wrappers clean tuning-related environment variables and use
`CARGO_HOME="$PWD/../rust/build/cargo-home" CARGO_NET_OFFLINE=true`.
For independent new timings use a fresh artifact directory; do not overwrite the
saved evidence. A's original scripts are also retained under `trial-a/scripts/`.

Self-review checked strict normalization thresholds, bounded reads, partial EOF
state, integer widths, per-operation ownership, the unchanged model/run suffix,
original output trees, all input/source/binary identities, and honest separation
of `x`, `t`, C limitations and workload tradeoffs. No actionable correctness issue
remains. Baseline-first differential checks follow the plan; no artificial failing
test was invented. Full modern replay stays in task 29, while unchanged shared
production code and independent legacy trees bound this task's validation scope.

All unrelated uncommitted work, task-1 sources/evidence, dependencies, reference
binaries and workflow files are preserved. No staging, commit, push, merge,
release or workflow change occurred. Actions remain disabled. Only native macOS
ARM64 was executed; no new original fixtures or coverage claim is added. Valid
UHA03 method-78/79 acquisition remains deferred. Task 3 is still pending.
