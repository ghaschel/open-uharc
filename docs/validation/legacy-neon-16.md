# Legacy/NEON task 16 — RLE literal-boundary scanning

Date: 2026-11-30. Task 16 complete; task 17 pending.

Reject the RLE vector-scanning integrations and retain the existing eight-byte detector.
The detached NEON predicate is correct and reduces long-kernel CPU time by about 37%,
but archive gains are limited: the outlined version uses 3.61–5.48% less CPU on 4 MiB
ordinary literals and 4.36% less on 16 MiB. Mixed-data changes stay around 0–1.3%, while
a 4 MiB escape-heavy confirmation costs 5.56% more CPU. These workload-dependent and
inconsistent results do not justify the additional code and call boundaries. Two
independent tests and all experimental evidence remain; no production performance change
is retained.

The first guarded integration costs 8.70% more CPU on escape-heavy compression.
Outlining the longer suffix improves that comparison, but its previous-Rust results vary
from −0.39% to +5.56% on 4 MiB; the 16 MiB control is neutral (−0.02%). This does not
establish a consistent escape-heavy regression or improvement, and the neutral larger
result does not erase the unfavorable 4 MiB pass. The 12 MiB mixed-corpus CPU changes
are −1.32% then −1.25%; the 768 KiB mixed input costs +0.24% then +0.81%. Short-run
changes are +0.82–1.09%. All measurements, including unrelated decoding-control
variation, remain visible. The final executable is restored byte-for-byte to the
previous accepted Rust build.

Only RLE literal-boundary scanning was evaluated. Run-length counting, token splitting,
escape rotation, the decoder, allocations, progress reporting and public APIs remain
unchanged. Two independent tests remain. No unsafe code, dependency, CPU dispatch or
workflow change is introduced. Results apply to native Apple M3 Max.

## Method and identities

Base `d2964fc53c29e84b6dc1231dd3907e1bc728ed60`, branch `codex/legacy-neon-experiments`.
The requested task-15 push was verified before task 16 began, with GitHub Actions
disabled before and after. This task has its own local commit and is not automatically
pushed.

Ordinary Rust 1.98.1 / LLVM 22.1.8 release, thin LTO, one codegen unit, no native flags
or PGO. Newer C remains separately pinned at upstream
`dde87c26501855069580ea44359b00519f9e4eaf`.

| Executable | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | 1d3b37e32d412f99c172e73eee2afa63d1c0377c2fdb46986ba4272997add0bc | 1418896 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| guard | b5e7ab54b411eed4fca6a0ecb9aa44d8fd294131e7cda1f25686e87dfb6e2e14 | 1418960 |
| outlined | 3e7683d60e3efcac1cb95a59ba6a256cc43559f3d6649f12bad820cf18ceb999 | 1419056 |
| final Rust | 1d3b37e32d412f99c172e73eee2afa63d1c0377c2fdb46986ba4272997add0bc | 1418896 |

Each comparison excludes one warmup per binary and uses eight alternating measured
pairs. Builds, tests and profiles do not overlap timing. Child-process wall/CPU times
and peak RSS are retained; cleanup and byte/tree verification happen outside timing.
Negative values mean less time, calculated as `100 * (candidate/reference - 1)`, rather
than throughput percentages. Tables show **elapsed / CPU**.

The evidence contains 156 archive comparisons and 175 kernel comparisons. Kernel
iteration counts are `(32,000,000 / max(input_length, 1)).clamp(10,000, 1,000,000)`,
with black-boxed arguments and independently checked results. Short-prefix kernel cases
include substantial process overhead; archive controls decide retention.

## Profiles and generated code

An isolated baseline copy profiles eight distributions. Its archives all extract to
independently hashed input trees using the pinned previous Rust CLI. Sampled spans
include instrumentation and are not ordinary throughput measurements.

| Input | Literal scans | Stop before eight bytes | At least 128 bytes |
| --- | --- | --- | --- |
| normal | 11,206 | 48.07% | 785 |
| large | 130,472 | 43.65% | 14,919 |
| literal-large | 64 | 0.00% | 64 |
| random-large | 32,064 | 5.79% | 12,288 |
| escape-heavy | 2,097,152 | 100.00% | 0 |
| short-runs | 524,352 | 100.00% | 0 |
| repetitive | 14 | 0.00% | 14 |
| tiny | 1 | 100.00% | 0 |

