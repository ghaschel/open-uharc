# Codec performance task 15 — Final acceptance

Date: 2026-11-26. Host: Apple M3 Max, macOS ARM64. Portable Rust 1.98.1, LLVM 22.1.8; thin LTO, one codegen unit.

The campaign is complete for the available corpus. The final portable build matches all 731 reference archives byte for byte after normalizing creation time and its dependent header checksum, and preserves all 219 original legacy extraction trees. Performance varies by codec and workload; slower and inconclusive cases remain visible below. Optional PGO/native experiments remain rejected and separate in [task 14](codec-performance-14.md).

[Structured evidence and every raw sample](codec-performance-15.json) include commands, source/compiler/binary/input identities, validation logs, harness sources, review findings, and reproduction scripts. No aggregate speedup or product of independent task percentages is used.

## Mixed-workload overview

Modes: m0 STORE, mr RLE, mw LZ78, mz LZP, mx PPM, and m1/m2/m3 ALZ fast/normal/best. Elapsed-time change on the 12-MiB mixed workload. Negative means less time; these percentages compare the actual executables, not compounded historical gains.

| Mode | Encode vs start | Extract vs start | Encode vs C | Extract vs C |
| --- | ---: | ---: | ---: | ---: |
| m0 | -0.6% | -8.3% | -4.2% | +2.8% |
| mr | -52.5% | -1.4% | -53.4% | -14.4% |
| mw | -38.3% | -0.9% | -35.1% | -1.1% |
| mz | -19.9% | +0.1% | -35.0% | +2.3% |
| mx | -3.1% | -5.3% | -51.8% | -3.3% |
| m1 | -7.2% | +0.1% | -12.3% | -9.0% |
| m2 | -9.7% | +0.1% | -10.7% | -10.5% |
| m3 | -11.3% | +0.2% | -7.0% | -9.7% |

Large Mozilla: best-mode compression takes 7.8% less time than starting Rust, with peak RSS falling from 605 to 408 MiB. Versus C, the independently measured changes are −2.7% compression and −10.6% extraction, with compression RSS falling from 623 to 412 MiB.

Retained costs are visible in the controls: four-byte RLE runs take 4.9% more creation time than starting Rust; escape-heavy RLE takes 12.0% more creation and 23.6% more extraction time than C. Many-file STORE extraction takes 39.8% more time than C; large STORE extraction takes 11.3% less time than starting Rust. LZ78 Mozilla and filtered extraction remain slower than C. Tiny/startup-bound changes and differences around 1–2% do not establish general gains.

## Acceptance and review

- Frozen C bundle: 741 artifacts audited; all 731 normalized archive comparisons pass. Each case tests and extracts both the frozen and generated archives with the final Rust binary: 1,462 archive tests and 1,462 extracted-tree checks.
- Legacy originals: UHA02 48/48, UHA03 68/68 (including ten PPM archives), UHA04 103/103. All 219 pass archive test and independent extracted-file hashes. These counts are separate from the modern 731.
- Workspace: 206 debug tests and 206 release tests pass, including metadata, SFX, corruption/truncation, progress, concurrent/reentrant jobs, and native POSIX filesystem checks. Formatting and Clippy with warnings denied pass. After those full suites, a test module was moved to satisfy Clippy; the identical production text is verified by reconstructing its old hash, the moved test passes again in debug/release, and all final archive checks use the rebuilt exact executable.
- Fresh whole-campaign review found five Important defects; six new regression tests reproduced them before the fixes. Fixed: accurate version errors, bounded UHA02 name-table allocation, UHA02/03 progress, method-80 filters, and version-aware verbose listing. The derived filtered method-80 BMP was independently extracted by the pinned legacy C and matches the original bytes.
- The UHA03 fixture README now describes implemented PPM support. One deferred minor remains: direct raw legacy02/03 slice APIs should reject output slices beyond u32::MAX explicitly; the archive reader is already bounded by the wire format.
- Initial acceptance was interrupted to incorporate review fixes. Its partial evidence is retained separately and is not counted. A stale checkpoint guard rejected the first restart before any parity case ran; the final replay uses clean checkpoints. A later test-module placement fix changed binary source-location data; its earlier partial replay was also excluded and restarted on the exact final executable. Of that final replay, 610 completed cases were retained and the remaining 121 ran in three independent workers with unique staging. Aggregation checks exact case-set equality, no duplicates, all results, and identical binary/oracle/manifest identities; raw segments are retained.

