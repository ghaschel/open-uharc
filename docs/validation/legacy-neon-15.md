# Legacy/NEON task 15 — LZP match comparison

Date: 2026-11-30. Task 15 complete; task 16 pending.

Retain guarded, bounded eight-byte word comparisons for modern LZP match detection. The 14 MiB repetitive input uses 30.71–31.07% less CPU (28.67–29.25% less elapsed time) across two passes; the 896 KiB repetitive input uses 13.06–14.09% less CPU. Mixed-data compression uses 1.07–2.44% less CPU at 12 MiB and 0.85–1.59% less at 768 KiB; these smaller differences remain provisional. Reject the vector integration: its direct comparison costs 2.87% more CPU on large repetitive compression, with no meaningful mixed-data advantage. The retained gain is portable work removal, not a new NEON gain.

Unchanged skewed-data extraction is variable: −3.49% CPU in the initial word pass, +3.34% in the final primary pass, and −1.47% in a targeted confirmation. No persistent extraction gain or regression is claimed. The rejected vector candidate costs +5.19% then +2.43% CPU on that control. Tiny-process timings remain sensitive to startup; their mixed wall/CPU results are preserved. Unchanged ALZ and PPM controls remain near baseline.

The change is limited to LZP match-length comparison. It preserves the 255-byte cap, circular history, short-period repeats, first differing byte and rank-valid shortening. The probability updates, candidate selection, history writes, coder, decoder and public API remain unchanged. No allocation, unsafe code, dependency or CPU dispatch is added. Results apply to native Apple M3 Max. GitHub Actions remain disabled.

## Method and identities

Base `45ab7afc263ce32ed7d63c38cdeb51b7aceac569`, branch `codex/legacy-neon-experiments`. The user-requested push of this base was verified before task 15 began. This task has its own local commit; it is not automatically pushed.

Ordinary Rust 1.98.1 / LLVM 22.1.8 release, thin LTO, one codegen unit, no native flags or PGO. Newer C is pinned separately at upstream `dde87c26501855069580ea44359b00519f9e4eaf`.

| Executable | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | d64dc91f0fdbf988fc327964e3d2f0e7744150a33ea7556b028db80ede187629 | 1418896 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| vector | 0ac373fa324e5f7b7e1017195f40252b76c5a7caa91215ece79fd45a40accc6c | 1418896 |
| words | 1d3b37e32d412f99c172e73eee2afa63d1c0377c2fdb46986ba4272997add0bc | 1418896 |
| final Rust | 1d3b37e32d412f99c172e73eee2afa63d1c0377c2fdb46986ba4272997add0bc | 1418896 |

Each comparison excludes one warmup per binary and uses eight alternating measured pairs. Timing runs are serialized with builds, tests and profiles stopped. Child-process wall/CPU times and peak RSS are recorded; cleanup and byte/tree verification occur outside timing. Negative values mean less time, calculated as `100 * (candidate/reference - 1)`, rather than throughput percentages. Tables show **elapsed / CPU**.

The evidence contains 154 archive comparisons and 76 kernel comparisons. Kernel processes execute one million black-boxed calls and assert the exact result. These explain the mechanism; archive measurements determine retention.

## Profiles and comparison variants

An isolated diagnostic copy of the baseline profiles six input types twice, adding distance buckets in the second pass. All twelve archives extract to the expected trees with the pinned prior Rust binary. Instrumented spans include bookkeeping and are not throughput measurements.

| Input | Candidate comparisons | Stop before eight bytes | Zero-length matches | 255-byte matches |
| --- | --- | --- | --- | --- |
| normal | 307,723 | 96.74% | 175,774 | 217 |
| random | 24,007 | 100.00% | 23,918 | 0 |
| repetitive | 3,600 | 0.06% | 1 | 3,597 |
| large | 5,772,709 | 96.97% | 3,535,181 | 2,546 |
| wrap | 886,505 | 100.00% | 830,617 | 0 |
| tiny | 3 | 100.00% | 2 | 0 |