The existing eight-byte detector uses three overlapping u64 loads and zero-byte tests to
find either escape marker or a three-byte run. It resolves an exact boundary byte by
byte and looks two bytes beyond the reporting limit when the input permits. The baseline
kernel has 75 disassembly lines and no packed-vector instructions; this does not
characterize unrelated work in the complete encoder.

The first intended vector fold uses short-circuit predicates and compiles to scalar
branches (360 lines, or 397 with the early-word guard). It costs 357–369% more CPU on
the 65,536-byte literal kernel. Replacing short-circuit predicates with bitwise Boolean
operations enables only partial vectorization: the compiler merges overlapping loads and
extracts scalar tail lanes. Those variants still cost 81–83% more CPU; an inlined
mapped-array variant costs about 91% more.

A detached fixed-array predicate keeps the three overlapping views opaque to the
optimizer. Its actual release CLI helper has 21 instructions, including four `cmeq.16b`,
`and.16b`, `orr.16b` and `umaxv.16b`. Long kernel CPU time improves about 37%. One
integrated variant keeps the original first-word detector, then scans sixteen bytes at a
time. A second also outlines the longer suffix to keep the frequent short-prefix path
small. Both retain the existing word and byte tails. The same bounded predicate supplies
both; archive behavior separates their effects.

| Input length / first boundary / kind | Detached, CPU | Guarded detached, CPU | Inlined mapped array, CPU |
| --- | --- | --- | --- |
| 1024 / 1 / 0 | +3.90% | +0.69% | +3.64% |
| 1024 / 7 / 0 | +4.11% | -0.22% | +5.16% |
| 1024 / 15 / 0 | +3.50% | +3.64% | +5.56% |
| 1024 / 31 / 1 | +1.45% | +2.07% | +6.58% |
| 1024 / 1024 / 0 | -24.07% | -24.31% | +56.81% |
| 7 / 7 / 0 | +6.08% | +12.71% | +7.16% |
| 16 / 16 / 0 | +5.03% | +7.28% | +4.98% |
| 33 / 33 / 0 | -3.45% | -1.22% | +13.37% |
| 255 / 255 / 0 | -25.14% | -25.37% | +40.73% |
| 65536 / 65536 / 0 | -36.82% | -36.78% | +90.89% |

Kind 0 inserts an escape marker; kind 1 inserts a run, truncated at the input end. A
boundary equal to input length means a clean literal span. All 175 kernel comparisons,
including the slower formulations, remain in the evidence.

## Archive measurements

`normal` and `large` are twelve Silesia prefixes of 64 KiB and 1 MiB per file (768 KiB
and 12 MiB total). Additional 4 MiB controls contain alternating ordinary literals,
deterministic random bytes, rotating escapes interleaved with literals, short runs, or
one long run. A one-byte input and the existing 896 KiB repetitive input remain
controls. The final size check repeats the literal and escape-heavy inputs to 16 MiB.
Unchanged ALZ `m1` and LZP `mz` cover other codecs.

Before timing, every selected workload is compressed and extracted by all four
executables, with candidate/reference cross-extraction and independent expected-tree
checks. Both Rust versions equal frozen C after normalization of only the 39-byte
header’s creation timestamp, seed and dependent checksum. All reference preflights pass,
including newer C. Compression uses `--metadata=off` except newer C, which does not
support that option.

