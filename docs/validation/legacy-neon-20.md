# Legacy/NEON task 20 — Executable relocation byte-plane shuffling

Date: 2026-11-30. Task 20 complete; task 21 authorized next.

Reject the relocation byte-plane shuffle integrations as low value and restore the exact
task 19 production source. The candidate emits real NEON ld4/st4 instructions, but
maximum-table LZP extraction costs 5.27% then 4.48% more CPU, and ALZ extraction costs
4.85% then 2.89% more CPU. Real-executable archive changes remain near noise. Two
independent tests covering 2,368 complete valid outputs and 36 rejection checks remain,
together with all experiment evidence.

Baseline profiling places shuffle work at only about 0.003–0.006 ms in the real
nine-file executable set. Even the synthetic 64-file maximum-table workload spends only
about 1–2% of instrumented archive time in the shuffle. The forward-only integration has
no justified compression benefit: real LZP/ALZ CPU changes are +0.15%/+0.04%,
maximum-table LZP +1.57% and ALZ −0.20%. Its unchanged extraction path improves up to
1.81%, a provisional layout/system result rather than evidence of a shuffle gain.
Both-direction whole-transform kernels with 8,192 records cost 25.70–29.73% more CPU
forward and 34.69–35.10% more inverse across PPM modes. Both-direction maximum-table LZP
compression changes from +0.67% to +2.03% CPU; there is no memory benefit that justifies
the regressions. The final binary exactly reproduces task 19; no task 20 production
speedup is retained or claimed.

## Scope and method

Only four-plane interleave/deinterleave of DOS executable relocation bytes is evaluated.
The dependent 16-bit offset/segment delta calculation remains byte-for-byte unchanged,
including its order and wrapping. Task 19 marker discovery, classification, stateful
tables, skips, PPM swapping, allocation/error behavior and public APIs are unchanged. No
unsafe code, dependencies, CPU dispatch or workflow changes are added.

Base `f5823d24e14d44019fc402870a896ba57e0f88ad`, branch `codex/legacy-neon-experiments`.
Task 19 was committed, pushed and remotely verified before task 20. GitHub Actions
remain disabled. The user authorized continuing through tasks 20 and 21 with separate
commits and pushing positive results.

Native Apple M3 Max; ordinary Rust 1.98.1 / LLVM 22.1.8 release with thin LTO and one
codegen unit, no native target flags or PGO. Newer C is pinned at upstream
`dde87c26501855069580ea44359b00519f9e4eaf`. No other-platform performance claim is made.

| Executable | SHA-256 | Bytes |
| --- | --- | --- |
| previous-rust | f9b29bd9163d1e6f3fab8eb6599896943c917ce459977f31e9db94cff9237c9d | 1435408 |
| frozen-c | 12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000 | 763480 |
| newer-c | ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df | 1107304 |
| forward | ad059e76482742cb9a472610fafe4083864af78413d4cc25b8125a65701c6a10 | 1418896 |
| both | 3f16e4d4e2fdf189c9fc4c217aa84189b2c57c59098c0f7b27c717edf9877ebe | 1418896 |
| final Rust | f9b29bd9163d1e6f3fab8eb6599896943c917ce459977f31e9db94cff9237c9d | 1435408 |

Each comparison excludes one warmup per binary/operation and contains eight alternating
measured pairs. Builds, tests and profilers run outside benchmark timing. Raw wall/CPU
time, peak RSS, archive sizes, commands, hashes and verification remain in the
structured evidence. Negative changes mean less time: `100 * (candidate/reference - 1)`.
These are not throughput percentages. Changes around 1–2% are provisional.

There are 126 valid archive comparisons, 60 whole-transform kernel comparisons and 0
failed reference preflight steps, all retained in the evidence.

## Baseline profiles and generated code

The real nine-file executable set totals 1,754,079 bytes. Only DOSREL.EXE (300 records)
and DOSREL~2.EXE (8,192 records) have valid relocation tables. Profiling separately
times relocation including allocation/deltas and the byte-plane shuffle inside it.
Instrumentation overhead is included; these spans are diagnostic.