Only macOS ARM64 was executed. Linux, Windows, x86/x86_64 and other native hosts remain unverified here. This is not a new legal assessment of upstream material.

## Final identities

| Executable | SHA-256 |
| --- | --- |
| Final portable Rust | `6bb7c77e4b21380054f969ef29d1fff9d9a5274a6e7a4563a7b43793b5c95597` |
| Starting Rust | `34c33cdedf484984044413954e496caca5653760069c9195e9066940fb97e6eb` |
| Frozen modern C | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |
| Separate UHA02/03 C | `ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df` |

Starting Rust is commit `9a9606fff37aab08201fc015e123b4d64e3e2734`. Campaign changes remain local and uncommitted; the final source manifest and working-tree records identify the measured implementation. The frozen modern C comes from commit `4170fe74aac125a89a0fbc55846a04c774248175`; the separate legacy reference comes from `seb3773/uharc` commit `dde87c26501855069580ea44359b00519f9e4eaf`.

## Measurement contract

C comparisons include Rust improvements predating this campaign; final versus starting Rust isolates this campaign. Each reference comparison is independent: one excluded warmup per binary/operation and eight alternating measured pairs. CPU and peak RSS are per child; verification runs outside timing. Builds, tests, profilers and other controlled timings do not overlap measurements. Caches are warm, without affinity pinning or fsync. Process startup dominates tiny cases. Small changes around 1–2% remain provisional.

The eight standard mode cases use one-MiB prefixes of all 12 Silesia files in a solid archive (12 MiB). The ninth uses full Mozilla, 51,220,480 bytes, with a 32-MiB dictionary/block. All ALZ levels are explicit. Every compressed archive is compared after normalizing only creation time and its dependent header checksum; every extraction is checked against input hashes. Negative changes mean less elapsed time, not a claim about a different compression ratio.

## Starting Rust versus final portable Rust

Times are milliseconds; RSS is MiB. Each arrow is reference → final. CPU, RSS, min/max and samples are independent of wall-clock percentages.

| Mode | Operation | Wall ms | Wall change | CPU ms | Peak RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: |
| m0 | compress | 12.08 → 12.00 | -0.6% | 10.85 → 10.73 | 30.14 → 30.11 |
| m0 | extract | 13.14 → 12.04 | -8.3% | 12.14 → 11.15 | 30.02 → 17.98 |
| mr | compress | 36.82 → 17.50 | -52.5% | 35.56 → 16.21 | 41.58 → 41.56 |
| mr | extract | 15.55 → 15.34 | -1.4% | 14.58 → 14.52 | 29.45 → 29.42 |
| mw | compress | 330.99 → 204.18 | -38.3% | 329.88 → 203.07 | 35.62 → 35.61 |
| mw | extract | 123.65 → 122.55 | -0.9% | 122.73 → 121.63 | 23.42 → 23.41 |
| mz | compress | 374.56 → 299.92 | -19.9% | 373.31 → 298.69 | 41.09 → 41.08 |
| mz | extract | 491.38 → 492.08 | +0.1% | 490.33 → 490.54 | 26.39 → 26.38 |
| mx | compress | 2578.46 → 2497.31 | -3.1% | 2576.39 → 2494.74 | 81.98 → 82.01 |
| mx | extract | 2075.32 → 1965.03 | -5.3% | 2073.98 → 1963.46 | 54.90 → 54.91 |
| m1 | compress | 1770.84 → 1643.37 | -7.2% | 1768.97 → 1641.63 | 132.89 → 84.98 |
| m1 | extract | 350.89 → 351.12 | +0.1% | 349.67 → 350.09 | 26.14 → 26.12 |
| m2 | compress | 2190.99 → 1977.93 | -9.7% | 2188.82 → 1976.43 | 133.52 → 84.92 |
| m2 | extract | 345.04 → 345.37 | +0.1% | 344.01 → 344.36 | 26.10 → 26.08 |
| m3 | compress | 2601.00 → 2308.21 | -11.3% | 2599.14 → 2306.36 | 120.77 → 72.86 |
| m3 | extract | 344.70 → 345.26 | +0.2% | 343.12 → 344.36 | 26.07 → 26.05 |
| m3-32m-mozilla | compress | 15613.73 → 14398.09 | -7.8% | 15606.89 → 14392.57 | 605.34 → 408.34 |
| m3-32m-mozilla | extract | 1170.31 → 1177.51 | +0.6% | 1168.28 → 1175.06 | 100.80 → 100.78 |

