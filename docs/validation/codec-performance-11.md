# Codec performance task 11: shared range coding

Date: 2026-11-25. **Complete: keep the preceding production range coder.**

Four arithmetic/call-boundary variants were evaluated. The first removed a division and showed ALZ extraction gains, but its eight-pair confirmation also slowed LZP extraction. Later variants did not establish a consistent improvement. With no memory benefit to offset the regressions, the existing shared implementation remains preferable. All production changes from this task were reverted; four additional range-coder regression tests remain.

The rebuilt CLI is byte-for-byte identical to task 10: `1062bfb33ea399663c1fb52a589b882bd4e9b7f2d5d83d9db1144f9855257148`. Earlier ALZ, LZP, PPM, LZ78, RLE and STORE improvements remain intact.

## Profiling and hypothesis

The historical output-preallocation and single-byte-emission experiments were reviewed first. Their negligible/inconsistent benefits do not justify repeating them. This task profiles the current codec state after tasks 1–10 using an isolated copy, with one warmup and one instrumented pass. Counts below are per pass; pending-chain maxima span both passes.

| Codec | Encoder intervals | Normalization steps | Pending deferrals | Maximum pending chain | Decoder binary decisions |
| --- | ---: | ---: | ---: | ---: | ---: |
| alz1 | 16,608,816 | 4,163,906 | 16,399 | 2 | 6,375,628 |
| alz2 | 16,347,646 | 4,114,320 | 16,035 | 3 | 6,352,846 |
| alz3 | 16,238,967 | 4,088,914 | 15,700 | 2 | 6,194,717 |
| lzp | 15,602,446 | 4,559,193 | 17,679 | 2 | 9,128,189 |
| ppm | 18,178,359 | 3,722,363 | 14,611 | 2 | 0 |

Binary decoding calls threshold and remove to select between two intervals. Its generic ARM64 body contains two unsigned divisions: range/total and code/unit. The hypothesis was to compare code directly with unit×split, while rejecting the unused tail at unit×total. This saves the second division and transient threshold state. Checks for zero units, invalid splits, pending operations and latched errors remain necessary.

Pending deferrals account for about 0.39% of encoder shift operations on these inputs, with maximum chains of only two or three. The encoder was left unchanged. Long pending chains are separately covered by a 65,536-symbol test. Profiling records sampled inclusive timings every 1,024 calls; nested spans overlap and small durations approach timer overhead. Counts and generated code establish the hypothesis; these instrumented times are not production speed claims. All 20 diagnostic outputs match the pinned payloads.

## Trial decisions

| Variant | Change | Generated-code finding | Decision |
| --- | --- | --- | --- |
| Direct binary comparison | One division plus shared normalization helper | One unsigned division, but a new out-of-line normalization call and 80-byte frame | Screened best for ALZ; eight-pair confirmation rejects the shared tradeoff |
| Inline normalization | Keep the helper in both arithmetic paths | Extra call removed; decoded-bit branch remains | Inconsistent screen; reject |
| Conditional expressions | Select cumulative/frequency with expressions | LLVM still emits a decoded-bit branch | No consistent screen gain; reject |
| Reuse total interval width | Upper width = whole − boundary | One further multiplication removed; decoded-bit branch remains | Near-flat ALZ/LZP screen; reject |

Extraction wall-time changes in the two-pair screens (negative means less time):

| Variant | LZP | PPM | ALZ fast | ALZ normal | ALZ best | Full Mozilla, 32 MiB dictionary |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Direct comparison | +1.93% | +0.30% | -4.01% | -5.25% | -7.67% | -5.56% |
| Inline normalization | -1.93% | -5.12% | +4.90% | -1.19% | +0.55% | -1.77% |
| Conditional expressions | +3.24% | +4.23% | +0.88% | -0.45% | +1.65% | — |
| Reuse total width | +0.52% | -3.69% | +0.63% | +0.68% | +0.97% | — |

These screens choose candidates; they are not confirmed speed claims. The two initial screens include all eight ordinary modes and the full Mozilla input (51,220,480 bytes). The final two screens cover the five range-coded payload modes. All creation controls, CPU/RSS samples and unfavorable outcomes are preserved in the JSON.

## Eight-pair confirmation of the first variant

Each direction uses eight alternating measured pairs plus one excluded warmup per executable/operation, on twelve one-MiB Silesia prefixes. The comparison is against preceding Rust, not C.

