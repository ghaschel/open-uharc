# Legacy/NEON task 17 — RLE run-length counting

Date: 2026-11-30. Task 17 complete; task 18 pending.

Retain guarded eight-byte RLE run counting. Compared with the preceding Rust build,
compression uses 26.07–26.26% less CPU on a 4 MiB run and 34.95–35.41% less on a 16 MiB
run. Runs of 16/64 bytes improve 5.94–6.10% / 19.66–20.46%; split-boundary runs improve
21.53–23.08%. Exact output, token splitting and progress events are preserved. The NEON
candidate is correct but is not retained: direct comparison gives only 1.77% less CPU on
the 16 MiB run while costing 5.29% more on escape-heavy input.

Short-run compression uses 2.25–2.60% less CPU. Escape-heavy compression improves
7.11–9.97%, but these inputs never reach the new bulk scanner; that measured change
belongs to the surrounding generated code and timing conditions, not the chunk-counting
mechanism. Mixed-data changes are small and provisional: the 12 MiB input improves
1.00–1.29%, while the 768 KiB input varies from −2.86% to +0.12%. The initial one-byte
+12.56% CPU result does not recur (+0.02% in confirmation); its first absolute cost was
about 0.43 ms. Unchanged decoding controls also vary, including a +2.80% runs64 CPU
observation that becomes −0.38% in confirmation, and wider elapsed-only noise. All
unfavorable samples remain visible. No decoder speedup is claimed. Archive bytes are
exact, no allocation is added, and the retained CLI stays 1,418,896 bytes, equal in size
to the baseline.

## Scope and method

Only the RLE encoder run counter changes in this experiment. The literal scanner from
task 16, token splitting, escape rotation, allocations, context API and decoder remain
byte-for-byte unchanged. Safe bounded slices preserve the core no-unsafe policy. There
are no dependency, dispatch, workflow or public API changes. Results describe native
Apple M3 Max, not other architectures.

Base `33a613a7a477146d20e929d99d1f689d792303a8`, branch `codex/legacy-neon-experiments`.
The user-requested task-16 push was verified before starting task 17, with GitHub
Actions disabled before and after. Task 17 is committed separately and is not
automatically pushed.

Ordinary Rust 1.98.1 / LLVM 22.1.8 release uses thin LTO and one codegen unit, with no
native flags or PGO. Newer C is separately pinned to upstream
`dde87c26501855069580ea44359b00519f9e4eaf`.

| Executable | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | 1d3b37e32d412f99c172e73eee2afa63d1c0377c2fdb46986ba4272997add0bc | 1418896 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| words | 9a66faeff47557a3edafd918db12b6c4b6ffb7eb09158ddaa294eb0e5633fe40 | 1418896 |
| vector | a8472db0d82be65b3563231450b691f585e744df721a0e552654b957cac44d96 | 1418976 |
| final Rust | 9a66faeff47557a3edafd918db12b6c4b6ffb7eb09158ddaa294eb0e5633fe40 | 1418896 |

Every comparison excludes one warmup per binary/operation and contains eight alternating
measured pairs. Builds, tests and profiles are serialized with timings. Raw
child-process wall time, CPU time, peak RSS, archive size and verification are
preserved. Cleanup and tree/hash verification happen outside timing. Negative changes
mean less time: `100 * (candidate/reference - 1)`. They are not throughput percentages.

The evidence contains 240 archive comparisons and 48 kernel comparisons. Short process
measurements can be dominated by launch overhead; differences around 1–2% remain
provisional.

## Profiles and generated code

An isolated baseline encoder profiles eleven distributions. All diagnostic archives
extract to independent expected input hashes. Span timing includes instrumentation and
must not be interpreted as ordinary release throughput. Run counts show why a short
scalar path matters:

| Input | Counted runs | Under 8 bytes | At least 65,535 bytes |
| --- | --- | --- | --- |
| normal | 22,740 | 95.47% | 0 |
| large | 263,630 | 96.81% | 0 |
| literal-large | 64 | 100.00% | 0 |
| random-large | 64,385 | 100.00% | 0 |
| escape-heavy | 4,194,304 | 100.00% | 0 |
| short-runs | 1,048,640 | 100.00% | 0 |
| long-runs | 1 | 0.00% | 1 |
| runs16 | 262,144 | 0.00% | 0 |
| runs64 | 65,536 | 0.00% | 0 |
| split-runs | 59 | 32.20% | 32 |
| tiny | 1 | 100.00% | 0 |

The initial seven successful match increments stay scalar with the original progress
check. Once eight run bytes match, the helper scans only up to the next reporting
position or the input end. A callback still fires before token emission. This preserves
the boundary corner case where the initial exclusive end already equals the reporting
position: no event occurs until another matching byte is consumed, possibly one byte
beyond that boundary.

The word candidate broadcasts the repeated byte into a u64, compares eight bytes at a
time, and resolves a mismatch using the trailing-zero count of a little-endian XOR. The
vector candidate folds sixteen byte differences and resolves the first nonzero lane with
ordered little-endian word loads. Remaining bytes are scalar. Every load is bounded by
the current reporting segment.

The standalone scalar and word counters contain no packed-vector operations. The
retained word path in the ordinary CLI also uses scalar integer loads/comparisons. The
vector probe and actual CLI run_prefix helper contain dup.16b, cmeq.16b, mvn.16b and
umaxv.16b, proving real NEON work. On the 65,536-byte kernel the word/vector variants
reduce CPU time by 63.62% / 68.76%; archive-level direct comparison supplies the
retention decision. Both integrations use the same initial scalar threshold and
reporting-segment bounds, isolating word versus vector chunk comparison.

Kernel probes use the same non-inlined function boundary and black-boxed arguments. The
independently checked prefix length is measured for `max(16,777,216 / (mismatch + 1),
256)` iterations per process, so early mismatches receive enough iterations. These
probes exclude the integration’s progress/token overhead. All 48 comparisons, including
short-input costs, remain in the evidence.

| Input length / mismatch / alignment | Word CPU change | Vector CPU change |
| --- | --- | --- |
| 1024 / 0 / 0 | +0.45% | +23.70% |
| 1024 / 7 / 0 | -56.31% | -50.06% |
| 1024 / 15 / 0 | -61.17% | -63.83% |
| 1024 / 31 / 1 | -57.47% | -64.90% |
| 1024 / 1024 / 0 | -63.00% | -69.78% |
| 7 / 7 / 0 | +5.83% | +6.46% |
| 16 / 16 / 0 | -45.36% | -53.81% |
| 33 / 33 / 0 | -57.16% | -58.81% |
| 255 / 255 / 0 | -64.53% | -66.60% |
| 65536 / 65536 / 0 | -63.62% | -68.76% |

## Archive measurements

`normal` and `large` contain twelve Silesia prefixes of 64 KiB and 1 MiB per file (768
KiB and 12 MiB total), covering text, executables, multimedia and mixed data. The 4 MiB
controls contain ordinary literals, deterministic random bytes, rotating escape bytes,
short runs, one long run, or alternating runs of 16/64 bytes. `long-runs16m` scales a
single run to 16 MiB. `split-runs` repeats runs of 65,534, 65,535, 65,536, 65,537 and
131,071 bytes with distinct two-byte separators. A one-byte input and 896 KiB repetitive
input are additional controls. ALZ `m1` and LZP `mz` are unchanged-code controls. The
71-case RLE parity gate includes method-specific option and solid/reset coverage; RLE
has no dictionary to wrap.

Before timing, each workload is compressed and extracted by all four executables,
cross-extracted with the candidate, and checked against the expected file tree. Both
Rust versions exactly match frozen C after normalizing only the 39-byte header
timestamp, seed and dependent checksum. Newer C validity is checked separately. All
selected reference preflights pass. Metadata is disabled except for newer C, which has
no matching option.