### guard-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mr / compress | previous-rust | -3.34% / -3.89% |
| normal / mr / extract | previous-rust | +1.58% / -1.02% |
| normal / mr / compress | frozen-c | -17.49% / -19.90% |
| normal / mr / extract | frozen-c | +6.98% / +9.48% |
| normal / mr / compress | newer-c | +6.11% / +11.29% |
| normal / mr / extract | newer-c | +22.22% / +31.02% |
| large / mr / compress | previous-rust | -1.28% / -1.93% |
| large / mr / extract | previous-rust | +7.62% / +1.63% |
| large / mr / compress | frozen-c | -51.01% / -54.51% |
| large / mr / extract | frozen-c | -10.19% / -17.88% |
| large / mr / compress | newer-c | -39.34% / -43.55% |
| large / mr / extract | newer-c | -13.15% / -14.77% |
| literal-large / mr / compress | previous-rust | -4.53% / -4.66% |
| literal-large / mr / extract | previous-rust | +1.00% / +0.79% |
| literal-large / mr / compress | frozen-c | -50.99% / -58.10% |
| literal-large / mr / extract | frozen-c | -19.77% / -26.10% |
| literal-large / mr / compress | newer-c | -41.37% / -47.79% |
| literal-large / mr / extract | newer-c | -19.99% / -24.12% |
| random-large / mr / compress | previous-rust | -1.47% / -1.84% |
| random-large / mr / extract | previous-rust | +5.66% / +1.21% |
| random-large / mr / compress | frozen-c | -47.42% / -53.84% |
| random-large / mr / extract | frozen-c | -20.61% / -25.71% |
| random-large / mr / compress | newer-c | -37.66% / -43.77% |
| random-large / mr / extract | newer-c | -17.43% / -23.46% |
| escape-heavy / mr / compress | previous-rust | +8.25% / +8.70% |
| escape-heavy / mr / extract | previous-rust | -0.51% / -0.41% |
| escape-heavy / mr / compress | frozen-c | +65.13% / +74.99% |
| escape-heavy / mr / extract | frozen-c | +17.20% / +21.16% |
| escape-heavy / mr / compress | newer-c | +86.90% / +101.36% |
| escape-heavy / mr / extract | newer-c | +21.24% / +24.74% |
| short-runs / mr / compress | previous-rust | +1.10% / +0.63% |
| short-runs / mr / extract | previous-rust | -2.30% / -1.94% |
| short-runs / mr / compress | frozen-c | +15.27% / +16.25% |
| short-runs / mr / extract | frozen-c | +22.57% / +27.37% |
| short-runs / mr / compress | newer-c | +26.60% / +30.84% |
| short-runs / mr / extract | newer-c | +26.35% / +32.40% |
| long-runs / mr / compress | previous-rust | -1.31% / +0.53% |
| long-runs / mr / extract | previous-rust | +4.80% / +2.87% |
| long-runs / mr / compress | frozen-c | -0.97% / +1.29% |
| long-runs / mr / extract | frozen-c | -3.14% / -1.41% |
| long-runs / mr / compress | newer-c | +15.06% / +18.92% |
| long-runs / mr / extract | newer-c | +4.29% / +5.02% |
| tiny / mr / compress | previous-rust | -0.71% / -0.39% |
| tiny / mr / extract | previous-rust | -0.93% / -0.13% |
| tiny / mr / compress | frozen-c | +0.10% / -1.04% |
| tiny / mr / extract | frozen-c | -2.01% / +1.38% |
| tiny / mr / compress | newer-c | +3.50% / +9.03% |
| tiny / mr / extract | newer-c | +4.27% / +10.05% |
| repetitive / mr / compress | previous-rust | -0.66% / -0.10% |
| repetitive / mr / extract | previous-rust | +0.53% / +0.73% |
| repetitive / mr / compress | frozen-c | -25.27% / -33.94% |
| repetitive / mr / extract | frozen-c | -8.09% / -12.01% |
| repetitive / mr / compress | newer-c | -16.47% / -24.11% |
| repetitive / mr / extract | newer-c | -2.87% / -4.02% |
| normal / m1 / compress | previous-rust | +0.04% / +0.38% |
| normal / m1 / extract | previous-rust | -0.98% / -0.77% |
| normal / m1 / compress | frozen-c | -25.59% / -25.92% |
| normal / m1 / extract | frozen-c | -9.49% / -10.05% |
| normal / m1 / compress | newer-c | -20.21% / -20.58% |
| normal / m1 / extract | newer-c | -7.37% / -7.71% |
| normal / mz / compress | previous-rust | -0.86% / -0.64% |
| normal / mz / extract | previous-rust | -0.75% / -0.45% |
| normal / mz / compress | frozen-c | -39.40% / -40.72% |
| normal / mz / extract | frozen-c | +5.53% / +5.40% |
| normal / mz / compress | newer-c | -36.49% / -37.99% |
| normal / mz / extract | newer-c | +6.56% / +6.50% |