| Input / mode | Compress CLI / relocation / shuffle (ms) | Extract CLI / relocation / shuffle (ms) |
| --- | --- | --- |
| real / mz | 63.3486 / 0.0384 / 0.0057 | 78.7264 / 0.0299 / 0.0062 |
| real / m1 | 166.5738 / 0.0143 / 0.0027 | 49.7832 / 0.0340 / 0.0060 |
| max-relocations / mz | 11.2122 / 0.7181 / 0.1443 | 17.2504 / 1.5346 / 0.2873 |
| max-relocations / m1 | 41.3843 / 0.7210 / 0.1445 | 17.9210 / 1.5540 / 0.2900 |
| max-relocations / mx | 83.5041 / 0.7190 / 0.1444 | 37.1221 / 1.5323 / 0.2915 |
| small-relocations / mz | 7.6138 / 0.0085 / 0.0025 | 12.0142 / 0.0085 / 0.0020 |
| sparse / mz | 6.4877 / 0.0000 / 0.0000 | 7.1777 / 0.0000 / 0.0000 |
| unfiltered / mz | 5.9300 / 0.0000 / 0.0000 | 6.4458 / 0.0000 / 0.0000 |
| normal / m1 | 75.9758 / 0.0000 / 0.0000 | 29.7995 / 0.0000 / 0.0000 |
| incompressible / mz | 131.2918 / 0.0000 / 0.0000 | 248.1639 / 0.0000 / 0.0000 |

The baseline already uses vector loads and many lane moves in forward deinterleaving,
while inverse interleaving primarily uses scalar byte loads/stores. The raw kernel label
scalar denotes that unchanged implementation, not a globally scalar machine-code build.
The forward-only ordinary CLI emits ld4.16b for the bounded transpose. The
both-direction CLI emits both ld4.16b and st4.16b; its standalone probe does too. Real
NEON code generation therefore succeeds, but whole-transform and archive measurements do
not justify integration.

The candidate splits the table into four disjoint planes and transposes sixteen complete
records (64 bytes) per bounded block. A scalar remainder handles every incomplete block.
Input and output use the existing separate temporary allocation; there is no added
allocation. Forward deinterleaving is integrated first, then inverse interleaving. Both
keep the original delta loops untouched.

Whole-transform probes cover both original relocation-bearing files, record counts
16/17/31/32/33/63/64/65/300/8,191/8,192, a no-relocation scan control and a tiny
rejected input, each in both directions and both PPM modes. Each iteration resets a
preallocated buffer; input/expected-file reads, reset and process startup are included.
Iterations are `max(2, min(4096, 8,388,608 / max(length, 1)))`. Final bytes and the
applied flag match the immutable baseline output. These measurements are not pure
shuffle throughput.

