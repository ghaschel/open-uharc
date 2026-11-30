# Legacy/NEON task 19 — Modern executable-marker scanning

Date: 2026-11-30. Task 19 complete; task 20 pending.

Retain bounded portable eight-byte marker discovery in both modern executable-transform
directions. On 4 MiB sparse and marker-free LZP inputs, compression uses 7.62–10.54%
less CPU and extraction 9.30–10.56% less CPU across primary and confirmation
measurements. Compression elapsed time falls 5.17–9.96%, extraction 7.81–9.13%.
Real-executable archive changes remain near noise; no general executable speedup is
claimed. The actual-NEON alternative is rejected in favor of the portable
implementation. One new test preserves 8,872 complete transformed outputs over 2,218
frozen inputs, including both PPM modes and returned flags.

The retained word candidate costs 1.43% then 2.68% more CPU on the synthetic
invalid-target table-heavy extraction case, while elapsed time changes only +0.34% and
+0.42%. This explicit local cost is accepted for the larger, repeatable sparse-scan
archive gains. Its +2.11% unfiltered-compression CPU result does not repeat (−0.03%
confirmation); other unfiltered controls remain near noise. Dense-marker whole-transform
kernels cost 12.26–22.89% more CPU, though their measured archive CPU changes remain
between −0.14% and −0.01%. Kernel speedups on three original executable payloads are
14.46–33.58%, but they do not establish an archive-level gain. There is no demonstrated
material RSS benefit. Both-direction NEON gives similar sparse gains but table-heavy
extraction costs +3.38% then +4.28% CPU, and table-heavy compression swings from −0.37%
to +3.81%. The forward-only integration is rejected: sparse/marker-free compression
improves but its untouched inverse path costs +10.53–11.09% CPU. Direct
both-versus-forward measurements remove that extraction cost (−17.00%/−18.82%). Code
layout and system variation may contribute to unchanged-path results; this experiment
does not distinguish them. No architecture-wide claim is made. The separate 4 MiB
SHA-256 counter-stream control is incompressible in the measured archive and changes
compression/extraction CPU by −0.25%/−0.22%, within noise. The final CLI grows by 16,512
bytes (1.16%); archive sizes remain exact.

## Scope and method

Only modern forward/inverse E8/E9 candidate discovery was evaluated. Format
classification, relocation byte-plane processing, stateful low-word tables, signed
target arithmetic, zero/self targets, four/five-byte skips, PPM byte swapping and the
final fifteen-byte tail remain exact. No public API, unsafe code, dependency,
allocation/error contract, progress behavior, dispatch or workflow change is introduced.
Task 20 relocation shuffling is untouched.

Base `545dd5a995fc5fc9795141a1b32ff1ee5fd1dd0d`, branch `codex/legacy-neon-experiments`.
Task 18 was pushed and its exact remote hash verified before task 19; GitHub Actions
were disabled before and after. Task 19 receives its own commit. After the measurements,
the user authorized pushing positive results and continuing with the next tasks.

Native Apple M3 Max, ordinary Rust 1.98.1 / LLVM 22.1.8 release with thin LTO and one
codegen unit, no native target flags or PGO. Newer C remains pinned at upstream
`dde87c26501855069580ea44359b00519f9e4eaf`. These results do not establish performance
on other architectures.

| Executable | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | 9a66faeff47557a3edafd918db12b6c4b6ffb7eb09158ddaa294eb0e5633fe40 | 1418896 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| forward | 934dd369e27718938a67bae732bd1efcf4eb48a65576323e448dfa93c06ae3cd | 1418976 |
| both | deb15a3f9b4e43f3baa0b42df280000aef683c49561d44435a839cb54644cc76 | 1419088 |
| words | f9b29bd9163d1e6f3fab8eb6599896943c917ce459977f31e9db94cff9237c9d | 1435408 |
| final Rust | f9b29bd9163d1e6f3fab8eb6599896943c917ce459977f31e9db94cff9237c9d | 1435408 |

Comparisons exclude one warmup per executable/operation and use eight alternating
measured pairs. Builds, tests and profiling do not overlap timing runs. Raw process
wall/CPU time, peak RSS, archive sizes, commands and verification are retained.
Extraction trees are hashed outside timing. Negative values mean less time, calculated
as `100 * (candidate/reference - 1)`; they are not throughput percentages. Small changes
around 1–2% remain provisional.

The evidence contains 294 valid archive comparisons and 80 kernel comparisons. Failed
reference preflight checks are recorded separately and excluded from timing claims.

## Profiles and generated code

An isolated baseline build profiles fourteen archive workloads in both directions. Span
timings include instrumentation and are diagnostic. The real input set has nine files
totalling 1,754,079 bytes; eight enter modern executable scanning. RLE (`mr`) bypasses
the executable transform; invalid signatures and buffers shorter than 1,024 bytes return
before scanning.

