# Legacy/NEON task 27 — Plain match-copy kernels

Date: 2026-12-01. Native Apple M3 Max / macOS ARM64; Rust 1.98.1, LLVM 22.1.8.

Task 27 retains bounded library copies and output spans in modern LZP. Repeated extraction CPU reductions are 35.00–35.09% on a long initialized source, 31.42–31.86% on dictionary/block wrap, and 18.69–19.85% on a 31-byte period. General-data gains remain small or inconclusive; the incompressible repeat costs 1.53% more CPU. Modern and legacy ALZ manual copies are rejected. The main gain is history/state batching; packed output inversion is present, but does not justify attributing the whole gain to NEON.

[Structured evidence](legacy-neon-27.json) preserves all separate-caller results and raw samples. Historical task-5 ALZ batching remains in place. Tasks 28 and fresh 29–30 follow after this task’s separate commit.

## Candidates and decision

Retain lzp-library-slices: it repeatedly reduces archive CPU/elapsed time on long initialized matches, preserves byte/state/output contracts, avoids fixed-width copy machinery, and keeps shorter or wrapping fragments on the existing byte path. Retain its borrowed output spans because they keep inversion at the decoder output boundary and permit compiler vectorization without allocation or public API changes. The comparison with byte-output library copying is mostly small; do not claim a separate broad NEON speedup. Reject the fixed-16 alternatives: the bounded-output version is faster on period 31, but the selected library version is faster on long-source and wrap controls. That is an explicit tradeoff, not a universal winner.

| Candidate | Scope | Outcome |
| --- | --- | --- |
| Modern ALZ fixed 16 | Contiguous initialized copies | Rejected: long-source/text kernel regressions |
| Legacy ALZ fixed 16 | Task-5 initialized seed/doubling copies | Rejected: archive changes small/mixed; md1 +1.59% CPU |
| LZP fixed 16 / byte output | Batch ring/history, original private byte callback | Rejected in favor of library spans |
| LZP library / byte output | Bounded copy_within and batched history | Strong long-match gain; superseded by bounded output |
| LZP fixed 16 / bounded output | Same fixed block plus private output spans | Faster period-31 alternative; slower long/wrap than retained |
| LZP library / bounded output | Initialized spans plus borrowed output and packed inversion | Retained with explicit controls/tradeoffs |

Modern ALZ’s inlined/constant-specialized manual kernel costs 79.67% more CPU on long-source shapes and 10.42% more on text. The existing library copies remain. Legacy ALZ’s smaller kernel gains do not carry through: the full-archive CPU deltas range from −1.13% to +1.59%, with the largest cost on `md1_m1.uha`. No legacy production copy change is retained.

## Archive measurements

Every row uses one excluded warmup and eight alternating measured pairs. The percentage is `100*(candidate_time/reference_time - 1)`; negative means less time. CPU is user plus system time. Each timed extraction is followed by a full relative-path/file-hash check; each compression is checked against its preflight normalized archive hash. Timing excludes those checks. All primary C preflights pass in this task. C timings remain separate series in the structured evidence; C extraction uses the same frozen archive.

Modern LZP extraction CPU changes against task-26 Rust:

| Input | Fixed 16 / byte output | Library / byte output | Fixed 16 / bounded output | Library / bounded output | Retained repeat |
| --- | ---: | ---: | ---: | ---: | ---: |
| tiny | -0.30% | -1.53% | -0.73% | +0.56% | -1.14% |
| normal | +0.51% | -0.87% | +0.92% | -0.60% | -0.65% |
| incompressible | -0.04% | -0.59% | +1.75% | -1.07% | +1.53% |
| text | -0.66% | -1.55% | -1.01% | -0.30% | +0.64% |
| binary | -1.29% | -1.10% | -0.63% | -0.05% | -0.28% |
| executable | -0.93% | -0.46% | +1.02% | -0.87% | -0.21% |
| period1 | -1.33% | +0.83% | -0.39% | -0.40% | +0.53% |
| period7 | +0.36% | +1.20% | -0.19% | -0.43% | -1.14% |
| period31 | -20.79% | -17.71% | -26.37% | -19.85% | -18.69% |
| long | -24.42% | -34.02% | -34.49% | -35.09% | -35.00% |
| wrap | -19.54% | -30.86% | -25.89% | -31.42% | -31.86% |