### words-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mr / compress | previous-rust | -2.80% / -2.86% |
| normal / mr / extract | previous-rust | +0.79% / +0.30% |
| normal / mr / compress | frozen-c | -15.03% / -19.08% |
| normal / mr / extract | frozen-c | +4.21% / +8.75% |
| normal / mr / compress | newer-c | +4.68% / +8.51% |
| normal / mr / extract | newer-c | +19.96% / +27.85% |
| large / mr / compress | previous-rust | -0.72% / -1.29% |
| large / mr / extract | previous-rust | -0.80% / -0.10% |
| large / mr / compress | frozen-c | -52.80% / -54.94% |
| large / mr / extract | frozen-c | -16.08% / -17.80% |
| large / mr / compress | newer-c | -39.99% / -43.19% |
| large / mr / extract | newer-c | -11.08% / -16.33% |
| literal-large / mr / compress | previous-rust | -0.52% / -0.14% |
| literal-large / mr / extract | previous-rust | -1.50% / -0.38% |
| literal-large / mr / compress | frozen-c | -49.06% / -56.15% |
| literal-large / mr / extract | frozen-c | -19.57% / -25.86% |
| literal-large / mr / compress | newer-c | -39.39% / -45.96% |
| literal-large / mr / extract | newer-c | -18.79% / -25.12% |
| random-large / mr / compress | previous-rust | +0.53% / +0.43% |
| random-large / mr / extract | previous-rust | -1.40% / -0.59% |
| random-large / mr / compress | frozen-c | -47.61% / -53.88% |
| random-large / mr / extract | frozen-c | -20.28% / -24.74% |
| random-large / mr / compress | newer-c | -36.33% / -43.49% |
| random-large / mr / extract | newer-c | -19.68% / -24.22% |
| escape-heavy / mr / compress | previous-rust | -8.89% / -9.97% |
| escape-heavy / mr / extract | previous-rust | +1.88% / +0.13% |
| escape-heavy / mr / compress | frozen-c | +37.26% / +48.94% |
| escape-heavy / mr / extract | frozen-c | +17.92% / +21.72% |
| escape-heavy / mr / compress | newer-c | +61.49% / +71.72% |
| escape-heavy / mr / extract | newer-c | +15.58% / +20.35% |
| short-runs / mr / compress | previous-rust | -3.39% / -2.60% |
| short-runs / mr / extract | previous-rust | -0.70% / +1.95% |
| short-runs / mr / compress | frozen-c | +10.86% / +13.14% |
| short-runs / mr / extract | frozen-c | +21.22% / +26.02% |
| short-runs / mr / compress | newer-c | +23.32% / +27.41% |
| short-runs / mr / extract | newer-c | +24.45% / +32.24% |
| long-runs / mr / compress | previous-rust | -21.26% / -26.07% |
| long-runs / mr / extract | previous-rust | -2.68% / -2.40% |
| long-runs / mr / compress | frozen-c | -16.61% / -22.69% |
| long-runs / mr / extract | frozen-c | +1.77% / -0.98% |
| long-runs / mr / compress | newer-c | -9.47% / -12.03% |
| long-runs / mr / extract | newer-c | +6.15% / +9.74% |
| long-runs16m / mr / compress | previous-rust | -32.48% / -35.41% |
| long-runs16m / mr / extract | previous-rust | +0.18% / +0.07% |
| long-runs16m / mr / compress | frozen-c | -29.89% / -33.69% |
| long-runs16m / mr / extract | frozen-c | -0.34% / -0.42% |
| long-runs16m / mr / compress | newer-c | -18.34% / -20.81% |
| long-runs16m / mr / extract | newer-c | +2.56% / +4.31% |
| runs16 / mr / compress | previous-rust | -6.02% / -5.94% |
| runs16 / mr / extract | previous-rust | +1.45% / +0.08% |
| runs16 / mr / compress | frozen-c | -6.77% / -7.47% |
| runs16 / mr / extract | frozen-c | +3.06% / +3.59% |
| runs16 / mr / compress | newer-c | +4.13% / +4.94% |
| runs16 / mr / extract | newer-c | +2.01% / +5.54% |
| runs64 / mr / compress | previous-rust | -15.40% / -19.66% |
| runs64 / mr / extract | previous-rust | +3.51% / +2.80% |
| runs64 / mr / compress | frozen-c | -15.14% / -19.35% |
| runs64 / mr / extract | frozen-c | +1.29% / +1.96% |
| runs64 / mr / compress | newer-c | -5.95% / -7.79% |
| runs64 / mr / extract | newer-c | +2.41% / +4.23% |
| split-runs / mr / compress | previous-rust | -17.01% / -23.08% |
| split-runs / mr / extract | previous-rust | +0.58% / +0.05% |
| split-runs / mr / compress | frozen-c | -20.12% / -23.36% |
| split-runs / mr / extract | frozen-c | -0.30% / +0.91% |
| split-runs / mr / compress | newer-c | -9.19% / -10.83% |
| split-runs / mr / extract | newer-c | +2.76% / +6.31% |
| tiny / mr / compress | previous-rust | +8.49% / +12.56% |
| tiny / mr / extract | previous-rust | +0.07% / -0.24% |
| tiny / mr / compress | frozen-c | +7.65% / -1.81% |
| tiny / mr / extract | frozen-c | +2.96% / +2.19% |
| tiny / mr / compress | newer-c | +21.67% / +21.12% |
| tiny / mr / extract | newer-c | -0.19% / +5.06% |
| repetitive / mr / compress | previous-rust | -2.37% / -4.58% |
| repetitive / mr / extract | previous-rust | +0.37% / +0.92% |
| repetitive / mr / compress | frozen-c | -22.98% / -29.96% |
| repetitive / mr / extract | frozen-c | -6.03% / -8.23% |
| repetitive / mr / compress | newer-c | -10.30% / -15.27% |
| repetitive / mr / extract | newer-c | +5.56% / +0.48% |
| normal / m1 / compress | previous-rust | +0.97% / +0.69% |
| normal / m1 / extract | previous-rust | +1.41% / +1.12% |
| normal / m1 / compress | frozen-c | -23.00% / -23.64% |
| normal / m1 / extract | frozen-c | -9.76% / -10.29% |
| normal / m1 / compress | newer-c | -20.50% / -20.69% |
| normal / m1 / extract | newer-c | -7.85% / -8.65% |
| normal / mz / compress | previous-rust | +0.19% / +0.45% |
| normal / mz / extract | previous-rust | -0.84% / -0.47% |
| normal / mz / compress | frozen-c | -40.77% / -42.37% |
| normal / mz / extract | frozen-c | +5.11% / +5.18% |
| normal / mz / compress | newer-c | -39.03% / -40.36% |
| normal / mz / extract | newer-c | +6.05% / +6.40% |