| Input / mode | Compress CLI / forward scan (ms) | Extract CLI / inverse scan (ms) |
| --- | --- | --- |
| real / mw | 59.789 / 2.671 | 24.523 / 1.544 |
| real / mz | 42.479 / 1.433 | 75.231 / 1.368 |
| real / mx | 347.287 / 1.425 | 264.121 / 1.425 |
| real / m1 | 165.040 / 1.334 | 52.621 / 1.376 |
| real / mr | 3.598 / 0.000 | 3.807 / 0.000 |
| sparse / mz | 7.379 / 1.126 | 8.035 / 1.151 |
| sparse / mx | 158.053 / 1.124 | 48.388 / 1.138 |
| marker-free / mz | 10.342 / 1.112 | 7.916 / 1.130 |
| dense / mz | 29.093 / 0.220 | 52.804 / 0.208 |
| table / mz | 5.105 / 2.427 | 4.446 / 2.163 |
| unfiltered / mz | 5.903 / 0.000 | 6.476 / 0.000 |
| normal / m1 | 79.708 / 0.061 | 25.210 / 0.053 |
| tiny / mz | 0.966 / 0.000 | 0.906 / 0.000 |
| random-large / mz | 10.577 / 0.000 | 19.987 / 0.000 |

The NEON candidate checks sixteen bytes with a detached fixed-array predicate and
resolves the first matching byte in order. The ordinary CLI predicate emits `movi.16b`,
`and.16b`, `cmeq.16b` and `umaxv.16b`, nine instructions total. A scalar current-byte
check avoids invoking the helper when already positioned on a marker. Every search reads
fresh bytes after mutation or a skip; no candidate mask survives an operand
transformation. Loads are bounded by the search region, excluding the final fifteen
bytes.

The portable alternative checks eight bytes using a masked integer zero-byte existence
test, then resolves the first marker with scalar comparisons. The zero-byte test is used
only for existence, so cross-byte subtraction borrows cannot choose a false first lane.
Baseline and portable-word marker discovery use scalar integer instructions.
Forward-only NEON was integrated and validated first, followed by both-direction NEON
and the portable control.

Whole-transform kernels cover ten inputs in both directions with PPM swapping both off
and on, compared against the unchanged scalar baseline. Every iteration resets a
preallocated buffer; input/expected-file reads, reset cost and process startup are
included. Final output bytes and the applied flag must match the immutable baseline
output. Iterations are `max(2, min(4096, 8,388,608 / max(length, 1)))`. These are not
pure scan-throughput figures.

| Input / direction / PPM swap | Word CPU change | NEON CPU change |
| --- | --- | --- |
| DOSREL.EXE / forward / 0 | -31.39% | -20.60% |
| DOSREL.EXE / forward / 1 | -30.98% | -20.54% |
| DOSREL.EXE / inverse / 0 | -33.58% | -20.19% |
| DOSREL.EXE / inverse / 1 | -15.52% | -8.80% |
| ELF32.BIN / forward / 0 | -27.55% | -19.08% |
| ELF32.BIN / forward / 1 | -29.60% | -17.21% |
| ELF32.BIN / inverse / 0 | -30.77% | -17.52% |
| ELF32.BIN / inverse / 1 | -14.46% | -5.56% |
| ZM.EXE / forward / 0 | -33.25% | -22.60% |
| ZM.EXE / forward / 1 | -32.63% | -23.54% |
| ZM.EXE / inverse / 0 | -33.06% | -22.30% |
| ZM.EXE / inverse / 1 | -24.46% | -16.16% |
| relocation / forward / 0 | -23.67% | -13.96% |
| relocation / forward / 1 | -23.38% | -14.77% |
| relocation / inverse / 0 | -22.40% | -14.24% |
| relocation / inverse / 1 | -23.51% | -12.76% |
| sparse / forward / 0 | -37.04% | -36.01% |
| sparse / forward / 1 | -33.88% | -36.27% |
| sparse / inverse / 0 | -36.15% | -36.80% |
| sparse / inverse / 1 | -35.62% | -36.80% |
| marker-free / forward / 0 | -36.91% | -36.98% |
| marker-free / forward / 1 | -36.77% | -37.42% |
| marker-free / inverse / 0 | -35.63% | -36.87% |
| marker-free / inverse / 1 | -35.93% | -36.80% |
| dense / forward / 0 | +12.26% | +12.34% |
| dense / forward / 1 | +14.77% | +12.11% |
| dense / inverse / 0 | +16.08% | +16.15% |
| dense / inverse / 1 | +22.89% | +22.69% |
| table / forward / 0 | -2.85% | +4.58% |
| table / forward / 1 | -4.51% | +3.77% |
| table / inverse / 0 | +6.04% | +8.25% |
| table / inverse / 1 | +4.11% | +12.49% |
| tiny / forward / 0 | +0.46% | -0.50% |
| tiny / forward / 1 | -0.60% | +0.37% |
| tiny / inverse / 0 | +0.03% | -0.54% |
| tiny / inverse / 1 | +0.95% | +1.04% |
| unfiltered / forward / 0 | -0.83% | -0.95% |
| unfiltered / forward / 1 | +0.09% | +0.81% |
| unfiltered / inverse / 0 | -0.75% | +1.44% |
| unfiltered / inverse / 1 | -1.46% | -1.01% |