| Mode | Creation wall change | Extraction baseline → trial (ms) | Extraction wall change | Extraction CPU change | Extraction RSS (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: |
| mz | +0.25% | 526.72 → 540.52 | +2.62% | +2.79% | 26.45 → 26.42 |
| mx | +2.79% | 2544.86 → 2532.92 | -0.47% | -0.28% | 54.95 → 54.93 |
| m1 | -1.51% | 370.39 → 358.41 | -3.23% | -3.21% | 26.16 → 26.16 |
| m2 | +0.71% | 368.54 → 347.45 | -5.72% | -5.69% | 26.11 → 26.11 |
| m3 | +3.48% | 372.95 → 356.44 | -4.43% | -4.13% | 26.11 → 26.11 |

ALZ gains do not make this a consistent shared-coder improvement: the LZP regression is reproduced, and there is no material memory saving. Creation changes are controls—encoder source is unchanged—and cannot be attributed to removing decoder arithmetic. The result favors keeping the accepted implementation without accepting the measured LZP slowdown in a component also used by archive metadata.

No new C speed comparison is needed for the restored, byte-identical executable. This task makes no new claim of beating C. The existing per-codec campaign reports and [task-10 comparison](codec-performance-10.md) continue to describe the accepted code; their numerical timings retain their original host/workload limits.

## Correctness and restoration

- Four new tests cover interval boundaries and every input prefix, mixed ordinary/binary/adaptive operations, pending-threshold rejection and inherited error precedence, plus empty/final streams and long pending carries. The unchanged threshold/remove interface serves as a differential oracle, alongside independent frozen C streams.
- Boundary cases include totals from 2 through u32::MAX, both interval edges, the unused rounded tail, zero/invalid splits, truncated normalization and follow-up operations that expose state or error-latch differences. Adaptive shifts exercise the existing clamp behavior.
- The 65,536-symbol carry test observes more than 60,000 pending bytes before flushing, then checks decoding, reset and empty finalization. The existing independent 8,192-symbol C carry and fixed12 fixtures remain in the suite.
- All nine range tests pass before the experiments and again in both debug and release after restoration. These are preservation tests, so their passing baseline is expected; no pre-existing correctness bug is claimed.
- The first trial passes 35 core and 18 engine checks in debug; the inline trial passes the same 53 checks in release. These include ALZ/LZP/PPM, original UHARC 0.4 fixtures, malformed-stream bounds, metadata, archive writing/reading, operation isolation and the 582-case frozen raw-codec oracle. The conditional and width variants each pass all nine release range checks.
- Five sequential benchmark runs verify **258 normalized archives and 258 extracted trees**, including warmups. The isolated profile verifies **20 payload outputs**.
- Rebuilt CLI and complete production source diff match the preceding baseline. Only the new test file changes within the crates for this task. Clippy with warnings denied, formatting and whitespace checks pass.
- No full 731-case replay was run: the task requires full parity before retaining a shared production change, and none is retained. The restored executable has the identical SHA-256; the final whole-campaign acceptance remains task 15.

## Measurement and reproduction

Host: macOS 27.2.1 ARM64, Rust 1.98.1 / LLVM 22.1.8, ordinary release with thin LTO and one codegen unit. Warm caches; no affinity, cache flushing or fsync. Per-child wall/CPU/peak-RSS measurements use the existing Rust benchmark, with correctness verification outside timing. Builds, tests, profiles, parity and other controlled benchmarks do not overlap measurements. Host activity and frequency remain uncontrolled, so small changes are treated cautiously.

| Executable | SHA-256 |
| --- | --- |
| Preceding / restored Rust | `1062bfb33ea399663c1fb52a589b882bd4e9b7f2d5d83d9db1144f9855257148` |
| Direct comparison | `b95c203d598c6f236953a14b1cc151532f29e649bb076d506d44c6cba9bda168` |
| Inline normalization | `3c32b236af6060de285b13e7736f84204ec170ed4adbbfdd7e5199ce5e1beeca` |
| Conditional expressions | `5760800e1d0710f9d77dbcd6537d77d0b65c34063f03d0b37662c00f9f65b04f` |
| Reuse total width | `01847fa5e6d659730bea357755ab82e38b72af6eb8a4cc2ff7a71d9c008ae3c4` |

The [JSON evidence](codec-performance-11.json) includes every trial source, binary identity, baseline diff, profile counters/timers, generated ARM64 binary-function bodies, raw samples, verification results, commands, build files and test logs. Restore the recorded baseline with fresh source timestamps before reproducing the setup; always check rebuilt executable hashes. Profiling code is confined to ignored scratch copies.

Changes remain uncommitted. GitHub Actions remain disabled. **Task 12 is next: CRC, filters and encryption.**