### vector-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mr / compress | previous-rust | -1.27% / -0.29% |
| normal / mr / extract | previous-rust | +0.72% / +0.29% |
| normal / mr / compress | frozen-c | -16.49% / -21.64% |
| normal / mr / extract | frozen-c | +7.33% / +10.67% |
| normal / mr / compress | newer-c | +8.28% / +10.01% |
| normal / mr / extract | newer-c | +18.68% / +25.68% |
| large / mr / compress | previous-rust | -0.28% / -0.45% |
| large / mr / extract | previous-rust | +3.91% / -0.60% |
| large / mr / compress | frozen-c | -51.63% / -55.01% |
| large / mr / extract | frozen-c | -16.77% / -18.37% |
| large / mr / compress | newer-c | -39.71% / -43.31% |
| large / mr / extract | newer-c | -14.24% / -16.00% |
| literal-large / mr / compress | previous-rust | +1.26% / +0.08% |
| literal-large / mr / extract | previous-rust | +0.91% / -0.18% |
| literal-large / mr / compress | frozen-c | -50.17% / -56.80% |
| literal-large / mr / extract | frozen-c | -20.75% / -25.53% |
| literal-large / mr / compress | newer-c | -39.17% / -47.15% |
| literal-large / mr / extract | newer-c | -19.33% / -24.41% |
| random-large / mr / compress | previous-rust | -0.65% / -0.37% |
| random-large / mr / extract | previous-rust | +1.96% / +1.65% |
| random-large / mr / compress | frozen-c | -48.57% / -53.84% |
| random-large / mr / extract | frozen-c | -21.24% / -27.08% |
| random-large / mr / compress | newer-c | -37.44% / -44.23% |
| random-large / mr / extract | newer-c | -17.45% / -23.32% |
| escape-heavy / mr / compress | previous-rust | -2.31% / -2.96% |
| escape-heavy / mr / extract | previous-rust | -0.60% / +0.21% |
| escape-heavy / mr / compress | frozen-c | +50.88% / +59.15% |
| escape-heavy / mr / extract | frozen-c | +18.28% / +23.03% |
| escape-heavy / mr / compress | newer-c | +71.93% / +84.65% |
| escape-heavy / mr / extract | newer-c | +14.86% / +22.80% |
| short-runs / mr / compress | previous-rust | -2.05% / -2.47% |
| short-runs / mr / extract | previous-rust | -0.21% / -0.16% |
| short-runs / mr / compress | frozen-c | +10.87% / +12.85% |
| short-runs / mr / extract | frozen-c | +24.68% / +29.36% |
| short-runs / mr / compress | newer-c | +24.34% / +28.59% |
| short-runs / mr / extract | newer-c | +27.27% / +33.20% |
| long-runs / mr / compress | previous-rust | -20.26% / -25.70% |
| long-runs / mr / extract | previous-rust | +0.01% / -0.63% |
| long-runs / mr / compress | frozen-c | -19.70% / -26.19% |
| long-runs / mr / extract | frozen-c | +0.98% / +1.41% |
| long-runs / mr / compress | newer-c | -11.77% / -14.61% |
| long-runs / mr / extract | newer-c | +7.26% / +6.46% |
| long-runs16m / mr / compress | previous-rust | -33.53% / -37.86% |
| long-runs16m / mr / extract | previous-rust | +1.02% / +1.29% |
| long-runs16m / mr / compress | frozen-c | -32.70% / -36.51% |
| long-runs16m / mr / extract | frozen-c | +1.47% / +1.09% |
| long-runs16m / mr / compress | newer-c | -20.42% / -22.87% |
| long-runs16m / mr / extract | newer-c | +1.86% / +3.38% |
| runs16 / mr / compress | previous-rust | -5.93% / -6.57% |
| runs16 / mr / extract | previous-rust | +1.53% / +1.97% |
| runs16 / mr / compress | frozen-c | -5.87% / -7.01% |
| runs16 / mr / extract | frozen-c | +3.53% / +1.91% |
| runs16 / mr / compress | newer-c | +6.44% / +8.43% |
| runs16 / mr / extract | newer-c | +3.33% / +4.21% |
| runs64 / mr / compress | previous-rust | -17.39% / -21.74% |
| runs64 / mr / extract | previous-rust | +0.59% / -2.83% |
| runs64 / mr / compress | frozen-c | -16.22% / -21.64% |
| runs64 / mr / extract | frozen-c | -0.12% / +0.18% |
| runs64 / mr / compress | newer-c | -6.01% / -7.20% |
| runs64 / mr / extract | newer-c | +4.05% / +7.39% |
| split-runs / mr / compress | previous-rust | -17.80% / -23.72% |
| split-runs / mr / extract | previous-rust | +0.74% / +0.01% |
| split-runs / mr / compress | frozen-c | -18.44% / -23.78% |
| split-runs / mr / extract | frozen-c | +4.85% / +4.17% |
| split-runs / mr / compress | newer-c | -8.90% / -11.66% |
| split-runs / mr / extract | newer-c | +4.16% / +3.51% |
| tiny / mr / compress | previous-rust | -0.43% / -0.60% |
| tiny / mr / extract | previous-rust | -0.54% / +0.06% |
| tiny / mr / compress | frozen-c | -2.47% / -2.98% |
| tiny / mr / extract | frozen-c | +0.48% / +1.05% |
| tiny / mr / compress | newer-c | +6.82% / +8.55% |
| tiny / mr / extract | newer-c | +5.20% / +10.92% |
| repetitive / mr / compress | previous-rust | -0.91% / +0.99% |
| repetitive / mr / extract | previous-rust | -1.17% / +0.58% |
| repetitive / mr / compress | frozen-c | -26.73% / -35.76% |
| repetitive / mr / extract | frozen-c | -7.26% / -10.26% |
| repetitive / mr / compress | newer-c | -17.19% / -22.52% |
| repetitive / mr / extract | newer-c | -4.96% / -5.13% |
| normal / m1 / compress | previous-rust | +0.47% / +0.66% |
| normal / m1 / extract | previous-rust | -0.20% / +0.06% |
| normal / m1 / compress | frozen-c | -25.18% / -25.62% |
| normal / m1 / extract | frozen-c | -11.11% / -11.52% |
| normal / m1 / compress | newer-c | -20.42% / -20.67% |
| normal / m1 / extract | newer-c | -8.25% / -9.13% |
| normal / mz / compress | previous-rust | -0.02% / -0.14% |
| normal / mz / extract | previous-rust | +0.61% / +0.38% |
| normal / mz / compress | frozen-c | -41.32% / -42.67% |
| normal / mz / extract | frozen-c | +4.35% / +4.83% |
| normal / mz / compress | newer-c | -39.37% / -40.64% |
| normal / mz / extract | newer-c | +6.14% / +6.72% |