## Archive results and reference limitations

The real payloads include MZ/ZM executables, ELF32, ELF64 and FBOV. Original archive
fixtures supply only their independently hashed input bytes: UHA02 restoration semantics
are never an oracle for the modern transform. Synthetic controls include 4 MiB
marker-free/sparse buffers, 1 MiB dense valid markers and invalid-target table traffic,
a sparse buffer with an unrecognized signature, a 1,023-byte input, 768 KiB mixed corpus
and an inherited 4 MiB deterministic-noise pattern. That inherited pattern compresses to
68,700 bytes under LZP, so it is not treated as incompressible. A separate 4 MiB SHA-256
counter stream with a rejected executable signature is added after evidence review; its
archive remains larger than its input. All original samples remain preserved. Modern
parity additionally covers explicit x86 cases, solid boundaries and automatic format
selection near 1,024 bytes. Executable scanning has no dictionary-wrap state; existing
codec wrap/progress/reset tests remain unchanged.

`a` measures compression, `x` extraction from the same frozen-C archive. Compression
output must match frozen C byte-for-byte after normalizing the documented UHA06 header
variability; archive length and all other bytes remain checked. Preflight includes each
binary's own round trip, candidate extraction of its archive and its extraction of the
frozen-C archive. All measured extraction trees must exactly match input file hashes.

Newer C passes its own real-executable LZ78 (`mw`) and PPM (`mx`) round trips, but its
archives fail candidate cross-extraction and it fails to extract the corresponding
frozen-C archives. These are interoperability limitations, not evidence that its own
round trips are invalid. All four affected timing comparisons per primary stage are
excluded. Raw exit codes and diagnostics are preserved, including CRC mismatches in LZ78
and payload decoding failures in PPM. The other selected newer-C comparisons pass
preflight.