### outlined-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mr / compress | previous-rust | -0.51% / +0.24% |
| normal / mr / extract | previous-rust | +0.16% / +0.72% |
| normal / mr / compress | frozen-c | -15.65% / -19.17% |
| normal / mr / extract | frozen-c | +8.72% / +8.74% |
| normal / mr / compress | newer-c | +7.22% / +9.59% |
| normal / mr / extract | newer-c | +23.51% / +29.07% |
| large / mr / compress | previous-rust | -1.43% / -1.32% |
| large / mr / extract | previous-rust | -0.21% / -0.53% |
| large / mr / compress | frozen-c | -51.51% / -54.85% |
| large / mr / extract | frozen-c | -13.96% / -15.57% |
| large / mr / compress | newer-c | -35.11% / -43.87% |
| large / mr / extract | newer-c | -12.42% / -14.76% |
| literal-large / mr / compress | previous-rust | -2.35% / -5.48% |
| literal-large / mr / extract | previous-rust | +0.40% / -0.92% |
| literal-large / mr / compress | frozen-c | -51.23% / -58.09% |
| literal-large / mr / extract | frozen-c | -19.77% / -25.74% |
| literal-large / mr / compress | newer-c | -41.18% / -48.44% |
| literal-large / mr / extract | newer-c | -18.87% / -22.74% |
| random-large / mr / compress | previous-rust | -0.52% / -0.59% |
| random-large / mr / extract | previous-rust | -0.60% / -0.51% |
| random-large / mr / compress | frozen-c | -46.83% / -53.32% |
| random-large / mr / extract | frozen-c | -16.42% / -22.99% |
| random-large / mr / compress | newer-c | -37.66% / -43.52% |
| random-large / mr / extract | newer-c | -20.93% / -24.71% |
| escape-heavy / mr / compress | previous-rust | -0.39% / -0.39% |
| escape-heavy / mr / extract | previous-rust | +0.48% / +1.12% |
| escape-heavy / mr / compress | frozen-c | +54.64% / +62.65% |
| escape-heavy / mr / extract | frozen-c | +22.30% / +22.18% |
| escape-heavy / mr / compress | newer-c | +72.51% / +86.16% |
| escape-heavy / mr / extract | newer-c | +20.03% / +25.44% |
| short-runs / mr / compress | previous-rust | +2.07% / +1.09% |
| short-runs / mr / extract | previous-rust | +1.53% / +0.77% |
| short-runs / mr / compress | frozen-c | +12.65% / +14.34% |
| short-runs / mr / extract | frozen-c | +20.52% / +26.16% |
| short-runs / mr / compress | newer-c | +26.84% / +32.21% |
| short-runs / mr / extract | newer-c | +22.53% / +30.30% |
| long-runs / mr / compress | previous-rust | -3.14% / -1.19% |
| long-runs / mr / extract | previous-rust | -1.86% / -1.82% |
| long-runs / mr / compress | frozen-c | +0.67% / +0.60% |
| long-runs / mr / extract | frozen-c | -1.95% / +0.26% |
| long-runs / mr / compress | newer-c | +12.09% / +15.81% |
| long-runs / mr / extract | newer-c | +7.21% / +9.87% |
| tiny / mr / compress | previous-rust | +0.17% / -1.49% |
| tiny / mr / extract | previous-rust | -1.06% / +0.23% |
| tiny / mr / compress | frozen-c | +1.32% / +0.60% |
| tiny / mr / extract | frozen-c | -0.87% / +1.73% |
| tiny / mr / compress | newer-c | +5.89% / +9.49% |
| tiny / mr / extract | newer-c | +4.54% / +12.79% |
| repetitive / mr / compress | previous-rust | -0.88% / -0.99% |
| repetitive / mr / extract | previous-rust | +3.57% / +1.26% |
| repetitive / mr / compress | frozen-c | -25.21% / -35.11% |
| repetitive / mr / extract | frozen-c | -6.26% / -8.76% |
| repetitive / mr / compress | newer-c | -13.05% / -21.09% |
| repetitive / mr / extract | newer-c | -1.87% / -3.92% |
| normal / m1 / compress | previous-rust | -0.56% / -0.35% |
| normal / m1 / extract | previous-rust | +0.80% / +0.35% |
| normal / m1 / compress | frozen-c | -25.43% / -25.76% |
| normal / m1 / extract | frozen-c | -9.99% / -10.47% |
| normal / m1 / compress | newer-c | -20.69% / -20.75% |
| normal / m1 / extract | newer-c | -6.40% / -7.05% |
| normal / mz / compress | previous-rust | -0.50% / -0.38% |
| normal / mz / extract | previous-rust | +0.11% / +0.29% |
| normal / mz / compress | frozen-c | -39.18% / -40.88% |
| normal / mz / extract | frozen-c | +2.03% / +2.56% |
| normal / mz / compress | newer-c | -36.19% / -37.89% |
| normal / mz / extract | newer-c | +6.03% / +6.28% |