| Input / direction / PPM swap | Elapsed / CPU change |
| --- | --- |
| DOSREL.EXE / forward / 0 | -2.06% / -3.17% |
| DOSREL.EXE / forward / 1 | -0.77% / -0.95% |
| DOSREL.EXE / inverse / 0 | +1.37% / +0.44% |
| DOSREL.EXE / inverse / 1 | +1.28% / +0.83% |
| DOSREL~2.EXE / forward / 0 | +1.98% / +2.40% |
| DOSREL~2.EXE / forward / 1 | +4.26% / +3.58% |
| DOSREL~2.EXE / inverse / 0 | +6.19% / +5.75% |
| DOSREL~2.EXE / inverse / 1 | +4.47% / +5.52% |
| count-16 / forward / 0 | -1.12% / -1.10% |
| count-16 / forward / 1 | -1.51% / -0.86% |
| count-16 / inverse / 0 | -1.36% / +1.19% |
| count-16 / inverse / 1 | -1.43% / +1.45% |
| count-17 / forward / 0 | +0.37% / -1.89% |
| count-17 / forward / 1 | -3.48% / -3.28% |
| count-17 / inverse / 0 | +1.24% / +4.05% |
| count-17 / inverse / 1 | +1.72% / +3.29% |
| count-31 / forward / 0 | -2.25% / -3.62% |
| count-31 / forward / 1 | -0.70% / -2.04% |
| count-31 / inverse / 0 | +1.96% / +2.38% |
| count-31 / inverse / 1 | +1.54% / +1.97% |
| count-32 / forward / 0 | -2.58% / -3.19% |
| count-32 / forward / 1 | -2.90% / -5.27% |
| count-32 / inverse / 0 | +0.84% / +4.86% |
| count-32 / inverse / 1 | +3.10% / +3.36% |
| count-33 / forward / 0 | -2.54% / -3.70% |
| count-33 / forward / 1 | -2.86% / -5.48% |
| count-33 / inverse / 0 | +5.41% / +9.19% |
| count-33 / inverse / 1 | +6.34% / +8.44% |
| count-63 / forward / 0 | -5.88% / -5.85% |
| count-63 / forward / 1 | -6.13% / -6.15% |
| count-63 / inverse / 0 | +7.00% / +9.34% |
| count-63 / inverse / 1 | +5.20% / +9.77% |
| count-64 / forward / 0 | -5.50% / -5.98% |
| count-64 / forward / 1 | -6.40% / -8.10% |
| count-64 / inverse / 0 | +8.31% / +12.06% |
| count-64 / inverse / 1 | +6.24% / +10.86% |
| count-65 / forward / 0 | +5.28% / +8.78% |
| count-65 / forward / 1 | +4.51% / +7.38% |
| count-65 / inverse / 0 | +9.61% / +13.66% |
| count-65 / inverse / 1 | +7.58% / +13.25% |
| count-300 / forward / 0 | +9.03% / +14.40% |
| count-300 / forward / 1 | +10.35% / +14.12% |
| count-300 / inverse / 0 | +22.05% / +27.59% |
| count-300 / inverse / 1 | +20.18% / +27.21% |
| count-8191 / forward / 0 | +20.93% / +26.73% |
| count-8191 / forward / 1 | +21.99% / +26.15% |
| count-8191 / inverse / 0 | +27.90% / +34.85% |
| count-8191 / inverse / 1 | +29.83% / +36.03% |
| count-8192 / forward / 0 | +20.55% / +25.70% |
| count-8192 / forward / 1 | +22.96% / +29.73% |
| count-8192 / inverse / 0 | +28.68% / +34.69% |
| count-8192 / inverse / 1 | +28.78% / +35.10% |
| no-relocations / forward / 0 | -0.34% / +0.51% |
| no-relocations / forward / 1 | +2.20% / +1.46% |
| no-relocations / inverse / 0 | -0.02% / -1.68% |
| no-relocations / inverse / 1 | -0.40% / -0.16% |
| tiny / forward / 0 | +0.76% / -0.27% |
| tiny / forward / 1 | -1.14% / +0.34% |
| tiny / inverse / 0 | +2.00% / +4.24% |
| tiny / inverse / 1 | -1.38% / +0.03% |

## Archive comparisons

The relocation-heavy upper-bound set has 64 files, each with 8,192 records. A
small-table control has 64 files with 17 records. Table offsets vary from 28 through 43;
offset and segment values vary by file and wrap naturally. These are synthetic stress
inputs, not evidence of typical executable composition. Other workloads cover the
original real set, sparse E8/E9 scanning with no relocations, a rejected signature, 768
KiB of mixed Silesia prefixes and a separate 4 MiB SHA-256 counter stream that is
incompressible in the measured archive.

Compression (`a`) is compared after normalizing the documented variable UHA06 header
fields; all remaining bytes and archive size must match frozen C exactly. Extraction
(`x`) uses the same frozen-C archive and verifies the exact output tree outside timing.
Preflight checks every binary's own round trip, candidate cross-extraction and reference
extraction of the frozen-C archive. Failed newer-C interoperability checks are retained
and excluded from timings.