### forward-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| real / mw / a | previous-rust | +0.24% / +0.18% |
| real / mw / x | previous-rust | +0.74% / +1.01% |
| real / mw / a | frozen-c | -46.77% / -47.46% |
| real / mw / x | frozen-c | +5.28% / +5.32% |
| real / mz / a | previous-rust | +0.21% / +0.26% |
| real / mz / x | previous-rust | +1.01% / +0.86% |
| real / mz / a | frozen-c | -52.31% / -53.31% |
| real / mz / x | frozen-c | +1.40% / +1.21% |
| real / mz / a | newer-c | -51.36% / -52.32% |
| real / mz / x | newer-c | +0.97% / +0.94% |
| real / mx / a | previous-rust | -0.17% / -0.18% |
| real / mx / x | previous-rust | +0.03% / +0.02% |
| real / mx / a | frozen-c | -51.02% / -51.18% |
| real / mx / x | frozen-c | -13.15% / -13.26% |
| real / m1 / a | previous-rust | -0.07% / +0.08% |
| real / m1 / x | previous-rust | +1.20% / +1.05% |
| real / m1 / a | frozen-c | -33.40% / -33.60% |
| real / m1 / x | frozen-c | -12.66% / -13.08% |
| real / m1 / a | newer-c | -30.64% / -30.90% |
| real / m1 / x | newer-c | -11.66% / -12.02% |
| real / mr / a | previous-rust | -0.56% / +0.63% |
| real / mr / x | previous-rust | -0.37% / -0.08% |
| real / mr / a | frozen-c | -24.53% / -31.11% |
| real / mr / x | frozen-c | +3.12% / +3.29% |
| real / mr / a | newer-c | -10.44% / -12.02% |
| real / mr / x | newer-c | +6.02% / +9.22% |
| sparse / mz / a | previous-rust | -9.01% / -11.06% |
| sparse / mz / x | previous-rust | +9.30% / +11.09% |
| sparse / mz / a | frozen-c | -48.59% / -53.44% |
| sparse / mz / x | frozen-c | -27.54% / -30.76% |
| sparse / mz / a | newer-c | -48.46% / -53.19% |
| sparse / mz / x | newer-c | -27.90% / -30.27% |
| sparse / mx / a | previous-rust | -0.66% / -0.52% |
| sparse / mx / x | previous-rust | +2.01% / +1.75% |
| sparse / mx / a | frozen-c | -31.40% / -31.58% |
| sparse / mx / x | frozen-c | -24.63% / -25.55% |
| sparse / mx / a | newer-c | -10.72% / -10.74% |
| sparse / mx / x | newer-c | -24.67% / -25.56% |
| marker-free / mz / a | previous-rust | -5.54% / -7.97% |
| marker-free / mz / x | previous-rust | +8.75% / +10.53% |
| marker-free / mz / a | frozen-c | -32.94% / -35.83% |
| marker-free / mz / x | frozen-c | -34.21% / -37.67% |
| marker-free / mz / a | newer-c | -32.09% / -35.09% |
| marker-free / mz / x | newer-c | -36.17% / -40.05% |
| dense / mz / a | previous-rust | -0.28% / -0.05% |
| dense / mz / x | previous-rust | +0.73% / +0.75% |
| dense / mz / a | frozen-c | -22.59% / -23.03% |
| dense / mz / x | frozen-c | +8.56% / +9.10% |
| dense / mz / a | newer-c | -19.68% / -19.89% |
| dense / mz / x | newer-c | +11.27% / +11.77% |
| table / mz / a | previous-rust | -1.56% / -0.90% |
| table / mz / x | previous-rust | +2.05% / +2.69% |
| table / mz / a | frozen-c | -16.49% / -19.46% |
| table / mz / x | frozen-c | -15.78% / -19.49% |
| table / mz / a | newer-c | -13.19% / -16.97% |
| table / mz / x | newer-c | -14.52% / -17.57% |
| unfiltered / mz / a | previous-rust | +1.09% / +0.02% |
| unfiltered / mz / x | previous-rust | -0.79% / -0.71% |
| unfiltered / mz / a | frozen-c | -47.96% / -52.78% |
| unfiltered / mz / x | frozen-c | -37.23% / -41.46% |
| unfiltered / mz / a | newer-c | -47.70% / -52.59% |
| unfiltered / mz / x | newer-c | -36.25% / -41.17% |
| normal / m1 / a | previous-rust | -0.28% / -0.23% |
| normal / m1 / x | previous-rust | +0.73% / +0.64% |
| normal / m1 / a | frozen-c | -25.20% / -25.44% |
| normal / m1 / x | frozen-c | -9.15% / -9.85% |
| normal / m1 / a | newer-c | -20.12% / -20.43% |
| normal / m1 / x | newer-c | -6.74% / -6.96% |
| tiny / mz / a | previous-rust | +5.70% / +1.56% |
| tiny / mz / x | previous-rust | +2.06% / +2.30% |
| tiny / mz / a | frozen-c | -1.84% / -4.10% |
| tiny / mz / x | frozen-c | -1.98% / -2.67% |
| tiny / mz / a | newer-c | +0.14% / +3.19% |
| tiny / mz / x | newer-c | +4.09% / +8.53% |
| random-large / mz / a | previous-rust | +0.77% / +0.28% |
| random-large / mz / x | previous-rust | -0.24% / -0.23% |
| random-large / mz / a | frozen-c | -66.91% / -69.46% |
| random-large / mz / x | frozen-c | -18.44% / -21.08% |
| random-large / mz / a | newer-c | -66.59% / -69.23% |
| random-large / mz / x | newer-c | -19.44% / -20.77% |