## Frozen C versus final portable Rust

Times are milliseconds; RSS is MiB. Each arrow is reference → final. CPU, RSS, min/max and samples are independent of wall-clock percentages.

| Mode | Operation | Wall ms | Wall change | CPU ms | Peak RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: |
| m0 | compress | 12.34 → 11.82 | -4.2% | 11.08 → 10.60 | 42.17 → 30.11 |
| m0 | extract | 11.78 → 12.10 | +2.8% | 10.77 → 11.13 | 29.62 → 18.00 |
| mr | compress | 37.30 → 17.39 | -53.4% | 35.84 → 16.12 | 53.05 → 41.56 |
| mr | extract | 18.76 → 16.06 | -14.4% | 17.73 → 15.00 | 29.05 → 29.42 |
| mw | compress | 315.99 → 205.18 | -35.1% | 314.84 → 204.19 | 41.00 → 35.61 |
| mw | extract | 124.80 → 123.43 | -1.1% | 123.73 → 122.35 | 23.02 → 23.41 |
| mz | compress | 474.86 → 308.52 | -35.0% | 473.59 → 307.29 | 45.00 → 41.08 |
| mz | extract | 487.59 → 498.64 | +2.3% | 486.56 → 497.57 | 26.00 → 26.38 |
| mx | compress | 5941.48 → 2866.31 | -51.8% | 5920.28 → 2853.34 | 97.57 → 82.08 |
| mx | extract | 2397.70 → 2318.21 | -3.3% | 2389.17 → 2314.57 | 54.48 → 54.95 |
| m1 | compress | 2109.40 → 1850.64 | -12.3% | 2106.56 → 1847.88 | 139.50 → 84.98 |
| m1 | extract | 393.87 → 358.46 | -9.0% | 392.66 → 357.26 | 25.72 → 26.12 |
| m2 | compress | 2442.14 → 2180.45 | -10.7% | 2439.43 → 2178.39 | 138.92 → 85.61 |
| m2 | extract | 392.42 → 351.26 | -10.5% | 391.17 → 349.75 | 25.67 → 26.08 |
| m3 | compress | 2743.89 → 2551.78 | -7.0% | 2741.30 → 2549.71 | 129.81 → 72.86 |
| m3 | extract | 388.99 → 351.17 | -9.7% | 387.77 → 350.02 | 25.64 → 26.05 |
| m3-32m-mozilla | compress | 17116.73 → 16659.57 | -2.7% | 17105.45 → 16645.41 | 622.58 → 411.73 |
| m3-32m-mozilla | extract | 1333.14 → 1192.07 | -10.6% | 1330.81 → 1186.38 | 100.41 → 100.78 |

## Archive sizes and equality

| Standard workload | Archive bytes (both references and final) |
| --- | ---: |
| m0 | 12,583,106 |
| mr | 11,989,041 |
| mw | 5,650,362 |
| mz | 4,559,392 |
| mx | 3,722,562 |
| m1 | 4,164,105 |
| m2 | 4,114,519 |
| m3 | 4,089,113 |
| m3-32m-mozilla | 14,467,287 |

## Established workload controls