All selected task 20 preflight checks pass for frozen C and newer C; all 120 primary
timing comparisons are valid. This does not resolve the newer-C real-executable LZ78/PPM
interoperability limitations documented in task 19, whose failing workload/mode
combinations are outside this task 20 selection.

### forward-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| real / mz / a | previous-rust | +0.39% / +0.15% |
| real / mz / x | previous-rust | +0.69% / -0.05% |
| real / mz / a | frozen-c | -51.39% / -52.30% |
| real / mz / x | frozen-c | -0.13% / +0.19% |
| real / mz / a | newer-c | -50.59% / -51.20% |
| real / mz / x | newer-c | +1.18% / +1.19% |
| real / m1 / a | previous-rust | -0.07% / +0.04% |
| real / m1 / x | previous-rust | -0.41% / -0.07% |
| real / m1 / a | frozen-c | -33.64% / -33.62% |
| real / m1 / x | frozen-c | -12.77% / -13.47% |
| real / m1 / a | newer-c | -30.10% / -30.33% |
| real / m1 / x | newer-c | -12.29% / -12.78% |
| max-relocations / mz / a | previous-rust | +0.77% / +1.57% |
| max-relocations / mz / x | previous-rust | -1.74% / -1.81% |
| max-relocations / mz / a | frozen-c | -22.12% / -23.99% |
| max-relocations / mz / x | frozen-c | +3.57% / +3.98% |
| max-relocations / mz / a | newer-c | +10.59% / +11.84% |
| max-relocations / mz / x | newer-c | +18.41% / +20.17% |
| max-relocations / m1 / a | previous-rust | +0.14% / -0.20% |
| max-relocations / m1 / x | previous-rust | -1.88% / -1.24% |
| max-relocations / m1 / a | frozen-c | -7.21% / -7.45% |
| max-relocations / m1 / x | frozen-c | +21.76% / +22.34% |
| max-relocations / m1 / a | newer-c | +7.53% / +8.03% |
| max-relocations / m1 / x | newer-c | +34.81% / +41.66% |
| max-relocations / mx / a | previous-rust | +0.27% / +0.11% |
| max-relocations / mx / x | previous-rust | -0.69% / -1.08% |
| max-relocations / mx / a | frozen-c | -33.07% / -33.51% |
| max-relocations / mx / x | frozen-c | -14.24% / -14.87% |
| max-relocations / mx / a | newer-c | -13.84% / -13.94% |
| max-relocations / mx / x | newer-c | -6.68% / -7.31% |
| small-relocations / mz / a | previous-rust | -0.15% / +0.23% |
| small-relocations / mz / x | previous-rust | +0.48% / +0.60% |
| small-relocations / mz / a | frozen-c | -2.00% / -2.48% |
| small-relocations / mz / x | frozen-c | +31.21% / +36.16% |
| small-relocations / mz / a | newer-c | +96.21% / +136.18% |
| small-relocations / mz / x | newer-c | +68.09% / +82.00% |
| sparse / mz / a | previous-rust | +1.81% / +0.29% |
| sparse / mz / x | previous-rust | +0.44% / +0.59% |
| sparse / mz / a | frozen-c | -48.52% / -52.98% |
| sparse / mz / x | frozen-c | -37.91% / -42.21% |
| sparse / mz / a | newer-c | -47.18% / -51.83% |
| sparse / mz / x | newer-c | -38.56% / -42.04% |
| unfiltered / mz / a | previous-rust | -1.46% / -0.07% |
| unfiltered / mz / x | previous-rust | -0.04% / -0.01% |
| unfiltered / mz / a | frozen-c | -47.23% / -52.19% |
| unfiltered / mz / x | frozen-c | -35.02% / -40.32% |
| unfiltered / mz / a | newer-c | -46.31% / -51.38% |
| unfiltered / mz / x | newer-c | -31.97% / -40.01% |
| normal / m1 / a | previous-rust | -0.12% / -0.40% |
| normal / m1 / x | previous-rust | +0.37% / +0.40% |
| normal / m1 / a | frozen-c | -24.96% / -25.30% |
| normal / m1 / x | frozen-c | -8.93% / -8.94% |
| normal / m1 / a | newer-c | -20.09% / -20.32% |
| normal / m1 / x | newer-c | -6.92% / -7.21% |
| incompressible / mz / a | previous-rust | +0.69% / +0.64% |
| incompressible / mz / x | previous-rust | -0.78% / -0.85% |
| incompressible / mz / a | frozen-c | -29.56% / -29.89% |
| incompressible / mz / x | frozen-c | +3.44% / +3.47% |
| incompressible / mz / a | newer-c | -29.46% / -29.68% |
| incompressible / mz / x | newer-c | +6.94% / +6.96% |