### both-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| real / mw / a | previous-rust | -0.50% / -0.90% |
| real / mw / x | previous-rust | +0.64% / +0.43% |
| real / mw / a | frozen-c | -45.83% / -47.12% |
| real / mw / x | frozen-c | +4.40% / +4.04% |
| real / mz / a | previous-rust | +0.31% / +0.17% |
| real / mz / x | previous-rust | +0.51% / +0.63% |
| real / mz / a | frozen-c | -51.46% / -52.32% |
| real / mz / x | frozen-c | -0.40% / -0.90% |
| real / mz / a | newer-c | -50.00% / -51.08% |
| real / mz / x | newer-c | -0.16% / -0.29% |
| real / mx / a | previous-rust | -0.11% / -0.05% |
| real / mx / x | previous-rust | +0.97% / +1.00% |
| real / mx / a | frozen-c | -51.29% / -51.44% |
| real / mx / x | frozen-c | -13.74% / -13.86% |
| real / m1 / a | previous-rust | +0.66% / +0.54% |
| real / m1 / x | previous-rust | +0.89% / +0.87% |
| real / m1 / a | frozen-c | -33.12% / -33.36% |
| real / m1 / x | frozen-c | -12.87% / -12.98% |
| real / m1 / a | newer-c | -30.08% / -30.32% |
| real / m1 / x | newer-c | -11.99% / -12.39% |
| real / mr / a | previous-rust | +0.36% / +0.12% |
| real / mr / x | previous-rust | +0.50% / +0.36% |
| real / mr / a | frozen-c | -26.06% / -30.83% |
| real / mr / x | frozen-c | +2.37% / +3.21% |
| real / mr / a | newer-c | -12.87% / -11.42% |
| real / mr / x | newer-c | +9.76% / +12.50% |
| sparse / mz / a | previous-rust | -8.29% / -10.60% |
| sparse / mz / x | previous-rust | -7.91% / -10.33% |
| sparse / mz / a | frozen-c | -49.10% / -52.77% |
| sparse / mz / x | frozen-c | -39.30% / -43.48% |
| sparse / mz / a | newer-c | -47.33% / -51.82% |
| sparse / mz / x | newer-c | -37.76% / -42.28% |
| sparse / mx / a | previous-rust | -0.39% / -0.32% |
| sparse / mx / x | previous-rust | +0.40% / +0.16% |
| sparse / mx / a | frozen-c | -30.93% / -31.22% |
| sparse / mx / x | frozen-c | -27.22% / -28.57% |
| sparse / mx / a | newer-c | -10.13% / -10.31% |
| sparse / mx / x | newer-c | -25.72% / -26.49% |
| marker-free / mz / a | previous-rust | -6.66% / -8.02% |
| marker-free / mz / x | previous-rust | -10.31% / -10.78% |
| marker-free / mz / a | frozen-c | -30.96% / -34.60% |
| marker-free / mz / x | frozen-c | -44.43% / -48.66% |
| marker-free / mz / a | newer-c | -31.34% / -33.80% |
| marker-free / mz / x | newer-c | -44.71% / -49.29% |
| dense / mz / a | previous-rust | +0.20% / +0.15% |
| dense / mz / x | previous-rust | -0.05% / +0.07% |
| dense / mz / a | frozen-c | -22.86% / -23.33% |
| dense / mz / x | frozen-c | +9.72% / +9.86% |
| dense / mz / a | newer-c | -20.33% / -21.45% |
| dense / mz / x | newer-c | +12.30% / +13.17% |
| table / mz / a | previous-rust | -2.05% / -0.37% |
| table / mz / x | previous-rust | +3.10% / +3.38% |
| table / mz / a | frozen-c | -14.03% / -16.90% |
| table / mz / x | frozen-c | -15.14% / -18.19% |
| table / mz / a | newer-c | -12.79% / -15.63% |
| table / mz / x | newer-c | -10.07% / -12.90% |
| unfiltered / mz / a | previous-rust | +0.24% / +0.41% |
| unfiltered / mz / x | previous-rust | -0.34% / -0.51% |
| unfiltered / mz / a | frozen-c | -47.14% / -51.86% |
| unfiltered / mz / x | frozen-c | -37.49% / -41.82% |
| unfiltered / mz / a | newer-c | -46.94% / -52.20% |
| unfiltered / mz / x | newer-c | -37.40% / -40.81% |
| normal / m1 / a | previous-rust | -0.08% / -0.15% |
| normal / m1 / x | previous-rust | +0.26% / +0.22% |
| normal / m1 / a | frozen-c | -24.56% / -24.92% |
| normal / m1 / x | frozen-c | -8.74% / -9.62% |
| normal / m1 / a | newer-c | -19.73% / -20.05% |
| normal / m1 / x | newer-c | -6.60% / -7.45% |
| tiny / mz / a | previous-rust | +0.33% / +0.62% |
| tiny / mz / x | previous-rust | -0.24% / +0.14% |
| tiny / mz / a | frozen-c | -0.80% / -2.83% |
| tiny / mz / x | frozen-c | -2.70% / -2.68% |
| tiny / mz / a | newer-c | +0.47% / +5.81% |
| tiny / mz / x | newer-c | +4.11% / +5.59% |
| random-large / mz / a | previous-rust | +0.50% / -0.09% |
| random-large / mz / x | previous-rust | -0.07% / -0.09% |
| random-large / mz / a | frozen-c | -66.31% / -68.94% |
| random-large / mz / x | frozen-c | -19.33% / -20.50% |
| random-large / mz / a | newer-c | -65.88% / -68.79% |
| random-large / mz / x | newer-c | -19.12% / -20.73% |

### both-forward-comparison-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| real / mw / a | forward-rust | -0.42% / -0.37% |
| real / mw / x | forward-rust | -0.21% / -0.18% |
| real / mz / a | forward-rust | -0.05% / +0.06% |
| real / mz / x | forward-rust | -0.17% / -0.29% |
| real / mx / a | forward-rust | +0.23% / +0.24% |
| real / mx / x | forward-rust | -0.36% / -0.28% |
| sparse / mz / a | forward-rust | -0.15% / +0.25% |
| sparse / mz / x | forward-rust | -13.85% / -17.00% |
| marker-free / mz / a | forward-rust | +0.23% / +0.53% |
| marker-free / mz / x | forward-rust | -15.75% / -18.82% |
| dense / mz / a | forward-rust | -0.11% / -0.11% |
| dense / mz / x | forward-rust | -0.25% / -0.15% |
| table / mz / a | forward-rust | +2.37% / +1.46% |
| table / mz / x | forward-rust | +1.60% / +1.96% |
| unfiltered / mz / a | forward-rust | -0.93% / -0.54% |
| unfiltered / mz / x | forward-rust | -0.31% / -0.38% |