The retained implementation keeps the first eight byte checks and the byte loop for periods below 16 bytes. Longer periods are split at the input cap, dictionary end and repeat-period end; bounded little-endian u64 comparisons return the first differing byte exactly. This removes per-byte remainder operations inside each chunk. The vector control uses a 16-byte complement/XOR/OR reduction with ordered word resolution. Its actual release encoder emits ldr q, eor.16b, ext.16b and and.8b, then scalar AND reduction. The word comparison emits scalar loads, XOR/complement and trailing-zero resolution; existing NEON literal-model operations are unchanged. The baseline encoder has 1,308 disassembly lines, vector 1,425 and words 1,402; line counts alone do not establish speed. Both word and vector kernels were measured with and without the eight-byte guard. The word variant won the archive-level decision; no dependency-based or unsafe SIMD variant was needed.

The first unguarded vector probe costs 102.78% more CPU for a one-byte match and 60.75% more for three bytes. Keeping the first eight byte checks brings these to +0.84% and −2.30% in the repeated kernel measurements. A zero-byte match is +1.91%; these tiny differences are provisional. The eight-byte guard is supported by both observed match lengths and measured controls, rather than chosen from vector width alone.

| Distance / history start / input bytes / mismatch | Word chunks with guard, CPU | Vector chunks with guard, CPU |
| --- | --- | --- |
| 256 / 0 / 255 / 0 | -3.37% | +1.91% |
| 256 / 0 / 255 / 1 | -0.77% | +0.84% |
| 256 / 0 / 255 / 3 | -2.03% | -2.30% |
| 256 / 0 / 255 / 7 | -12.89% | -12.83% |
| 256 / 0 / 255 / 15 | -35.82% | -27.83% |
| 256 / 0 / 255 / 255 | -91.01% | -90.37% |
| 16 / 0 / 255 / 255 | -65.71% | -64.41% |
| 32 / 0 / 255 / 255 | -81.13% | -78.60% |
| 3 / 0 / 255 / 255 | -31.06% | -30.57% |
| 256 / 1017 / 255 / 255 | -91.41% | -91.01% |

## Archive measurements

The mixed inputs are twelve Silesia prefixes: 64 KiB per file for `normal` (768 KiB total), 1 MiB each for `large` (12 MiB total). Controls include repetitive data (896 KiB), its 16-fold repetition (14 MiB), random data (64 KiB), skewed data plus a one-byte solid member (`heavy`), the same-size wrap workload with `-md1 -b32`, and a one-byte input. Unchanged `m1` and `mx` cover ALZ and PPM. Compression uses `--metadata=off` except the newer C CLI, which does not support that option.

Before timing, each executable compresses and extracts every selected workload; candidate and reference cross-extraction are checked independently. Rust archive bytes equal frozen C after normalization of the 39-byte header’s timestamp/seed/checksum fields. Every primary reference passed all preflight checks, including newer C.