Retained candidate, elapsed time and compression controls against task-26 Rust:

| Input | Extract elapsed: first / repeat | Compress CPU: first / repeat |
| --- | ---: | ---: |
| tiny | -0.56% / +1.34% | +0.67% / -2.37% |
| normal | -0.23% / -0.46% | -0.94% / -0.22% |
| incompressible | -1.09% / +1.56% | -0.85% / -0.21% |
| text | -0.14% / +0.70% | +0.31% / +0.21% |
| binary | -0.11% / -0.19% | -1.56% / -0.02% |
| executable | -0.79% / -0.35% | -0.77% / -1.47% |
| period1 | -0.35% / +0.87% | -0.81% / -2.80% |
| period7 | -0.82% / -2.21% | -0.24% / +1.57% |
| period31 | -15.68% / -16.09% | -1.68% / +1.07% |
| long | -29.14% / -28.02% | -0.58% / +0.28% |
| wrap | -24.62% / -25.08% | -0.67% / -0.86% |

General-data extraction CPU changes stay small and mixed: the incompressible control changes from -1.07% to +1.53%, text from -0.30% to +0.64%, and the normal mixture improves only 0.60–0.65%. Short-period controls do not show a broad gain. Compression is unchanged in source; all its measured movements remain visible, including the period-7 repeat at +1.57% CPU / +2.92% elapsed. These data do not support general compression, text or incompressible speedup claims.

Direct candidate comparisons use the same eight-pair procedure for extraction. Against fixed-16 bounded output, the retained implementation costs +8.61% CPU on period 31 but improves long-source CPU by 2.28% and wrap by 7.64%. Against library copying with byte output, it improves period-31 CPU by 4.48%, changes long/wrap by +0.76%/-0.04%, and costs +3.83% on the tiny input in that direct series. Against fixed-16 byte output, long/wrap improve 13.38%/16.14%. Keep all other direct control movements in the JSON; none establishes a universal vector benefit.

Inputs include the existing normal multi-file mixture, tiny and incompressible controls, 2 MiB Silesia text/binary/executable prefixes, 2 MiB patterns with periods 1/7/31, a 4 MiB repetition of a 4096-byte source, and a 3 MiB period-128 dictionary/block-wrap case (`-md1 -b32`). All modern task-27 timing uses `-mz -mm-`; the parity/fixture suites separately cover media and solid behavior. Input hashes and provenance are pinned in the JSON.

Legacy ALZ extraction CPU / elapsed deltas against task-26 Rust:

| Original UHA04 archive | CPU | Elapsed |
| --- | ---: | ---: |
| full_m1_mmoff.uha | -0.08% | -0.14% |
| full_m3_mmon.uha | -0.44% | -0.10% |
| single_text_m2.uha | -0.29% | -0.98% |
| single_zeros_m1.uha | +0.43% | +0.51% |
| md1_m1.uha | +1.59% | +1.80% |
| alz_mm_pic24_bmp.uha | -1.13% | -1.37% |
| pw_m2.uha | +0.06% | -0.28% |

Measured extraction peak RSS is 32–48 KiB higher in the primary series and 32 KiB higher in the repeat. No new heap structure is introduced. Both prior and retained executables are 1,435,360 bytes; no memory-saving claim is made.

## Mechanism and generated code

The modern LZP ring stores the complement of the extracted bytes. Match acceptance, decision/rank adaptation, model/member reset boundaries, progress and public APIs are unchanged. The new path batches only history/position/ring writes and bounded output emission. It starts only when the effective initialized period is at least 16 bytes and both ring spans fit; short periods, tails and ring-edge fragments use the original sequential byte path. A full-capacity distance has a full-capacity initialized period, rather than zero. The tests also exercise count zero. Modern ALZ’s valid match count remains positive.

The fixed-16 candidate reads each bounded block before writing it, then rebuilds the final four-byte history. The library candidate caps each contiguous span by the initialized period and both ring ends before `copy_within`, preserving forward expansion. Neither adds heap allocation or architecture-specific dispatch. The private output callbacks have no external observer; output bytes, progress and model boundaries remain exact.