### both-primary-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| real / mz / a | previous-rust | +0.44% / +0.12% |
| real / mz / x | previous-rust | -0.28% / -0.33% |
| real / mz / a | frozen-c | -51.30% / -52.05% |
| real / mz / x | frozen-c | +0.04% / -0.06% |
| real / mz / a | newer-c | -50.70% / -51.52% |
| real / mz / x | newer-c | -0.65% / -0.56% |
| real / m1 / a | previous-rust | -0.07% / -0.13% |
| real / m1 / x | previous-rust | +0.69% / +0.25% |
| real / m1 / a | frozen-c | -32.86% / -33.12% |
| real / m1 / x | frozen-c | -11.96% / -13.35% |
| real / m1 / a | newer-c | -30.17% / -30.39% |
| real / m1 / x | newer-c | -12.55% / -12.76% |
| max-relocations / mz / a | previous-rust | +0.31% / +0.67% |
| max-relocations / mz / x | previous-rust | +5.02% / +5.27% |
| max-relocations / mz / a | frozen-c | -22.08% / -23.25% |
| max-relocations / mz / x | frozen-c | +7.83% / +8.95% |
| max-relocations / mz / a | newer-c | +14.95% / +16.36% |
| max-relocations / mz / x | newer-c | +15.43% / +20.43% |
| max-relocations / m1 / a | previous-rust | +0.32% / +0.24% |
| max-relocations / m1 / x | previous-rust | +4.50% / +4.85% |
| max-relocations / m1 / a | frozen-c | -6.62% / -6.70% |
| max-relocations / m1 / x | frozen-c | +25.34% / +27.57% |
| max-relocations / m1 / a | newer-c | +7.96% / +8.62% |
| max-relocations / m1 / x | newer-c | +44.08% / +50.25% |
| max-relocations / mx / a | previous-rust | -0.18% / -0.11% |
| max-relocations / mx / x | previous-rust | +0.16% / +0.20% |
| max-relocations / mx / a | frozen-c | -33.38% / -33.87% |
| max-relocations / mx / x | frozen-c | -12.32% / -13.33% |
| max-relocations / mx / a | newer-c | -13.95% / -14.26% |
| max-relocations / mx / x | newer-c | -5.59% / -6.05% |
| small-relocations / mz / a | previous-rust | +1.42% / +0.80% |
| small-relocations / mz / x | previous-rust | -0.24% / -0.48% |
| small-relocations / mz / a | frozen-c | -2.32% / -2.42% |
| small-relocations / mz / x | frozen-c | +29.49% / +33.30% |
| small-relocations / mz / a | newer-c | +93.92% / +134.49% |
| small-relocations / mz / x | newer-c | +46.29% / +54.33% |
| sparse / mz / a | previous-rust | -0.71% / +0.20% |
| sparse / mz / x | previous-rust | -1.13% / -0.36% |
| sparse / mz / a | frozen-c | -47.71% / -52.53% |
| sparse / mz / x | frozen-c | -38.52% / -42.60% |
| sparse / mz / a | newer-c | -47.16% / -51.87% |
| sparse / mz / x | newer-c | -37.85% / -42.62% |
| unfiltered / mz / a | previous-rust | +0.55% / -0.58% |
| unfiltered / mz / x | previous-rust | -1.45% / -1.17% |
| unfiltered / mz / a | frozen-c | -47.14% / -51.85% |
| unfiltered / mz / x | frozen-c | -36.23% / -40.88% |
| unfiltered / mz / a | newer-c | -43.76% / -48.95% |
| unfiltered / mz / x | newer-c | -34.92% / -39.82% |
| normal / m1 / a | previous-rust | -0.66% / -0.70% |
| normal / m1 / x | previous-rust | -0.14% / -0.05% |
| normal / m1 / a | frozen-c | -25.16% / -25.35% |
| normal / m1 / x | frozen-c | -9.16% / -9.45% |
| normal / m1 / a | newer-c | -19.85% / -20.00% |
| normal / m1 / x | newer-c | -7.88% / -7.60% |
| incompressible / mz / a | previous-rust | -0.57% / -0.55% |
| incompressible / mz / x | previous-rust | +0.34% / +0.22% |
| incompressible / mz / a | frozen-c | -29.66% / -30.07% |
| incompressible / mz / x | frozen-c | +4.22% / +4.27% |
| incompressible / mz / a | newer-c | -29.45% / -29.67% |
| incompressible / mz / x | newer-c | +6.24% / +6.21% |