### vector-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mz / compress | previous-rust | +0.10% / -0.77% |
| normal / mz / extract | previous-rust | -0.06% / +0.54% |
| normal / mz / compress | frozen-c | -40.00% / -41.34% |
| normal / mz / extract | frozen-c | +5.93% / +6.19% |
| normal / mz / compress | newer-c | -36.73% / -38.34% |
| normal / mz / extract | newer-c | +5.47% / +5.59% |
| large / mz / compress | previous-rust | -2.07% / -2.24% |
| large / mz / extract | previous-rust | +1.58% / +1.60% |
| large / mz / compress | frozen-c | -35.43% / -35.59% |
| large / mz / extract | frozen-c | +3.38% / +3.42% |
| large / mz / compress | newer-c | -34.25% / -34.21% |
| large / mz / extract | newer-c | +3.24% / +3.29% |
| repetitive / mz / compress | previous-rust | -10.25% / -12.72% |
| repetitive / mz / extract | previous-rust | -4.95% / -4.01% |
| repetitive / mz / compress | frozen-c | -26.82% / -32.87% |
| repetitive / mz / extract | frozen-c | -21.57% / -27.48% |
| repetitive / mz / compress | newer-c | -24.76% / -29.67% |
| repetitive / mz / extract | newer-c | -18.57% / -22.75% |
| random / mz / compress | previous-rust | -0.16% / +0.56% |
| random / mz / extract | previous-rust | -0.90% / -0.73% |
| random / mz / compress | frozen-c | -69.27% / -72.92% |
| random / mz / extract | frozen-c | -1.16% / -1.49% |
| random / mz / compress | newer-c | -67.36% / -71.04% |
| random / mz / extract | newer-c | -1.49% / -1.29% |
| wrap / mz / compress | previous-rust | -1.17% / -1.56% |
| wrap / mz / extract | previous-rust | +1.15% / +1.59% |
| wrap / mz / compress | frozen-c | -13.26% / -11.89% |
| wrap / mz / extract | frozen-c | -9.19% / -9.00% |
| wrap / mz / compress | newer-c | -7.35% / -7.33% |
| wrap / mz / extract | newer-c | +0.64% / +0.68% |
| tiny / mz / compress | previous-rust | +0.80% / -1.63% |
| tiny / mz / extract | previous-rust | +0.04% / +0.20% |
| tiny / mz / compress | frozen-c | -2.07% / -3.97% |
| tiny / mz / extract | frozen-c | +1.18% / -1.01% |
| tiny / mz / compress | newer-c | +3.31% / +6.09% |
| tiny / mz / extract | newer-c | +2.77% / +7.01% |
| heavy / mz / compress | previous-rust | -1.82% / -1.97% |
| heavy / mz / extract | previous-rust | +5.06% / +5.19% |
| heavy / mz / compress | frozen-c | -7.89% / -8.68% |
| heavy / mz / extract | frozen-c | -10.42% / -10.74% |
| heavy / mz / compress | newer-c | -7.23% / -7.49% |
| heavy / mz / extract | newer-c | +2.72% / +3.04% |
| normal / m1 / compress | previous-rust | -0.05% / +0.03% |
| normal / m1 / extract | previous-rust | -0.23% / -0.18% |
| normal / m1 / compress | frozen-c | -25.31% / -25.52% |
| normal / m1 / extract | frozen-c | -10.73% / -11.36% |
| normal / m1 / compress | newer-c | -20.08% / -20.40% |
| normal / m1 / extract | newer-c | -8.38% / -8.77% |
| normal / mx / compress | previous-rust | +0.92% / +0.90% |
| normal / mx / extract | previous-rust | +0.47% / +0.38% |
| normal / mx / compress | frozen-c | -48.34% / -48.71% |
| normal / mx / extract | frozen-c | -4.01% / -4.05% |
| normal / mx / compress | newer-c | -13.18% / -13.33% |
| normal / mx / extract | newer-c | -3.23% / -3.31% |

### words-control-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mz / compress | previous-rust | -1.06% / -0.85% |
| normal / mz / extract | previous-rust | +0.46% / +0.42% |
| large / mz / compress | previous-rust | -2.33% / -2.44% |
| large / mz / extract | previous-rust | -1.19% / -1.17% |
| repetitive / mz / compress | previous-rust | -9.43% / -14.09% |
| repetitive / mz / extract | previous-rust | -0.60% / -0.77% |
| random / mz / compress | previous-rust | +2.68% / +0.91% |
| random / mz / extract | previous-rust | +0.00% / +0.29% |
| wrap / mz / compress | previous-rust | -1.78% / -1.85% |
| wrap / mz / extract | previous-rust | +0.39% / +0.22% |
| tiny / mz / compress | previous-rust | +0.49% / +1.06% |
| tiny / mz / extract | previous-rust | -0.30% / +1.14% |
| heavy / mz / compress | previous-rust | -1.46% / -1.45% |
| heavy / mz / extract | previous-rust | -3.96% / -3.49% |
| normal / m1 / compress | previous-rust | -0.55% / -0.71% |
| normal / m1 / extract | previous-rust | +0.22% / +0.12% |
| normal / mx / compress | previous-rust | +0.07% / +0.14% |
| normal / mx / extract | previous-rust | -0.89% / -0.83% |
| repetitive-large / mz / compress | previous-rust | -29.25% / -31.07% |
| repetitive-large / mz / extract | previous-rust | -0.33% / -0.28% |