These are the prior task controls rerun on the final binary. Standard mixed cases are not duplicated. Text, executable, medical/incompressible, tiny, dictionary/pruning, repetitive, escape-heavy, large STORE, many-file and filter/encryption cases are retained. The large Mozilla standard case also covers dictionary wrap; standard and many-file archives cover solid member boundaries. Each row retains eight pairs in each separate reference comparison. Full CPU/RSS, archive sizes, input hashes and raw samples are in the structured evidence. Transform `plain` disables multimedia only; executable filtering remains enabled. `ppm-filtered` retains effective family 1 and is a control, not a claim of PPM multimedia acceleration.

| Control | Wall change vs start, encode / extract | Wall change vs C, encode / extract |
| --- | ---: | ---: |
| ppm: mx-dickens | -1.6% / -2.0% | -40.1% / +16.2% |
| ppm: mx-mozilla | -7.7% / -12.9% | -53.3% / -23.3% |
| ppm: mx-mr | -1.6% / -1.8% | -40.2% / +6.0% |
| ppm: mx-x-ray | -3.8% / -5.6% | -48.4% / -8.7% |
| lz78: mw-dickens | -16.1% / +0.0% | -14.0% / -0.4% |
| lz78: mw-mozilla | -12.5% / -2.1% | -13.4% / +5.7% |
| lz78: mw-mr | -36.4% / -2.1% | -33.5% / -1.4% |
| lz78: mw-x-ray | -43.9% / -1.2% | -40.3% / +1.0% |
| lz78: mw-tiny | -4.2% / -2.7% | -4.7% / +6.4% |
| lz78: mw-prune | -14.1% / -0.9% | -9.9% / -0.3% |
| rle: mr-dickens | -34.7% / -2.9% | -32.9% / -9.6% |
| rle: mr-mozilla | -23.9% / +1.6% | -24.0% / -5.8% |
| rle: mr-literals | -62.4% / -0.0% | -63.0% / -31.6% |
| rle: mr-runs | +0.7% / +0.7% | +4.9% / -1.0% |
| rle: mr-escapes | +0.5% / -33.0% | +12.0% / +23.6% |
| rle: mr-short-runs | +4.9% / -5.3% | +2.6% / +2.4% |
| store: m0-large | +1.9% / -11.3% | -0.3% / -2.7% |
| store: m0-many | -0.5% / -0.9% | +0.4% / +39.8% |
| transforms: plain | -21.3% / -0.2% | -41.8% / -23.2% |
| transforms: filtered | -28.7% / -8.6% | -41.2% / -23.6% |
| transforms: payload | -25.9% / -9.7% | -41.8% / -24.4% |
| transforms: headers | -25.8% / -10.7% | -41.0% / -23.9% |
| transforms: ppm-filtered | +0.2% / -1.4% | -47.6% / -21.2% |
| transforms: lz78-filtered | -4.8% / -8.8% | -5.6% / +5.5% |

## Legacy coverage and decoding

| Version | Original archives | Observed wire methods |
| --- | ---: | --- |
| UHA02 | 48 | 0, 1, 2, 7, 8, 14, 15, 16, 17, 19, 20, 26, 27, 28, 29, 31, 32, 38, 39, 40, 41, 43 |
| UHA03 | 68 | 0, 1, 2, 7, 8, 14, 15, 16, 17, 18, 22, 28, 29, 30, 31, 32, 36, 42, 43, 44, 50, 55, 56, 57, 58, 64, 70, 71, 72 |
| UHA04 | 103 | 0, 1, 2, 4, 7, 8, 14, 15, 16, 17, 18, 19, 24, 30, 31, 32, 33, 34, 35, 36, 40, 46, 47, 48, 51, 56, 61, 62, 63, 64, 67, 72, 78, 79, 80, 82, 83 |

All listed methods have actual original archives; the JSON retains counts and per-file provenance. UHA03 methods 78/79 have no independent valid originals and remain explicitly deferred. Method 80 and SFX wrapping use derived tests, not additional original-corpus coverage. UHA02 expected paths include the independently corrected directory interpretation described in [task 13](codec-performance-13.md); original content hashes agree.