### both-confirm-results.json

| Input / mode / operation | Reference | Elapsed / CPU change |
| --- | --- | --- |
| max-relocations / mz / a | previous-rust | +1.87% / +2.03% |
| max-relocations / mz / x | previous-rust | +4.02% / +4.48% |
| max-relocations / m1 / a | previous-rust | +0.40% / +0.41% |
| max-relocations / m1 / x | previous-rust | +2.83% / +2.89% |
| real / mz / a | previous-rust | +0.37% / +0.60% |
| real / mz / x | previous-rust | +0.41% / +0.51% |

### Absolute times, memory and size

Both-direction primary comparisons against previous Rust; all other samples remain in
the structured evidence.

| Input / mode / operation | Prior CPU (s) | Candidate CPU (s) | Prior / candidate RSS (MiB) | Archive bytes |
| --- | --- | --- | --- | --- |
| real / mz / a | 0.045680 | 0.045738 | 14.38 / 14.41 | 605,559 |
| real / mz / x | 0.078599 | 0.078342 | 10.62 / 10.62 | 605,559 |
| real / m1 / a | 0.175174 | 0.174955 | 29.69 / 29.73 | 518,396 |
| real / m1 / x | 0.054274 | 0.054408 | 10.03 / 10.03 | 518,396 |
| max-relocations / mz / a | 0.011968 | 0.012049 | 15.42 / 15.41 | 1,443 |
| max-relocations / mz / x | 0.019042 | 0.020047 | 12.20 / 12.23 | 1,443 |
| max-relocations / m1 / a | 0.044539 | 0.044644 | 49.62 / 49.62 | 1,512 |
| max-relocations / m1 / x | 0.018888 | 0.019804 | 12.34 / 12.36 | 1,512 |
| max-relocations / mx / a | 0.089855 | 0.089755 | 38.55 / 38.55 | 1,455 |
| max-relocations / mx / x | 0.040469 | 0.040549 | 31.44 / 31.48 | 1,455 |
| small-relocations / mz / a | 0.008347 | 0.008414 | 6.39 / 6.40 | 1,061 |
| small-relocations / mz / x | 0.014690 | 0.014620 | 6.14 / 6.17 | 1,061 |
| sparse / mz / a | 0.008240 | 0.008256 | 18.06 / 18.05 | 2,475 |
| sparse / mz / x | 0.009000 | 0.008967 | 14.02 / 14.00 | 2,475 |
| unfiltered / mz / a | 0.007521 | 0.007478 | 18.08 / 18.06 | 360 |
| unfiltered / mz / x | 0.008462 | 0.008363 | 14.02 / 14.00 | 360 |
| normal / m1 / a | 0.080904 | 0.080340 | 18.64 / 18.66 | 248,362 |
| normal / m1 / x | 0.027692 | 0.027677 | 6.38 / 6.38 | 248,362 |
| incompressible / mz / a | 0.138122 | 0.137368 | 24.83 / 24.83 | 4,362,343 |
| incompressible / mz / x | 0.264004 | 0.264578 | 18.20 / 18.19 | 4,362,343 |