### words-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| real / mw / a | previous-rust | -0.45% / -0.36% |
| real / mw / x | previous-rust | -0.36% / -0.61% |
| real / mw / a | frozen-c | -46.45% / -47.55% |
| real / mw / x | frozen-c | +4.23% / +4.83% |
| real / mz / a | previous-rust | -0.41% / -0.33% |
| real / mz / x | previous-rust | +0.40% / +0.58% |
| real / mz / a | frozen-c | -51.78% / -52.84% |
| real / mz / x | frozen-c | +0.10% / +0.03% |
| real / mz / a | newer-c | -50.70% / -51.67% |
| real / mz / x | newer-c | -0.41% / -0.35% |
| real / mx / a | previous-rust | -0.31% / -0.26% |
| real / mx / x | previous-rust | -0.14% / -0.05% |
| real / mx / a | frozen-c | -51.75% / -51.93% |
| real / mx / x | frozen-c | -13.93% / -14.06% |
| real / m1 / a | previous-rust | -0.46% / -0.55% |
| real / m1 / x | previous-rust | +0.01% / -0.03% |
| real / m1 / a | frozen-c | -33.32% / -33.57% |
| real / m1 / x | frozen-c | -12.62% / -13.00% |
| real / m1 / a | newer-c | -29.71% / -29.91% |
| real / m1 / x | newer-c | -12.18% / -12.65% |
| real / mr / a | previous-rust | +0.69% / +0.18% |
| real / mr / x | previous-rust | -1.77% / -0.19% |
| real / mr / a | frozen-c | -25.51% / -30.77% |
| real / mr / x | frozen-c | +0.47% / +0.59% |
| real / mr / a | newer-c | -9.15% / -12.37% |
| real / mr / x | newer-c | +10.59% / +14.39% |
| sparse / mz / a | previous-rust | -9.64% / -9.97% |
| sparse / mz / x | previous-rust | -8.26% / -9.64% |
| sparse / mz / a | frozen-c | -46.68% / -51.74% |
| sparse / mz / x | frozen-c | -37.92% / -42.28% |
| sparse / mz / a | newer-c | -47.68% / -52.18% |
| sparse / mz / x | newer-c | -37.93% / -42.21% |
| sparse / mx / a | previous-rust | -1.38% / -1.40% |
| sparse / mx / x | previous-rust | -0.53% / -0.38% |
| sparse / mx / a | frozen-c | -31.61% / -31.79% |
| sparse / mx / x | frozen-c | -27.15% / -27.87% |
| sparse / mx / a | newer-c | -10.98% / -11.05% |
| sparse / mx / x | newer-c | -24.65% / -25.49% |
| marker-free / mz / a | previous-rust | -6.18% / -9.73% |
| marker-free / mz / x | previous-rust | -7.81% / -10.56% |
| marker-free / mz / a | frozen-c | -33.43% / -36.57% |
| marker-free / mz / x | frozen-c | -44.93% / -49.15% |
| marker-free / mz / a | newer-c | -31.77% / -34.90% |
| marker-free / mz / x | newer-c | -44.46% / -49.28% |
| dense / mz / a | previous-rust | -0.07% / -0.12% |
| dense / mz / x | previous-rust | +0.19% / -0.11% |
| dense / mz / a | frozen-c | -22.75% / -23.10% |
| dense / mz / x | frozen-c | +11.34% / +11.27% |
| dense / mz / a | newer-c | -20.92% / -21.75% |
| dense / mz / x | newer-c | +12.06% / +12.59% |
| table / mz / a | previous-rust | +2.06% / +0.79% |
| table / mz / x | previous-rust | +0.34% / +1.43% |
| table / mz / a | frozen-c | -17.09% / -20.23% |
| table / mz / x | frozen-c | -15.63% / -19.36% |
| table / mz / a | newer-c | -13.19% / -18.50% |
| table / mz / x | newer-c | -13.02% / -15.25% |
| unfiltered / mz / a | previous-rust | +1.15% / +2.11% |
| unfiltered / mz / x | previous-rust | +0.51% / +0.61% |
| unfiltered / mz / a | frozen-c | -47.80% / -52.51% |
| unfiltered / mz / x | frozen-c | -33.97% / -39.50% |
| unfiltered / mz / a | newer-c | -47.01% / -51.48% |
| unfiltered / mz / x | newer-c | -35.26% / -41.20% |
| normal / m1 / a | previous-rust | +1.54% / +0.47% |
| normal / m1 / x | previous-rust | -0.21% / +0.23% |
| normal / m1 / a | frozen-c | -25.07% / -25.29% |
| normal / m1 / x | frozen-c | -8.62% / -9.16% |
| normal / m1 / a | newer-c | -19.60% / -19.81% |
| normal / m1 / x | newer-c | -6.62% / -7.56% |
| tiny / mz / a | previous-rust | -3.11% / -1.04% |
| tiny / mz / x | previous-rust | -0.88% / +0.67% |
| tiny / mz / a | frozen-c | -0.59% / -2.31% |
| tiny / mz / x | frozen-c | -1.92% / -0.87% |
| tiny / mz / a | newer-c | +4.64% / +4.64% |
| tiny / mz / x | newer-c | +3.53% / +6.75% |
| random-large / mz / a | previous-rust | -0.29% / -0.56% |
| random-large / mz / x | previous-rust | -0.01% / +0.21% |
| random-large / mz / a | frozen-c | -66.33% / -68.87% |
| random-large / mz / x | frozen-c | -20.18% / -21.25% |
| random-large / mz / a | newer-c | -65.73% / -68.72% |
| random-large / mz / x | newer-c | -20.23% / -21.39% |

