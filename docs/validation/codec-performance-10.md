# Codec performance task 10: STORE and archive I/O

Date: 2026-11-24. **Complete: retain borrowing of validated UHARC 0.6 STORE payloads.**

The archive reader already owns and decrypts the archive bytes. STORE extraction now validates a range in that existing allocation, instead of allocating, initializing and copying another unpacked-size buffer. It also bypasses the STORE-only member-end vector. Compressed modes and legacy UHARC 0.4 keep their existing owned decoding dispatch.

Decoder options are still validated first. Member totals were checked while parsing the immutable tables; the stored range is bounded to unpacked size and every member CRC is checked before any data is returned or cached. A bad later member still prevents access to an earlier valid member. Trailing packed bytes remain ignored. Public APIs, archive serialization, metadata preflight, encryption sections, SFX framing, filesystem publication and cleanup are unchanged. No unsafe code, dependencies or release flags were added.

## Compared with preceding Rust

Eight alternating measured pairs plus one excluded warmup per executable/operation. Negative percentages mean less time. Creation is an unchanged-path control, not a task-10 optimization.

| Workload | Creation wall change | Extraction previous → current (ms) | Extraction wall change | Extraction CPU change | Extraction RSS (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Mixed 12 MiB / 12 files | +0.42% | 14.81 → 13.63 | -7.94% | -7.91% | 30.04 → 18.02 |
| 128 MiB / one file | -1.23% | 99.04 → 86.84 | -12.32% | -13.35% | 262.00 → 133.99 |
| 4 MiB / 1,024 files | +0.28% | 265.42 → 272.11 | +2.52% | +1.61% | 14.47 → 10.42 |

Large-file extraction takes **12.3% less time** and uses **128 MiB less peak resident memory**, a roughly **49% reduction**. Mixed extraction takes **7.9% less time**. Small-file extraction takes **2.5% more time** in this comparison; the eliminated copy is tiny relative to filesystem work, so no small-file speed improvement is established. That unfavorable result is retained. Creation medians are within about 1.3% of preceding Rust.

The saved payload allocation is deterministic; measured RSS also includes allocator behavior, mappings and unrelated archive state. This remains an in-memory archive reader: archive reads, CRC scans and output writes still happen.

## Fresh frozen-C comparison

A separate eight-pair run compares current Rust with the pinned C executable. These values include the earlier Rust work, not only this task.

| Workload | Creation C → Rust (ms) | Creation time change | Extraction C → Rust (ms) | Extraction time change | Extraction RSS C → Rust (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Mixed 12 MiB / 12 files | 13.43 → 13.41 | -0.13% | 13.23 → 14.10 | +6.58% | 29.63 → 18.02 |
| 128 MiB / one file | 107.39 → 98.98 | -7.83% | 85.50 → 85.25 | -0.29% | 261.59 → 133.98 |
| 4 MiB / 1,024 files | 121.78 → 118.15 | -2.98% | 195.76 → 258.71 | +32.15% | 13.77 → 10.41 |

Large STORE extraction is effectively tied with C (−0.3%), with about half its peak memory. Rust still takes **6.6% longer** on mixed extraction and **32.2% longer** for 1,024 small files. The C gap is not solved universally. The small mixed CLI operation lasts only about 14 ms, so startup and host variation are significant. The two-pair baseline screen is preserved separately and is not used for final speed claims.

Creation peak RSS, recorded as an unchanged-path control:

| Workload | Previous Rust → current Rust (MiB) | C → current Rust (MiB) |
| --- | ---: | ---: |
| Mixed 12 MiB / 12 files | 30.16 → 30.16 | 42.17 → 30.16 |
| 128 MiB / one file | 262.00 → 262.00 | 390.02 → 262.01 |
| 4 MiB / 1,024 files | 15.39 → 15.45 | 18.82 → 15.45 |

## Where the time goes

The isolated, instrumented preceding-Rust CLI records four passes after one excluded warmup. The following are median milliseconds, not production speed claims. Read/write spans include allocation, checks and filesystem calls; they are not cold-disk latency measurements. Solid aggregation includes progress updates, and framing includes reservation plus the overlapping move and table appends.

| Workload | Source read | Solid aggregation | Framing move | Archive read | Decode allocation/copy | Member CRC | Extraction output writes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Mixed 12 MiB / 12 files | 1.713 | 0.793 | 0.228 | 2.024 | 0.813 | 3.265 | 11.060 |
| 128 MiB / one file | 24.339 | 8.329 | 4.695 | 23.295 | 9.590 | 34.635 | 65.232 |
| 4 MiB / 1,024 files | 13.371 | 0.332 | 0.080 | 0.476 | 0.286 | 1.061 | 156.359 |

For 1,024 small files, output writes alone take about 156 ms while decode allocation/copy costs about 0.29 ms. For 128 MiB, removing the decoded buffer saves a much larger allocation and roughly 9.6 ms of measured baseline work. These spans omit other CLI work and should not be summed into a claimed total. Instrumentation adds overhead; all 15 profile archives and extracted trees match the pinned baseline.

Creation output-write medians are 1.80 ms for mixed input, 59.66 ms for the large file and 0.60 ms for the many-member archive. Those write spans include safe publication checks and filesystem work.

The writer already reuses its payload allocation from the earlier ownership task. Its remaining solid aggregation and framing movement measure about 8.3 and 4.7 ms on 128 MiB. A streaming STORE writer would need broader source ownership, shared serialization and atomic-publication work; the measured CPU costs do not justify that complexity in this task. Source buffers and the assembled archive remain on creation. Atomic replacement and failure cleanup have not been weakened to chase C’s many-file timings. CRC and shared transformations have their own upcoming task.

## Metadata and SFX, measured separately

These are extraction-only Rust-versus-Rust comparisons using the same fixed preceding-Rust archive. They are not C-comparable. Eight alternating pairs plus excluded warmups verify every extracted file hash, modification time and permission mode outside the timed interval.

| Workload | Previous → current (ms) | Wall change | CPU change | RSS (MiB) |
| --- | ---: | ---: | ---: | ---: |
| metadata-many | 346.90 → 345.14 | -0.51% | -0.76% | 15.20 → 11.11 |
| metadata-sfx-encrypted-large | 246.95 → 210.64 | -14.70% | -4.81% | 261.94 → 133.92 |

The first case restores metadata for 1,024 files. The second restores one 128 MiB file from an archive with metadata, password-encrypted data and headers, and an MZ-prefixed test SFX stub. It validates SFX archive handling, not execution of an actual self-extractor. Metadata and encryption code are unchanged; these are workload-specific extraction observations, not a claim that metadata restoration or encryption itself got faster. All 36 extracted trees and mtime/mode checks pass.

## All-mode controls and correctness

Two-pair controls on the unchanged compressed-payload path check archive bytes, output trees and gross timing/memory regressions. They are screening evidence, not confirmed codec speed claims.

| Mode | Creation wall change | Extraction wall change | Extraction RSS previous → current (MiB) |
| --- | ---: | ---: | ---: |
| mr | +0.15% | +3.76% | 29.54 → 29.54 |
| mw | +1.06% | +0.82% | 23.45 → 23.45 |
| mz | -1.47% | -0.36% | 26.45 → 26.45 |
| mx | +0.35% | -1.39% | 54.94 → 54.98 |
| m1 | -2.55% | +1.67% | 26.16 → 26.19 |
| m2 | +0.75% | -0.15% | 26.11 → 26.16 |
| m3 | +0.60% | -1.36% | 26.08 → 26.08 |

- **67 selected STORE reference cases pass**, selected by the last effective `-m0` option across gate, expanded and corpus manifests. All normalized archive bytes match. Both C and Rust archives pass **134 archive tests and 134 extractions**.
- **48 checks pass in debug and 48 in release** across engine unit tests, archive reading/writing, metadata format, filesystem, operation isolation, CLI commands, metadata, selection, process handling and live terminal progress.
- A new storage-invariant test first fails on preceding Rust, then proves that decode, member and decoded-parts calls reuse decrypted payload addresses across plain, password and SFX fixtures. This was an optimization requirement, not an existing correctness defect.
- New behavior checks reject a corrupted later member before exposing an earlier member, retain failure on repeated calls, reject short STORE payloads and ignore extra packed bytes. Existing checks cover empty members/archives, all modes, filters, metadata preflight, write/flush/seek failures, atomic cleanup, concurrent/reentrant jobs and legacy branches.
- Four sequential benchmark runs verify **168 normalized archives and 168 extracted trees**, including warmups. Profiles add 15 archive/tree pairs; metadata comparisons add 36 trees.
- Clippy with warnings denied, formatting and whitespace checks pass. Earlier task sources, untracked PPM table implementation and build settings are pinned and unchanged.
- The full 731-case replay remains task 15. This task changes only reader storage for UHA06 STORE; no serializer, range coder, transform, legacy codec or compressed decoder was modified. All-mode controls cover the shared enum’s owned branch.

## Reproduction and limits

Host: macOS 27.2.1 ARM64; Rust 1.98.1 / LLVM 22.1.8; ordinary release, thin LTO, one codegen unit. Warm OS cache, no affinity, cache flushing or fsync. CPU and peak RSS use per-child wait4; verification is outside timing. Controlled measurements do not overlap builds, tests, profiles, parity or other benchmarks. Background host activity and filesystem variation remain limitations. No cross-platform speed guarantee is implied.

Inputs: the usual twelve one-MiB Silesia prefixes; a 128 MiB file made from 128 repetitions of the Mozilla prefix; and 1,024 four-KiB files made from the Dickens prefix. Metadata-off runs use fixed mtimes and modes and independent normalized archive/tree verification.

| Executable | SHA-256 |
| --- | --- |
| Preceding Rust | `53b63593ee4ec6666aed5e873f4908a116bf7288d05db3fad90e9648087f810c` |
| Retained Rust | `1062bfb33ea399663c1fb52a589b882bd4e9b7f2d5d83d9db1144f9855257148` |
| Frozen C | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |

The [JSON evidence](codec-performance-10.json) preserves samples, commands, input/archive hashes, selected parity replay, baseline/source identity, harness/profiler sources, build manifests and logs. Diagnostic hooks are confined to an ignored isolated engine copy; ordinary release binaries contain none. Prior task changes remain uncommitted.

No commit, push, release or hosted workflow was performed. GitHub Actions remain disabled. **Task 11 is next: shared range coding.**