Legacy timing invokes `t`: decoding plus CRC verification, excluding filesystem extraction. One warmup plus eight alternating pairs. Starting Rust has no UHA02/03 decoder, so those comparisons are recorded as unsupported probes rather than speedups; the frozen modern C is also unsuitable for those versions. UHA04 uses the frozen modern C. Tiny cases are not evidence of codec throughput.

| Legacy case | Reference | Wall ms reference → final | Wall change | CPU ms reference → final | RSS MiB reference → final |
| --- | --- | ---: | ---: | ---: | ---: |
| 02-store | c | 3.70 → 3.92 | +5.8% | 2.21 → 2.49 | 5.53 → 5.83 |
| 02-combined1 | c | 32.66 → 41.47 | +27.0% | 30.88 → 39.71 | 6.36 → 6.89 |
| 02-combined2 | c | 32.52 → 41.10 | +26.4% | 30.73 → 39.29 | 6.36 → 6.91 |
| 02-combined3 | c | 32.82 → 42.01 | +28.0% | 30.79 → 40.19 | 6.34 → 6.88 |
| 02-rle | c | 6.86 → 6.68 | -2.6% | 5.10 → 4.80 | 5.47 → 5.77 |
| 02-lz78 | c | 19.08 → 16.56 | -13.2% | 17.06 → 14.66 | 5.22 → 5.47 |
| 03-combined2 | c | 12.63 → 8.78 | -30.5% | 10.91 → 6.95 | 5.28 → 6.00 |
| 03-lz78 | c | 7.69 → 7.58 | -1.5% | 6.13 → 5.90 | 5.22 → 5.98 |
| 03-ppm | c | 373.83 → 81.06 | -78.3% | 371.49 → 78.98 | 24.73 → 22.93 |
| 03-lzp | c | 12.97 → 12.66 | -2.4% | 11.25 → 10.88 | 7.27 → 7.47 |
| 03-combined1 | c | 11.92 → 8.18 | -31.4% | 10.48 → 6.67 | 5.28 → 6.00 |
| 03-store | c | 3.22 → 3.45 | +7.1% | 1.87 → 2.05 | 5.20 → 5.97 |
| 03-combined3 | c | 6.65 → 6.18 | -7.0% | 5.17 → 4.73 | 5.27 → 5.98 |
| 03-rle | c | 3.12 → 3.40 | +8.9% | 1.76 → 2.05 | 5.09 → 5.85 |
| 04-alz2 | start | 74.25 → 74.04 | -0.3% | 72.30 → 72.09 | 8.91 → 8.91 |
| 04-alz2 | c | 90.29 → 75.12 | -16.8% | 88.30 → 73.04 | 9.53 → 8.91 |
| 04-alz3 | start | 61.73 → 61.57 | -0.3% | 59.61 → 59.55 | 8.89 → 8.91 |
| 04-alz3 | c | 68.80 → 61.23 | -11.0% | 66.89 → 59.34 | 9.47 → 8.91 |
| 04-lz78 | start | 17.19 → 16.96 | -1.3% | 15.34 → 15.35 | 8.28 → 8.26 |
| 04-lz78 | c | 19.70 → 17.31 | -12.1% | 17.97 → 15.50 | 9.44 → 8.25 |
| 04-ppm | start | 281.02 → 281.07 | +0.0% | 278.53 → 278.75 | 30.72 → 30.73 |
| 04-ppm | c | 263.74 → 280.27 | +6.3% | 261.58 → 277.93 | 29.56 → 30.73 |
| 04-lzp | start | 96.89 → 96.29 | -0.6% | 94.81 → 94.21 | 12.50 → 12.48 |
| 04-lzp | c | 118.68 → 97.65 | -17.7% | 116.64 → 95.42 | 11.67 → 12.48 |
| 04-store | start | 4.09 → 4.01 | -1.9% | 2.59 → 2.52 | 7.12 → 7.09 |
| 04-store | c | 3.92 → 4.05 | +3.3% | 2.47 → 2.63 | 9.05 → 7.08 |
| 04-alz1 | start | 74.37 → 74.40 | +0.0% | 72.43 → 72.41 | 8.91 → 8.91 |
| 04-alz1 | c | 90.18 → 75.00 | -16.8% | 88.17 → 72.92 | 9.53 → 8.92 |
| 04-rle | start | 4.84 → 4.94 | +2.1% | 3.26 → 3.21 | 6.98 → 6.95 |
| 04-rle | c | 5.19 → 4.47 | -13.9% | 3.60 → 3.06 | 8.91 → 6.95 |
| 03-ppm-filt_fax_mx | c | 182.83 → 42.07 | -77.0% | 180.30 → 39.92 | 24.89 → 23.00 |
| 03-ppm-ppm_md1 | c | 430.09 → 113.42 | -73.6% | 427.29 → 111.13 | 24.01 → 21.61 |
| 03-ppm-pwph_mx | c | 250.61 → 67.24 | -73.2% | 248.30 → 65.03 | 24.41 → 21.92 |
| 03-ppm-single_image_mx | c | 114.00 → 27.57 | -75.8% | 111.60 → 25.49 | 23.81 → 21.16 |
| 03-ppm-single_one_mx | c | 4.73 → 4.58 | -3.1% | 3.13 → 3.01 | 23.62 → 20.88 |
| 03-ppm-single_random_mx | c | 73.16 → 27.07 | -63.0% | 71.00 → 24.89 | 23.86 → 21.09 |
| 03-ppm-single_sound_mx | c | 180.60 → 49.17 | -72.8% | 177.91 → 46.92 | 24.12 → 21.41 |
| 03-ppm-single_text_mx | c | 70.41 → 21.70 | -69.2% | 68.36 → 19.84 | 23.98 → 21.45 |
| 03-ppm-single_zeros_mx | c | 7.82 → 5.26 | -32.7% | 6.05 → 3.74 | 23.81 → 21.11 |