The standalone fixed-16 probe emits NEON, but the first integrated `lzp16-v2` stage scalarizes ring/output operations through its byte callback. Its gains are state batching, not a new NEON result. Bounded output permits packed inversion/store in `lzp-slices`. The retained library-span decoder emits four packed 16-byte inversions in a 64-byte output loop, plus an 8-byte tail path. Existing ALZ slice copies already use library or vector copying. Kernel and production assembly are saved separately; production state batching, copying and output inversion are discussed together, with direct candidate comparisons rather than multiplying kernel percentages.

The initial probe used a non-inlined helper and runtime variant flag. A second probe inlines the helper and constant-specializes each variant; both sets of 26 comparisons remain. They use weighted actual copy parameter shapes with synthetic initialized ring contents, not an exact payload/cache replay. Every sampled shape checks full dictionary/output/history equivalence before timing. The initial probe’s full-capacity legacy-distance approximation is corrected in v2; no sampled legacy tuple had equal source and target, so it did not affect those measurements. Instrumented profile timings include collection overhead and some spans have only one sample: use the call shapes, not those clock shares, as evidence of opportunity.

## Correctness and checkpoints

Two tests passed on baseline behavior before integration: 2,565 modern ALZ cases and 3,600 modern LZP cases. Expected output comes from the immutable initial period. They cover short distances, every 16-byte boundary, tails, both wraps, full-capacity distance, following literals/matches and complete history state; LZP additionally checks inversion, callback positions and canaries. The existing 14,700-case task-5 legacy test covers expansion, partial visible output, wrapping positions and history, with separate following-state/multimedia predictor tests.

Each of the five integrated candidates passes 125 focused tests in debug and release, formatting, Clippy with warnings denied, all 219 original archives and 91 frozen modern manifest cases explicitly naming `mz`. Existing LZP fixtures also check exact streams, solid resets, errors and progress. The final release workspace result is 282 passed, 2 intentionally ignored. The final completion check passes 125 focused tests. Full 731-case acceptance and debug/release workspace review are task 29.

The first `lzp16` attempt passed its tests, then Clippy rejected ambiguous precedence in a test seed expression. Parentheses fixed the test; the corrected source is separately checkpointed as `lzp16-v2`. No archive timing was published for the earlier source. An initial standalone probe borrowing error and the initial empty assembly-symbol selection are preserved; corrected probe/audit files identify the actual functions.

All 340 archive comparisons, 52 kernel comparisons, source/binary identities and 9113 raw artifact hashes are preserved under `build/legacy-neon-27/`. Before lengthy validation, each implementation has a source manifest, full source archive and working diff. `RESUME.md` records the sequence and how to continue; original results are not overwritten.

## Identities and reproduction

| Executable | SHA-256 | Bytes |
| --- | --- | ---: |
| previous-rust | `69ebe382dd3b25cc29b52fac48b3afefa7cd822b13e77bfd6e10258d80ed6986` | 1435360 |
| frozen-c | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` | 763480 |
| newer-c | `ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df` | 1107304 |
| final-rust | `7f3ec5e83fe833ff2bbbe1900e0aee0d25145505b5db927185e7782347999a42` | 1435360 |

The newer C reference remains pinned to upstream `dde87c26501855069580ea44359b00519f9e4eaf`; the frozen historical reference is unchanged. Baseline commit: `66df37dd3a65a1b7bfbb46f6e4a6ca154ebf0b4d`. Final production source and exact executable match the retained candidate. The structured evidence pins all source hashes, effective commands, medians, raw samples, archive sizes and peak RSS. Ordinary Cargo release uses thin LTO and one codegen unit; no native CPU flags or PGO. No dependencies, workflow changes or unsafe code were added. GitHub Actions remain disabled. These native ARM64 results make no x86 performance claim; deferred UHA03 method-78/79 originals and other platform gaps remain.

```sh
export CARGO_HOME="/Users/guilhermehaschel/Documents/Workspace/Personal/uharc/.worktrees/rust/build/cargo-home"
export CARGO_NET_OFFLINE=true
python3 build/legacy-neon-27/validate-stage.py lzp-library-slices
python3 build/legacy-neon-27/benchmark.py lzp-library-slices confirm
cargo test --release --workspace --all-features --locked
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --all-features --locked -- -D warnings
```

The saved scripts verify source/binary hashes and reuse complete validated segments/pairs. To rerun timing rather than audit existing results, use a new labeled result series and selection file; preserve the old labels. Run one timing series at a time, with no concurrent build, test or profiler. All raw staging scripts and checkpoints remain available for exact candidate reconstruction.