### outlined-confirm-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mr / compress | previous-rust | +0.85% / +0.81% |
| normal / mr / extract | previous-rust | -1.39% / +0.14% |
| large / mr / compress | previous-rust | -1.05% / -1.25% |
| large / mr / extract | previous-rust | +1.21% / +0.48% |
| literal-large / mr / compress | previous-rust | -2.84% / -3.61% |
| literal-large / mr / extract | previous-rust | -1.54% / -0.43% |
| random-large / mr / compress | previous-rust | +0.44% / +0.25% |
| random-large / mr / extract | previous-rust | +0.91% / +0.78% |
| escape-heavy / mr / compress | previous-rust | +5.18% / +5.56% |
| escape-heavy / mr / extract | previous-rust | +3.83% / +1.18% |
| short-runs / mr / compress | previous-rust | +0.38% / +0.82% |
| short-runs / mr / extract | previous-rust | +0.80% / +0.42% |

### outlined-guard-comparison-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mr / compress | guard-rust | +1.58% / +1.51% |
| normal / mr / extract | guard-rust | +3.39% / +4.13% |
| large / mr / compress | guard-rust | +0.15% / +0.93% |
| large / mr / extract | guard-rust | +1.18% / +0.75% |
| literal-large / mr / compress | guard-rust | -0.76% / -0.72% |
| literal-large / mr / extract | guard-rust | -0.43% / -0.05% |
| escape-heavy / mr / compress | guard-rust | -3.90% / -4.24% |
| escape-heavy / mr / extract | guard-rust | -0.02% / +0.50% |

### outlined-scale-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| literal-16m / mr / compress | previous-rust | -5.20% / -4.36% |
| literal-16m / mr / extract | previous-rust | +5.41% / -0.99% |
| escape-16m / mr / compress | previous-rust | -0.31% / -0.02% |
| escape-16m / mr / extract | previous-rust | +4.96% / +0.24% |

### Absolute times, sizes and memory

The following values are from the outlined candidate’s primary comparison with previous
Rust. They describe the experiment, not a separate performance claim. Every raw RSS
value, timing, archive hash, command and verification result is preserved in the
structured evidence.

| Input / mode / operation | Prior CPU (s) | Candidate CPU (s) | Prior / candidate RSS (MiB) | Archive bytes |
| --- | --- | --- | --- | --- |
| normal / mr / a | 0.004162 | 0.004172 | 7.55 / 7.56 | 719,339 |
| normal / mr / x | 0.005068 | 0.005104 | 6.67 / 6.69 | 719,339 |
| large / mr / a | 0.015535 | 0.015330 | 41.61 / 41.62 | 11,989,031 |
| large / mr / x | 0.013828 | 0.013755 | 29.44 / 29.45 | 11,989,031 |
| literal-large / mr / a | 0.005561 | 0.005256 | 18.05 / 18.06 | 4,194,373 |
| literal-large / mr / x | 0.004912 | 0.004867 | 13.98 / 14.00 | 4,194,373 |
| random-large / mr / a | 0.005860 | 0.005826 | 18.06 / 18.08 | 4,226,438 |
| random-large / mr / x | 0.005151 | 0.005125 | 14.00 / 14.02 | 4,226,438 |
| escape-heavy / mr / a | 0.021699 | 0.021614 | 20.05 / 20.06 | 6,291,525 |
| escape-heavy / mr / x | 0.009603 | 0.009711 | 15.98 / 16.00 | 6,291,525 |
| short-runs / mr / a | 0.012900 | 0.013040 | 17.55 / 17.56 | 3,670,085 |
| short-runs / mr / x | 0.008730 | 0.008796 | 13.48 / 13.50 | 3,670,085 |
| long-runs / mr / a | 0.005748 | 0.005679 | 14.05 / 14.06 | 392 |
| long-runs / mr / x | 0.004206 | 0.004129 | 9.95 / 9.97 | 392 |
| tiny / mr / a | 0.002345 | 0.002310 | 5.98 / 6.00 | 70 |
| tiny / mr / x | 0.002417 | 0.002422 | 5.94 / 5.95 | 70 |
| repetitive / mr / a | 0.002925 | 0.002896 | 7.81 / 7.83 | 917,573 |
| repetitive / mr / x | 0.003222 | 0.003263 | 6.84 / 6.86 | 917,573 |
| normal / m1 / a | 0.080881 | 0.080595 | 18.64 / 18.64 | 248,362 |
| normal / m1 / x | 0.027713 | 0.027811 | 6.38 / 6.38 | 248,362 |
| normal / mz / a | 0.024385 | 0.024292 | 8.47 / 8.48 | 264,278 |
| normal / mz / x | 0.038478 | 0.038590 | 9.16 / 9.17 | 264,278 |