## Retained decisions and next investigation

The final numbers above supersede historical timings for this executable. Earlier reports explain each mechanism and why alternatives were rejected; they are not additive speedups.

| Area | Evidence and remaining work |
| --- | --- |
| ALZ | [Search](codec-performance-02.md) retained bounded word comparisons; [parser](codec-performance-03.md) and [decoder](codec-performance-05.md) trials were rejected. [Density storage](codec-performance-04.md) reduces memory with an explicit normal-mode time tradeoff. Next candidates are an ALZ-only binary range-decoder experiment (the shared trial helped ALZ but regressed LZP), or newly profiled search/model costs while preserving match/tie decisions. These are hypotheses, not promised gains. |
| LZP / PPM | [LZP](codec-performance-06.md) escape sums and [PPM](codec-performance-07.md) record locality are retained. Context traversal/model maintenance remain plausible targets; new profiling must establish the current distribution before another layout change. |
| LZ78 / RLE | [LZ78](codec-performance-08.md) indexed roots/lazy clearing and [RLE](codec-performance-09.md) bulk literals/direct short-token stores are retained. Revisit decoder phrase reconstruction and escape/short-run costs only with the unfavorable controls retained. |
| STORE / I/O | [Borrowed STORE payload](codec-performance-10.md) removes a decoded copy. Prior profiling found CRC and filesystem work important, especially for many files. Streaming or parallel I/O is a broader ownership/publication design, not a claimed gain in this campaign. |
| Shared transforms | [Range coder](codec-performance-11.md) trials were rejected; [multimedia constant-stride loops](codec-performance-12.md) retained. CRC, encryption and other filters have no claimed algorithmic gain here. |
| Legacy | [02/03/04 audit](codec-performance-13.md) and [03 PPM](codec-performance-13a.md) establish available-corpus behavior. Keep version-specific references and resolve original78/79 coverage only when requested. |
| Compiler | [PGO/native](codec-performance-14.md) regressions were confirmed; portable settings remain unchanged. A future training or target experiment must retain held-out and legacy controls. |

## Cleanup and repository state

Removed 24 reproducible experiment compilation-cache directories, reclaiming 1,468,375,040 allocated bytes (1.37 GiB). Frozen741-artifact reference bundle, corpus, original fixtures, starting/final Rust executables, both C executables, retained snapshots, raw measurements, source scripts and the uncommitted ledger remain. The structured cleanup inventory records exact paths and allocated bytes removed. No broad untracked-file cleanup is used.