### vector-confirm-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mr / compress | previous-rust | +0.49% / -1.59% |
| normal / mr / extract | previous-rust | -1.35% / -1.16% |
| large / mr / compress | previous-rust | -0.99% / -0.73% |
| large / mr / extract | previous-rust | -0.41% / -1.51% |
| short-runs / mr / compress | previous-rust | -2.93% / -3.18% |
| short-runs / mr / extract | previous-rust | -0.04% / +1.34% |
| escape-heavy / mr / compress | previous-rust | -0.14% / -0.84% |
| escape-heavy / mr / extract | previous-rust | -0.52% / -0.73% |
| tiny / mr / compress | previous-rust | -0.08% / +2.38% |
| tiny / mr / extract | previous-rust | +0.47% / +0.19% |
| long-runs / mr / compress | previous-rust | -20.03% / -25.99% |
| long-runs / mr / extract | previous-rust | -0.48% / +0.45% |
| long-runs16m / mr / compress | previous-rust | -33.51% / -37.32% |
| long-runs16m / mr / extract | previous-rust | -1.35% / -0.03% |
| runs16 / mr / compress | previous-rust | -5.25% / -5.78% |
| runs16 / mr / extract | previous-rust | -0.62% / -0.86% |
| runs64 / mr / compress | previous-rust | -15.17% / -19.17% |
| runs64 / mr / extract | previous-rust | +0.21% / +0.19% |
| split-runs / mr / compress | previous-rust | -17.59% / -23.10% |
| split-runs / mr / extract | previous-rust | +0.63% / +1.30% |