### vector-confirm-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mz / compress | previous-rust | -1.72% / -1.81% |
| normal / mz / extract | previous-rust | +0.82% / +0.63% |
| large / mz / compress | previous-rust | -0.99% / -0.96% |
| large / mz / extract | previous-rust | +1.38% / +1.36% |
| repetitive / mz / compress | previous-rust | -9.56% / -12.03% |
| repetitive / mz / extract | previous-rust | +2.04% / +2.19% |
| repetitive-large / mz / compress | previous-rust | -27.27% / -28.94% |
| repetitive-large / mz / extract | previous-rust | -0.60% / -0.58% |
| wrap / mz / compress | previous-rust | -0.74% / -0.94% |
| wrap / mz / extract | previous-rust | -0.82% / -0.82% |
| heavy / mz / compress | previous-rust | -1.22% / -1.08% |
| heavy / mz / extract | previous-rust | +2.22% / +2.43% |

### vector-words-comparison-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| large / mz / compress | words-rust | +0.51% / +0.41% |
| large / mz / extract | words-rust | +0.55% / +0.63% |
| repetitive-large / mz / compress | words-rust | +2.68% / +2.87% |
| repetitive-large / mz / extract | words-rust | +17.09% / +1.50% |
| heavy / mz / compress | words-rust | +0.65% / +0.02% |
| heavy / mz / extract | words-rust | +2.40% / +2.56% |