### words-confirm-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| real / mw / a | previous-rust | -0.38% / -0.33% |
| real / mw / x | previous-rust | -0.33% / -0.35% |
| real / mz / a | previous-rust | -0.35% / -0.29% |
| real / mz / x | previous-rust | +0.33% / +0.35% |
| sparse / mz / a | previous-rust | -9.96% / -10.54% |
| sparse / mz / x | previous-rust | -8.24% / -9.30% |
| marker-free / mz / a | previous-rust | -5.17% / -7.62% |
| marker-free / mz / x | previous-rust | -9.13% / -10.20% |
| dense / mz / a | previous-rust | +0.18% / -0.14% |
| dense / mz / x | previous-rust | +0.45% / -0.01% |
| table / mz / a | previous-rust | +0.93% / +0.05% |
| table / mz / x | previous-rust | +0.42% / +2.68% |
| unfiltered / mz / a | previous-rust | -0.40% / -0.03% |
| unfiltered / mz / x | previous-rust | -0.78% / -1.19% |
| tiny / mz / a | previous-rust | -2.42% / +0.48% |
| tiny / mz / x | previous-rust | +0.02% / +0.12% |

### both-confirm-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| real / mw / a | previous-rust | +0.12% / -0.13% |
| real / mw / x | previous-rust | +0.10% / +0.81% |
| real / mz / a | previous-rust | -0.59% / -0.77% |
| real / mz / x | previous-rust | -0.59% / -0.52% |
| sparse / mz / a | previous-rust | -10.24% / -10.39% |
| sparse / mz / x | previous-rust | -9.60% / -11.19% |
| marker-free / mz / a | previous-rust | -6.00% / -9.49% |
| marker-free / mz / x | previous-rust | -7.01% / -8.19% |
| dense / mz / a | previous-rust | -0.70% / -0.50% |
| dense / mz / x | previous-rust | -0.11% / -0.34% |
| table / mz / a | previous-rust | +2.60% / +3.81% |
| table / mz / x | previous-rust | +4.50% / +4.28% |
| unfiltered / mz / a | previous-rust | -0.63% / -1.84% |
| unfiltered / mz / x | previous-rust | +0.70% / +0.61% |
| tiny / mz / a | previous-rust | -0.75% / -0.47% |
| tiny / mz / x | previous-rust | -0.27% / +1.49% |

### words-incompressible-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| incompressible / mz / a | previous-rust | -0.24% / -0.25% |
| incompressible / mz / x | previous-rust | -0.30% / -0.22% |
| incompressible / mz / a | frozen-c | -27.76% / -28.07% |
| incompressible / mz / x | frozen-c | +2.88% / +2.91% |
| incompressible / mz / a | newer-c | -28.03% / -28.26% |
| incompressible / mz / x | newer-c | +5.78% / +5.29% |

### Absolute times, memory and archive sizes

Retained portable-word primary comparisons against previous Rust are shown below; the
structured evidence includes these fields for every variant and comparison.