The core still forbids unsafe code. Cargo manifests, lockfile, release defaults and workflow files are unchanged; no new C dependency or production instrumentation was introduced. GitHub repository Actions permissions were read as `enabled: false`; no run, push, commit, merge or release was invoked.

## Recorded decisions and limits

- Ruling: execute only task 3, preserve prior uncommitted changes, and use existing isolated performance checkout — user requested the next task.
- Ruling: preserve proportional verification and do not invent failing behavior for a byte-preserving optimization — user instruction and campaign measurement contract; meaningful equivalence/independent parity checks will precede claims.
- Ruling: execute only requested task 4; preserve proportional verification, existing uncommitted work and disabled GitHub Actions.
- Ruling: execute only task 5 requested by the user; preserve uncommitted prior tasks and disabled Actions.
- Ruling: use proportional behavioral/equivalence tests for this byte-preserving optimization, not invented failing behavior or full unrelated suites — user instruction and campaign measurement rules.
- Ruling: extraction-specific timing reuses the established uharc-dev schedule/measure/tree verification on existing pinned C archives, via an isolated Rust harness. It avoids repeated compression while screening decoder-only mechanisms; final retained shared-model edits still receive encoder controls. All samples, input/archive pins, harness sources and CPU/RSS measurements are retained.
- Ruling: inspect ByteModel::decode_context as the measured literal-decoder path even though task 5 names adjacent ALZ model files — it is within the decoding objective; no production edit to it was retained.
- Ruling: do not repeat compression timing or the 290-case full archive replay after restoring the exact task-4 executable — both experimental code changes are rejected, source invariants and c6dd binary identity are verified. Fresh focused tests and extraction checks remain required and passed; no historical parity result is presented as fresh.
- Ruling: execute only requested task 6, preserve uncommitted work and disabled Actions. Proportional behavioral tests govern performance edits; do not invent a correctness failure or repeat unrelated suites.
- Ruling: selected LZP cases plus all-mode metadata/writer/isolation controls cover this local encoder query edit; full 731 replay remains final campaign acceptance. No shared range/probability/transform edits, no history state edits, no workflow changes. New report codec-performance-06.md/json and plan/index updates preserve every trial, raw samples, profile source and full replay. Task 7 remains pending.
- Ruling: execute only task 7 requested now; preserve uncommitted prior work and disabled Actions. Existing proportional equivalence tests govern byte-preserving edits; do not invent correctness failures.
- Ruling: add private record_table module for the measured PPM layout experiment — within task-7 owned-record scope. Use isolated copy of existing Rust benchmark with only workload selection changed to compare mixed input and separate Dickens/Mozilla/mr/x-ray one-MiB prefixes; production developer tooling and timing/verification pipeline stay unchanged.
- Ruling: local PPM record-layout edit receives all112 effective-mode cases plus focused state/isolation tests; full731 remains final acceptance under the campaign contract. Rejected query code removed; kernel retains only independent interval coverage. Reports codec-performance-07.md/json and plan/index updates preserve raw samples, both profiles, selected full replay, source snapshots and build-time benchmark dependencies. No commit/stage/push/Actions/task8 work.
- Ruling: execute only requested task8; preserve uncommitted prior work and disabled Actions. Existing isolated performance branch remains appropriate. Use proportional equivalence tests rather than inventing pre-existing failures.
- Ruling: run only task9 for this user request; final branch review remains task15. Reuse isolated benchmark infrastructure with only seven-workload preparation changed; generated16MiB literals/runs/escape/short-run streams prevent startup dominating codec diagnostics. No controlled measurement overlaps builds/tests/profiles/parity/other benchmarks. No workflow/dependency/commit changes.
- Task11 start: preserve task10 CLI1062bfb3 and all prior sources. Read rejected historical preallocation/single-byte-emission trials; do not repeat without new evidence. Hypothesis: binary range decoding can select by code versus unit*split, avoiding code/unit division and transient pending-threshold state while retaining all bounds/error semantics. Isolated baseline profiles cover five codec families in both directions; inspect emitted ARM64 code. Ruling: existing behavior is correct, so the new differential boundary/truncation/carry tests are expected to pass the baseline; do not invent a behavioral failure solely for an optimization. Nine range checks pass before editing. The oracle is the unchanged public threshold/remove path plus frozen C streams. Work only task11; whole-branch review stays task15, no commits/push/workflows.
- Task12 start: pin preceding Rust1062bfb3 and all source identities. Measure CRC, executable/multimedia/fax transforms, crypto key/stream and bounded readers independently. Hypothesis: per-byte dynamic multimedia stride/direction costs can be specialized without altering history or channel phase. Ruling: behavioral equivalence tests should pass baseline; no artificial failing correctness test. Execute task12 only, preserve prior uncommitted work and disabled Actions. Controlled timing remains sequential.
- Task15: Ruling: perform the required fresh whole-branch code review before expensive final acceptance, then complete its evidence assessment with the final report — all implementation tasks are finished, and this ordering lets any correctness fix enter the one final measurement set — cost if wrong: report findings could still require revalidation. Review includes working-tree and untracked sources because campaign changes are intentionally uncommitted.
- Task15: Ruling: this acceptance/documentation task has no new behavior to drive with an artificial failing test; run the complete specified gates instead — any substantive review fix still requires a reproducing RED/GREEN test — cost if wrong: no extra implementation test absent a demonstrated behavior change.
- Task15: Ruling: retain the plan workspace and ledger because the campaign is uncommitted; cleanup is limited to reproducible experiment build outputs after evidence is archived — user has not authorized commits or branch publication — cost if wrong: some local scratch storage remains.
- Final: Ruling: re-grade the stale legacy03 fixture README as Important documentation correctness — it instructs users to expect ten implemented PPM cases to fail, directly contradicting available support and the final acceptance deliverable; correct its status in this task — cost if wrong: a documentation-only change beyond the originally named indexes.
- Final: Ruling: independent original UHA03 methods78/79 remain unverified — user explicitly deferred fixture acquisition; malformed-input tests establish bounds only — cost if wrong: valid archives for those methods may reveal compatibility defects.
- Final: Ruling: absent original method80/SFX variants remain a separate coverage limit — independently C-checked derived method80 filtering and synthetic SFX witnesses verify their exercised paths without claiming original-producer coverage — cost if wrong: unseen original variants may differ.
- Final: Ruling: platform and redistribution conclusions stay limited to available macOS ARM64 execution and pinned upstream notices — no other host or independent legal assessment was available — cost if wrong: platform-specific defects or rights questions remain outside this acceptance.
- Task15: Ruling: after the test-only module relocation, preserve the completed206+206 full suites and rerun the moved test in debug/release — reconstruction of the former file matches its pinned hash, proving production text unchanged — cost if wrong: no second full workspace run for a nonbehavioral layout change; final exact-binary731 modern+219 legacy replay still runs.
- Task15: Ruling: retain610 completed cases on the exact final binary and partition the remaining121 case IDs into three independent parity workers — inspected staging is per-report and source reads are immutable; no controlled timings run concurrently — cost if wrong: aggregate accounting could omit/duplicate a case, prevented by exact selected-ID set equality, disjointness, identical binary/oracle/manifest hashes and all731 per-case results. Preserve the interrupted prefix and raw shard reports; discard the interrupted active case and rerun it in its shard.
- Final: Ruling: keep perf/codec-throughput and its worktree as-is after acceptance — this task explicitly remains local and user has not requested integration — cost if wrong: branch integration remains a later user decision.
- Final: Ruling: the review's initially deferred final evidence judgment is now resolved by independent assessment of completed measurements and validation — all105 comparisons and stated gates agree with raw records — cost if wrong: finite-corpus/single-host limits still apply and are explicitly retained.

Deferred minor: raw legacy02/03 direct-call output slices beyond u32::MAX need an explicit early limit check. Available original archive decoding remains bounded.