## Validation and source review

The new source-local test covers all 256 escape values, input alignments, every event
position for lengths 0–34 and 63–66, truncated three-byte patterns and exact tails. Its
independent marker search and three-byte windows supply 2,660,352 prefix checks; another
768 checks cover reporting and token limits around 65,535/65,536. The new integration
test compares complete bytes to an independent token-by-token format oracle on 104 mixed
escape/run/split cases, round-trips every output and checks progress endpoints. Existing
progress, exact-token and long-run tests remain. Both new tests first pass on the
unmodified production baseline in debug and release.

Both integrated candidates pass 78 debug and 78 release core tests, all five RLE encoder
integration tests in both profiles, formatting, workspace/all-target/all-feature Clippy,
all 71 affected modern RLE parity cases and all 219 available original legacy archives
(48 UHA02, 68 UHA03, 103 UHA04). Final release workspace validation passes 260 tests,
with two intentionally ignored child-process fixtures; the fresh completion gate passes
78 core tests. The entire 731-case modern corpus and full debug workspace suite were not
rerun. Deferred valid UHA03 method-78/79 acquisition remains deferred.

After the decision, both production RLE functions and helpers are restored with fresh
source mtimes. The final baseline-with-tests source passes a fresh debug core/RLE
integration run, formatting, Clippy, release build, full release workspace suite and
completion gate. Its CLI SHA-256 exactly equals the pre-task binary; the production
portion of rle.rs is byte-for-byte identical to the base commit.

Source review verifies all 238 Rust/Cargo files. Only
`crates/uharc-core/src/encoders/rle.rs` and `crates/uharc-core/tests/rle_encode.rs`
differ. Run counting, token emission/splitting, progress and context handling are
byte-for-byte preserved. Every vector view is bounded by `length + 18 <= input.len()`
and sixteen candidate bytes within the reporting limit. Exact scalar resolution
preserves the first marker or run start. Author review found no unresolved correctness
or scope issue. No delegated or independent review was performed.

The evidence audit verifies 7,670 artifact identities, source-bound test statuses,
binary pins, input hashes, raw timing logs and medians, parity and legacy results, plus
final CLI identity. The initial 1,323-file snapshot, implementation snapshots,
validation checkpoints, profiles, all probe variants and per-case/per-pair resumable
records remain under `build/legacy-neon-16/`. `RESUME.md` records the final state.
Previous task artifacts are preserved; GitHub Actions remain disabled.

## Reproduction

The [structured evidence](legacy-neon-16.json) embeds reproduction scripts, source
probes, compiler/source/binary identities, assembly and all samples. The local runner
uses `common.py`’s pinned offline Cargo environment. Source snapshots precede long
tests; validation is reused only when command, source and log hashes match. Timing pairs
are tied to exact binary hashes. `validate-stage.py STAGE` and `benchmark-stage.py STAGE
LABEL` support the saved `guard` and `outlined` experiments and their selections.
Restore the matching immutable implementation snapshot with fresh source mtimes before a
replay; preserve existing checkpoints rather than overwriting them.

Task 16 ends here. Run-length counting is reserved for task 17.