| Input / mode / operation | Prior CPU (s) | Candidate CPU (s) | Prior / candidate RSS (MiB) | Archive bytes |
| --- | --- | --- | --- | --- |
| real / mw / a | 0.037053 | 0.036918 | 9.16 / 9.12 | 1,162,726 |
| real / mw / x | 0.023297 | 0.023155 | 7.17 / 7.16 | 1,162,726 |
| real / mz / a | 0.045804 | 0.045652 | 14.41 / 14.38 | 605,559 |
| real / mz / x | 0.079623 | 0.080086 | 10.64 / 10.62 | 605,559 |
| real / mx / a | 0.374213 | 0.373225 | 36.73 / 36.69 | 498,567 |
| real / mx / x | 0.273535 | 0.273404 | 29.17 / 29.14 | 498,567 |
| real / m1 / a | 0.177935 | 0.176956 | 29.72 / 29.67 | 518,396 |
| real / m1 / x | 0.054784 | 0.054768 | 10.05 / 10.03 | 518,396 |
| real / mr / a | 0.005278 | 0.005287 | 10.15 / 10.14 | 1,687,836 |
| real / mr / x | 0.005701 | 0.005690 | 8.81 / 8.80 | 1,687,836 |
| sparse / mz / a | 0.009144 | 0.008233 | 18.06 / 18.06 | 2,475 |
| sparse / mz / x | 0.010046 | 0.009077 | 14.01 / 14.02 | 2,475 |
| sparse / mx / a | 0.164920 | 0.162604 | 45.14 / 45.12 | 1,708 |
| sparse / mx / x | 0.051446 | 0.051252 | 35.28 / 35.27 | 1,708 |
| marker-free / mz / a | 0.012158 | 0.010975 | 18.06 / 18.06 | 345 |
| marker-free / mz / x | 0.009626 | 0.008609 | 14.00 / 14.00 | 345 |
| dense / mz / a | 0.032093 | 0.032053 | 10.16 / 10.16 | 532,079 |
| dense / mz / x | 0.056134 | 0.056074 | 9.00 / 9.00 | 532,079 |
| table / mz / a | 0.006622 | 0.006674 | 9.52 / 9.53 | 184 |
| table / mz / x | 0.006206 | 0.006294 | 8.48 / 8.48 | 184 |
| unfiltered / mz / a | 0.007481 | 0.007638 | 18.08 / 18.08 | 360 |
| unfiltered / mz / x | 0.008461 | 0.008512 | 14.02 / 14.02 | 360 |
| normal / m1 / a | 0.080645 | 0.081026 | 18.66 / 18.64 | 248,362 |
| normal / m1 / x | 0.027742 | 0.027806 | 6.38 / 6.38 | 248,362 |
| tiny / mz / a | 0.002490 | 0.002464 | 6.03 / 6.03 | 86 |
| tiny / mz / x | 0.002626 | 0.002643 | 5.98 / 5.98 | 86 |
| random-large / mz / a | 0.012644 | 0.012573 | 18.67 / 18.67 | 68,700 |
| random-large / mz / x | 0.022136 | 0.022182 | 14.09 / 14.09 | 68,700 |

## Validation and review

One new integration test first passes against the unchanged modern baseline in debug and
release. Its 2,218 inputs preserve 8,872 complete outputs across both directions and
both PPM modes, including returned applied flags. Frozen sparse edits reconstruct every
expected byte; unlisted bytes must equal the original input. This is not a round-trip
test. The baseline generator is separately verified against the existing independently
pinned filter-0/filter-1 expected transforms in both PPM modes before freezing. The
11,323,542-byte fixture records source and generator hashes.

Coverage includes short/threshold buffers, all candidate lanes, allocation-relative
alignments, MZ/ZM/MQ/ELF32/FBOV and rejected signatures, adjacent and operand markers,
zero/positive/negative/invalid targets, table hits/inserts and signed index transitions,
PPM swapping, relocation count/offset/end boundaries, dense/sparse traffic and final
tails. The original independently pinned transform fixtures remain unchanged.

Each integrated stage passes 78 core tests and five transform tests in debug and
release, formatting, workspace/all-target/all-feature Clippy with warnings denied, all
50 selected affected modern parity cases and all 219 original legacy archives (48 UHA02,
68 UHA03, 103 UHA04). Final release workspace validation passes 265 tests, with two
intentionally ignored child-process fixtures. The final completion gate passes 83
focused tests. Full 731-case modern parity and the full debug workspace suite remain
deferred to campaign acceptance. Original valid UHA03 method-78/79 fixture acquisition
remains deferred.

The final source restores the exact validated portable-word checkpoint with a fresh
mtime. Its fresh ordinary release CLI build reproduces the pinned word-candidate SHA-256
exactly. Final formatting and workspace/all-target/all-feature Clippy pass. The full
release workspace suite passes 265 tests (two intentionally ignored fixtures), and the
focused completion gate passes 83 tests. Every result is bound to the final source
manifest.

Source review audits all 239 Rust/Cargo files; 237 remain unchanged. Only the transform
test and any retained discovery helper may differ. The author verifies classification,
relocation, table/arithmetic, PPM and skip bodies against baseline; bounded loads,
first-marker selection and fresh searching preserve candidate order. No unresolved
correctness or scope issue was found. No independent or delegated review was performed.

The audit verifies 9,195 artifact identities, source-bound validation logs,
binary/input/fixture hashes, samples and medians, reference limitations, original trees
and final executable identity. Initial, implementation and pre-validation snapshots and
per-case/per-pair resumable records remain under `build/legacy-neon-19/`. `RESUME.md`
records the final checkpoint. Previous task artifacts are preserved; GitHub Actions
remain disabled.

## Reproduction

The [structured evidence](legacy-neon-19.json) embeds scripts, probe sources,
identities, assembly and raw observations. `common.py` supplies the pinned offline Cargo
environment. Restore the relevant implementation snapshot with fresh source mtimes, then
use `validate-stage.py STAGE` and `benchmark.py STAGE LABEL`. Preserve existing
snapshots and samples; reuse requires matching source/binary/log hashes.
`kernel-prepare.py` and `kernel-run.py` reproduce the standalone probes. The fixture
generator and frozen manifest record baseline provenance; do not regenerate expectations
from an optimized candidate.

Task 19 ends here. Task 20 has not started.