### vector-words-comparison-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mr / compress | words-rust | -1.18% / -0.60% |
| normal / mr / extract | words-rust | -0.01% / -1.14% |
| large / mr / compress | words-rust | +0.17% / +0.46% |
| large / mr / extract | words-rust | -0.08% / +0.54% |
| short-runs / mr / compress | words-rust | +0.29% / +0.47% |
| short-runs / mr / extract | words-rust | -0.28% / +0.99% |
| escape-heavy / mr / compress | words-rust | +4.48% / +5.29% |
| escape-heavy / mr / extract | words-rust | +0.28% / +0.17% |
| tiny / mr / compress | words-rust | +2.12% / -0.49% |
| tiny / mr / extract | words-rust | -0.00% / -0.69% |
| long-runs / mr / compress | words-rust | -1.35% / -1.10% |
| long-runs / mr / extract | words-rust | +0.15% / +1.07% |
| long-runs16m / mr / compress | words-rust | -1.26% / -1.77% |
| long-runs16m / mr / extract | words-rust | +0.13% / +1.00% |
| runs16 / mr / compress | words-rust | +2.29% / +0.87% |
| runs16 / mr / extract | words-rust | -3.01% / -1.86% |
| runs64 / mr / compress | words-rust | +1.59% / +0.84% |
| runs64 / mr / extract | words-rust | -1.29% / -1.63% |
| split-runs / mr / compress | words-rust | +0.65% / -0.43% |
| split-runs / mr / extract | words-rust | -1.18% / +0.84% |