### words-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mz / compress | previous-rust | -1.08% / -1.59% |
| normal / mz / extract | previous-rust | -0.56% / -0.98% |
| normal / mz / compress | frozen-c | -38.82% / -40.02% |
| normal / mz / extract | frozen-c | +5.70% / +5.35% |
| normal / mz / compress | newer-c | -36.47% / -37.98% |
| normal / mz / extract | newer-c | +4.56% / +4.98% |
| large / mz / compress | previous-rust | -1.09% / -1.07% |
| large / mz / extract | previous-rust | -0.60% / -0.61% |
| large / mz / compress | frozen-c | -35.22% / -35.37% |
| large / mz / extract | frozen-c | +1.09% / +1.10% |
| large / mz / compress | newer-c | -35.53% / -35.57% |
| large / mz / extract | newer-c | +2.04% / +2.06% |
| repetitive / mz / compress | previous-rust | -10.89% / -13.06% |
| repetitive / mz / extract | previous-rust | -1.05% / +0.16% |
| repetitive / mz / compress | frozen-c | -27.08% / -36.17% |
| repetitive / mz / extract | frozen-c | -16.00% / -22.37% |
| repetitive / mz / compress | newer-c | -23.04% / -29.09% |
| repetitive / mz / extract | newer-c | -18.70% / -23.18% |
| random / mz / compress | previous-rust | -2.25% / -2.44% |
| random / mz / extract | previous-rust | -0.87% / -0.10% |
| random / mz / compress | frozen-c | -69.73% / -72.99% |
| random / mz / extract | frozen-c | -2.49% / -2.42% |
| random / mz / compress | newer-c | -69.22% / -72.98% |
| random / mz / extract | newer-c | -4.29% / -5.51% |
| wrap / mz / compress | previous-rust | -1.59% / -1.43% |
| wrap / mz / extract | previous-rust | -0.50% / -0.33% |
| wrap / mz / compress | frozen-c | -14.28% / -14.50% |
| wrap / mz / extract | frozen-c | -11.33% / -11.82% |
| wrap / mz / compress | newer-c | -3.00% / -2.54% |
| wrap / mz / extract | newer-c | -1.56% / -1.67% |
| tiny / mz / compress | previous-rust | +0.95% / -1.89% |
| tiny / mz / extract | previous-rust | -1.98% / +1.43% |
| tiny / mz / compress | frozen-c | -6.23% / -5.72% |
| tiny / mz / extract | frozen-c | -1.04% / -2.88% |
| tiny / mz / compress | newer-c | +3.13% / +7.70% |
| tiny / mz / extract | newer-c | +3.28% / +6.51% |
| heavy / mz / compress | previous-rust | -0.46% / -0.64% |
| heavy / mz / extract | previous-rust | +3.18% / +3.34% |
| heavy / mz / compress | frozen-c | -9.21% / -9.50% |
| heavy / mz / extract | frozen-c | -9.81% / -9.78% |
| heavy / mz / compress | newer-c | -6.51% / -7.22% |
| heavy / mz / extract | newer-c | -0.78% / -0.97% |
| normal / m1 / compress | previous-rust | -0.64% / -0.57% |
| normal / m1 / extract | previous-rust | +0.84% / +0.64% |
| normal / m1 / compress | frozen-c | -25.59% / -25.99% |
| normal / m1 / extract | frozen-c | -10.03% / -10.71% |
| normal / m1 / compress | newer-c | -20.74% / -21.05% |
| normal / m1 / extract | newer-c | -8.24% / -8.56% |
| normal / mx / compress | previous-rust | +0.55% / +0.56% |
| normal / mx / extract | previous-rust | +0.16% / +0.19% |
| normal / mx / compress | frozen-c | -48.81% / -49.07% |
| normal / mx / extract | frozen-c | -5.09% / -5.08% |
| normal / mx / compress | newer-c | -13.17% / -13.27% |
| normal / mx / extract | newer-c | -4.03% / -4.07% |
| repetitive-large / mz / compress | previous-rust | -28.67% / -30.71% |
| repetitive-large / mz / extract | previous-rust | -0.52% / -0.70% |
| repetitive-large / mz / compress | frozen-c | -55.07% / -57.30% |
| repetitive-large / mz / extract | frozen-c | -45.96% / -48.44% |
| repetitive-large / mz / compress | newer-c | -55.48% / -57.62% |
| repetitive-large / mz / extract | newer-c | -45.85% / -48.25% |

### words-confirm-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| heavy / mz / compress | previous-rust | -0.75% / -0.86% |
| heavy / mz / extract | previous-rust | -1.39% / -1.47% |

### Sizes, absolute times and memory

The structured evidence preserves every process RSS measurement, command, archive identity, raw pair and median. The table below uses the retained stage’s ordinary comparison with prior Rust. RSS is peak resident bytes per process, not dictionary allocation size.