## Validation and review

Two new integration tests first pass against the unchanged baseline in debug and
release. The independent forward oracle computes deltas from an immutable word vector,
then lays them into four planes. The inverse oracle reconstructs two word streams with
independent wrapping accumulators. These compare full buffers and returned flags in both
directions and both PPM modes, rather than relying on round trips.

There are 592 valid input layouts and 2,368 complete output checks, plus 36 rejection
checks. Counts cover all sixteen shuffle remainders, minimum and maximum valid counts
and nearby boundaries. Table offsets 28–43 and allocation-relative starts cover
alignment variation. MZ/ZM/MQ, the untouched final tail, wrapping values, invalid
signatures, buffers below 1,024 bytes, counts 15/8,193, offsets below 28 and relocation
regions reaching the forbidden final fifteen bytes are checked. Existing independent
filter-0/1 fixtures and task 19's 8,872 frozen outputs remain unchanged and pass.

The initial forward run passes semantic tests but Clippy rejects constant
`chunks_exact(2)` in the new test oracle. It is changed to fixed-array
`as_chunks::<2>()` access. Original sources, failed lint logs and statuses are
preserved; baseline and forward validations are rerun against the corrected test source.
No transform mismatch occurred.

Each integrated stage passes 78 core and seven transform tests in debug and release,
formatting, workspace/all-target/all-feature Clippy, all 50 selected affected modern
parity cases and all 219 original legacy archives (48 UHA02, 68 UHA03, 103 UHA04). Final
release workspace validation passes 267 tests, with two intentionally ignored
child-process fixtures. The focused completion gate passes 85 tests. Full 731-case
modern parity and full debug workspace remain deferred to campaign acceptance; valid
original UHA03 method-78/79 fixture acquisition remains deferred.

After rejection, executable.rs is restored with a fresh mtime and is byte-for-byte
identical to task 19. The fresh final release CLI reproduces the previous-Rust SHA-256
exactly. Final formatting and Clippy pass; the full release workspace passes 267 tests
(two intentionally ignored fixtures), and the focused completion gate passes 85 tests.
These checks are bound to the final source manifest.

All 239 Rust/Cargo files are audited; 238 remain unchanged. Reversing only the exact
shuffle substitutions and removing their helpers reproduces the baseline source for both
tested candidates. The author checked load/store bounds, disjoint plane splits, scalar
tails and preserved delta/marker semantics. No unresolved correctness or scope issue was
found. No independent or delegated review was performed.

The audit verifies 5,038 artifact identities, source-bound logs, inputs, binaries,
complete outputs, raw samples, medians, reference failures and final executable
identity. Initial, implementation and pre-validation snapshots and per-case/per-pair
checkpoints remain under `build/legacy-neon-20/`. Prior task artifacts are preserved.
`RESUME.md` records the final checkpoint; Actions remain disabled.

## Reproduction

The [structured evidence](legacy-neon-20.json) embeds scripts, experimental sources,
assembly, raw observations and identities. `common.py` supplies the pinned offline Cargo
environment. Restore an implementation snapshot with fresh source mtimes, then run
`validate-stage.py STAGE` and `benchmark.py STAGE LABEL`; reuse is allowed only with
matching source/binary/log hashes. `kernel-prepare.py` and `kernel-run.py` reproduce the
whole-transform probes. Preserve earlier snapshots and failed attempts.

Task 20 ends here; task 21 is authorized next.