### words-confirm-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| normal / mr / compress | previous-rust | -0.52% / +0.12% |
| normal / mr / extract | previous-rust | +0.17% / +0.96% |
| large / mr / compress | previous-rust | -3.49% / -1.00% |
| large / mr / extract | previous-rust | -11.35% / -1.06% |
| short-runs / mr / compress | previous-rust | -2.32% / -2.25% |
| short-runs / mr / extract | previous-rust | -1.79% / -1.35% |
| escape-heavy / mr / compress | previous-rust | -6.35% / -7.11% |
| escape-heavy / mr / extract | previous-rust | +0.34% / -0.77% |
| tiny / mr / compress | previous-rust | +0.18% / +0.02% |
| tiny / mr / extract | previous-rust | -1.38% / -0.29% |
| long-runs / mr / compress | previous-rust | -19.83% / -26.26% |
| long-runs / mr / extract | previous-rust | +0.11% / -0.58% |
| long-runs16m / mr / compress | previous-rust | -31.74% / -34.95% |
| long-runs16m / mr / extract | previous-rust | +7.76% / +0.67% |
| runs16 / mr / compress | previous-rust | -5.56% / -6.10% |
| runs16 / mr / extract | previous-rust | +0.24% / -1.51% |
| runs64 / mr / compress | previous-rust | -16.97% / -20.46% |
| runs64 / mr / extract | previous-rust | -4.20% / -0.38% |
| split-runs / mr / compress | previous-rust | -15.79% / -21.53% |
| split-runs / mr / extract | previous-rust | -0.56% / +0.50% |

### Absolute CPU, memory and sizes

The words candidate’s primary previous-Rust comparison is shown below; every raw
observation is retained in the structured evidence.

| Input / mode / operation | Prior CPU (s) | Candidate CPU (s) | Prior / candidate RSS (MiB) | Archive bytes |
| --- | --- | --- | --- | --- |
| normal / mr / a | 0.004653 | 0.004520 | 7.55 / 7.59 | 719,339 |
| normal / mr / x | 0.005562 | 0.005579 | 6.67 / 6.69 | 719,339 |
| large / mr / a | 0.016834 | 0.016617 | 41.61 / 41.66 | 11,989,031 |
| large / mr / x | 0.015091 | 0.015075 | 29.44 / 29.45 | 11,989,031 |
| literal-large / mr / a | 0.005954 | 0.005946 | 18.05 / 18.08 | 4,194,373 |
| literal-large / mr / x | 0.005336 | 0.005315 | 13.98 / 14.00 | 4,194,373 |
| random-large / mr / a | 0.006293 | 0.006320 | 18.06 / 18.09 | 4,226,438 |
| random-large / mr / x | 0.005525 | 0.005492 | 14.00 / 14.02 | 4,226,438 |
| escape-heavy / mr / a | 0.024150 | 0.021743 | 20.05 / 20.08 | 6,291,525 |
| escape-heavy / mr / x | 0.010463 | 0.010477 | 15.98 / 16.00 | 6,291,525 |
| short-runs / mr / a | 0.015020 | 0.014630 | 17.55 / 17.58 | 3,670,085 |
| short-runs / mr / x | 0.010112 | 0.010309 | 13.48 / 13.50 | 3,670,085 |
| long-runs / mr / a | 0.006294 | 0.004653 | 14.05 / 14.06 | 392 |
| long-runs / mr / x | 0.004619 | 0.004508 | 9.95 / 9.97 | 392 |
| long-runs16m / mr / a | 0.017722 | 0.011445 | 38.05 / 38.07 | 1,354 |
| long-runs16m / mr / x | 0.010432 | 0.010439 | 21.95 / 21.97 | 1,354 |
| runs16 / mr / a | 0.006520 | 0.006133 | 14.80 / 14.83 | 786,501 |
| runs16 / mr / x | 0.005365 | 0.005369 | 10.73 / 10.75 | 786,501 |
| runs64 / mr / a | 0.006218 | 0.004995 | 14.23 / 14.26 | 196,677 |
| runs64 / mr / x | 0.004958 | 0.005097 | 10.16 / 10.17 | 196,677 |
| split-runs / mr / a | 0.005137 | 0.003951 | 12.08 / 12.11 | 423 |
| split-runs / mr / x | 0.004045 | 0.004047 | 8.97 / 8.97 | 423 |
| tiny / mr / a | 0.003404 | 0.003831 | 6.01 / 6.09 | 70 |
| tiny / mr / x | 0.003403 | 0.003395 | 5.96 / 5.98 | 70 |
| repetitive / mr / a | 0.004070 | 0.003883 | 7.83 / 7.91 | 917,573 |
| repetitive / mr / x | 0.003894 | 0.003930 | 6.88 / 6.86 | 917,573 |
| normal / m1 / a | 0.093630 | 0.094273 | 19.73 / 20.52 | 248,362 |
| normal / m1 / x | 0.030531 | 0.030872 | 6.41 / 6.40 | 248,362 |
| normal / mz / a | 0.025424 | 0.025539 | 8.47 / 8.50 | 264,278 |
| normal / mz / x | 0.041062 | 0.040870 | 9.16 / 9.18 | 264,278 |