| Input / mode / operation | Prior CPU (s) | Retained CPU (s) | Prior / retained RSS (MiB) | Archive bytes |
| --- | --- | --- | --- | --- |
| normal / mz / a | 0.024252 | 0.023866 | 8.47 / 8.47 | 264,278 |
| normal / mz / x | 0.039108 | 0.038723 | 9.14 / 9.16 | 264,278 |
| large / mz / a | 0.298913 | 0.295719 | 41.16 / 41.16 | 4,559,382 |
| large / mz / x | 0.479211 | 0.476280 | 26.39 / 26.41 | 4,559,382 |
| repetitive / mz / a | 0.004160 | 0.003616 | 8.59 / 8.59 | 198 |
| repetitive / mz / x | 0.003762 | 0.003768 | 7.34 / 7.36 | 198 |
| random / mz / a | 0.007491 | 0.007308 | 6.64 / 6.64 | 68,405 |
| random / mz / x | 0.016129 | 0.016113 | 6.03 / 6.05 | 68,405 |
| wrap / mz / a | 0.036646 | 0.036124 | 10.19 / 10.19 | 527,014 |
| wrap / mz / x | 0.053056 | 0.052881 | 7.00 / 7.02 | 527,014 |
| tiny / mz / a | 0.002436 | 0.002390 | 6.02 / 6.02 | 75 |
| tiny / mz / x | 0.002404 | 0.002439 | 5.95 / 5.97 | 75 |
| heavy / mz / a | 0.036395 | 0.036164 | 10.19 / 10.19 | 527,068 |
| heavy / mz / x | 0.053700 | 0.055493 | 9.00 / 9.02 | 527,068 |
| normal / m1 / a | 0.081402 | 0.080941 | 18.65 / 18.64 | 248,362 |
| normal / m1 / x | 0.027913 | 0.028092 | 6.34 / 6.38 | 248,362 |
| normal / mx / a | 0.165308 | 0.166237 | 28.89 / 28.89 | 220,067 |
| normal / mx / x | 0.136854 | 0.137115 | 26.00 / 26.02 | 220,067 |
| repetitive-large / mz / a | 0.031836 | 0.022060 | 38.06 / 38.06 | 955 |
| repetitive-large / mz / x | 0.023190 | 0.023028 | 23.98 / 24.00 | 955 |

## Correctness, review and checkpoints

Two new tests exercise 237,600 combinations of every mismatch position, tails around vector/word bounds, the 255-byte cap, zero/one/short distances and dictionary wrap. Constructed repeated input supplies known independent expected lengths; the test checks both raw and rank-valid lengths and accepted/rejected state. A separate 16,384-case frozen trace preserves returned positions/lengths, run/distance/previous-literal state, adjustment, seen counts, decision probabilities and exact range-coded bytes. Its 457,772 bytes were captured before changing production comparison; provenance is in the fixture manifest. Both tests first passed on the baseline in debug and release.

Each integrated variant passes 77 debug and 77 release core tests, formatting, all-target/all-feature Clippy, 91 affected modern LZP parity cases and all 219 available original archives (48 UHA02, 68 UHA03, 103 UHA04). Final release workspace validation passes 258 tests with two intentionally ignored child-process fixtures; the fresh completion gate passes 77 core tests. The entire 731-case modern corpus and full debug workspace suite were not rerun in this task. Deferred valid UHA03 method-78/79 acquisition remains deferred.

The first isolated profile build failed on an extra quote in generated diagnostic source. The initial candidate passed core tests but Clippy rejected test-only `% 2 == 0`; it was changed to `is_multiple_of(2)`. Failed source snapshots, logs and statuses remain preserved. Neither failure involved codec output.

Source review verifies all 238 Rust/Cargo files, with only `crates/uharc-core/src/shared/lzp/mod.rs` changed. Everything outside match comparison and its added tests is byte-for-byte preserved. Each chunk stops at the input cap, ring end and repeat-period end; a mismatch terminates immediately and a complete chunk makes positive progress. Author review found no unresolved correctness or scope issue. No delegated or independent review was performed.

The evidence audit checks 6,002 artifact identities, all raw sample logs, binary pins, input hashes, parity and legacy results, test source bindings and final CLI identity. The initial 1,319-file snapshot, implementation snapshots, binaries, profiles, failed attempts and per-case/per-pair resumable records are under `build/legacy-neon-15/`. `RESUME.md` records the current stage. All previous task artifacts remain intact.

## Reproduction

The [structured evidence](legacy-neon-15.json) embeds scripts, source probes, source hashes, disassembly, the working patch and all measurements. Local resumable entry points are:

```sh
python3 build/legacy-neon-15/switch-stage.py words
python3 build/legacy-neon-15/validate-stage.py words
python3 build/legacy-neon-15/benchmark-stage.py words
```

Use `common.py`’s pinned offline Cargo environment. Each implementation checkpoint precedes long tests; status files bind validation to source hashes and logs. Completed timing pairs are reused only for their pinned binaries. The final source snapshot and commit complete this task. Task 16 has not started.