## Validation and review

Two new public-encoder tests first pass on the unmodified baseline. One compares exact
tokens against an independent token-by-token oracle for all 256 byte values, 16
alignments, run lengths 0–65, and both EOF/mismatch endings: 540,672 cases. The second
compares tokens and all progress events on 2,432 scenarios covering runs near 65,535,
multiple split tokens, escape bytes, EOF, and starts around reporting boundaries. Its
66,608-byte trace was frozen from the unchanged baseline before production edits;
fixture provenance and generator/source hashes are preserved. Existing long-run and
progress tests remain.

Each integrated candidate passes 78 core tests and seven RLE integration tests in both
debug and release, formatting, workspace/all-target/all-feature Clippy, all 71 selected
modern RLE parity cases and all 219 available original legacy archives (48 UHA02, 68
UHA03, 103 UHA04). Final release workspace validation passes 262 tests, with two
intentionally ignored child-process fixtures. The final completion gate passes 78 core
tests. The entire 731-case modern corpus and full debug workspace suite are deferred to
campaign acceptance. Valid original UHA03 method-78/79 acquisition remains deferred.

The previously validated word snapshot was restored with fresh source mtimes before its
confirmation run and the final build. Its source manifest exactly matches the validated
word candidate. After the decision, the final release workspace suite passed 262 tests
and the completion gate passed 78 core tests. The final CLI exactly reproduces the
pinned word candidate SHA-256. Formatting and Clippy results are bound to that identical
source manifest.

Author review and source hashes cover all 238 Rust/Cargo files. Only the RLE encoder and
its integration tests differ; the new frozen trace and manifest are additional fixtures.
The literal scanner, token emission/splitting, append allocation handling, context
handling and decoder are preserved. The first mismatch is resolved in input order, and
the scalar initial increments preserve the baseline’s exact progress edge cases. No
unresolved correctness or scope issue was found. No independent or delegated review was
performed.

The audit checks 6,963 artifact identities, source-bound validation, binary pins,
inputs, raw timing logs and medians, parity/legacy results and final executable
identity. The initial 1,325-file snapshot, implementation snapshots, validation
checkpoints, profiles and per-case/per-pair resumable records remain under
`build/legacy-neon-17/`. `RESUME.md` records the final state. Previous artifacts are
preserved and GitHub Actions remain disabled.

## Reproduction

The [structured evidence](legacy-neon-17.json) embeds scripts, probes,
source/compiler/binary identities, assembly, fixture provenance and all raw samples.
`common.py` supplies the pinned offline Cargo environment. `validate-stage.py STAGE` and
`benchmark-stage.py STAGE LABEL` replay the saved `words` and `vector` stages. Restore
the corresponding immutable source snapshot with fresh mtimes first, and preserve
existing checkpoints. Passed validation is reused only when commands, sources and log
hashes match; timing is tied to exact binaries.

Task 17 ends here. Task 18 has not started.
