# Codec performance task 8: LZ78 dictionary and bitstream

Date: 2026-11-24. **Complete: retain the literal-root child index with lazy row clearing.**

The encoder now looks up children of literal roots directly in a private table. Deeper phrases still use the original sibling chains. The canonical dictionary retains exactly the same insertion order, numeric codes, width transitions, ratio resets and pruning/compaction. The index follows those chains after compaction and never assigns codes itself. The decoder and bit-writer production implementations remain unchanged.

The index adds **128.5 KiB per allocated encoder**: 65,536 two-byte child entries plus 256 two-byte tails, excluding Vec bookkeeping and allocator overhead. Its allocation is reused with the encoder. Empty input returns without allocating the child table, and decoding does not allocate this index. A missing tail invalidates a row; its 512 bytes are cleared only before the first insertion after reset. No unsafe code, dependency, global state or public interface was added.

## Comparison with preceding Rust

Eight alternating measured pairs, with one excluded warmup per executable and operation. Negative percentages mean less elapsed time. Each workload is reported separately.

| Workload | Creation wall | Extraction wall | Creation CPU | Extraction CPU |
| --- | ---: | ---: | ---: | ---: |
| Mixed 12 MiB | -37.19% | +0.90% | -37.23% | +0.40% |
| Dickens 1 MiB | -14.89% | +0.32% | -15.22% | -0.01% |
| Mozilla 1 MiB | -12.35% | -0.02% | -12.92% | -0.30% |
| mr 1 MiB | -35.73% | +1.14% | -37.22% | +0.72% |
| x-ray 1 MiB | -41.27% | -0.63% | -41.84% | -0.29% |
| One byte | -2.28% | -1.83% | -2.57% | -2.83% |
| Eight-symbol pruning 1 MiB | -13.25% | -3.50% | -14.11% | -3.16% |

On mixed input, creation takes **37.2% less time** (0.3256 → 0.2045 seconds), about **1.59× the throughput**. All eight paired creation samples favor the candidate for each substantive workload. The separate text, binary and pruning workloads improve by 12–41%. The one-byte case takes about 2.6 ms and is dominated by startup; its small difference is inconclusive. Decoder source is unchanged, and small extraction differences are treated as controls rather than decoder optimization claims.

## Fresh comparison with frozen C

This is a separate eight-pair comparison with the immutable C binary. It includes earlier retained Rust improvements; only the preceding-Rust table isolates task 8.

| Workload | Creation C → Rust (s) | Creation time | Extraction C → Rust (s) | Extraction time |
| --- | ---: | ---: | ---: | ---: |
| Mixed 12 MiB | 0.3164 → 0.2058 | -34.97% | 0.1255 → 0.1273 | +1.41% |
| Dickens 1 MiB | 0.0266 → 0.0234 | -12.01% | 0.0149 → 0.0148 | -0.82% |
| Mozilla 1 MiB | 0.0170 → 0.0145 | -14.59% | 0.0106 → 0.0114 | +8.09% |
| mr 1 MiB | 0.0272 → 0.0183 | -32.78% | 0.0095 → 0.0095 | +0.59% |
| x-ray 1 MiB | 0.0481 → 0.0290 | -39.67% | 0.0132 → 0.0133 | +0.70% |
| One byte | 0.0028 → 0.0028 | +1.78% | 0.0033 → 0.0032 | -3.54% |
| Eight-symbol pruning 1 MiB | 0.0246 → 0.0215 | -12.74% | 0.0106 → 0.0107 | +1.19% |

Mixed creation uses **35.0% less time than C**, about **1.54× the throughput**. Extraction is close on most measured inputs, but **Mozilla extraction remains 8.1% slower than C**. Tiny-file creation is +1.8%, an inconclusive startup-scale difference. This is not a claim that Rust wins in every direction or on every input.

Peak process resident memory, in MiB:

| Workload | Creation previous Rust → current | Extraction previous Rust → current | Creation C → Rust | Extraction C → Rust |
| --- | ---: | ---: | ---: | ---: |
| Mixed 12 MiB | 35.64 → 35.65 | 23.45 → 23.45 | 40.98 → 35.65 | 23.00 → 23.45 |
| Dickens 1 MiB | 7.53 → 8.42 | 6.38 → 6.38 | 7.97 → 8.42 | 5.95 → 6.38 |
| Mozilla 1 MiB | 8.38 → 8.27 | 6.72 → 6.73 | 7.80 → 8.27 | 6.34 → 6.73 |
| mr 1 MiB | 7.47 → 8.36 | 6.30 → 6.31 | 7.91 → 8.36 | 5.89 → 6.31 |
| x-ray 1 MiB | 8.39 → 8.28 | 6.75 → 6.75 | 7.81 → 8.28 | 6.33 → 6.75 |
| One byte | 5.94 → 5.97 | 5.97 → 5.98 | 5.97 → 5.97 | 5.56 → 5.98 |
| Eight-symbol pruning 1 MiB | 7.55 → 8.44 | 6.38 → 6.39 | 7.98 → 8.44 | 5.97 → 6.39 |

Process RSS also includes archive buffers, allocator behavior and mapped pages. It does not measure the index in isolation; the explicit 128.5 KiB storage increase remains the memory tradeoff even where peak RSS varies downward.

## Profiling, reset costs and rejected trials

Fresh baseline diagnostics cover sibling lookup, dictionary prepare/reset/pruning/compaction, bit emission, bit reading and decoded phrase expansion. Per mixed-input pass:

| Work | Count |
| --- | ---: |
| Root hits / misses | 2,303,095 / 1,310,225 |
| Root sibling comparisons | 49,177,728 |
| Deeper hits / misses | 6,365,808 / 2,303,094 |
| Deeper sibling comparisons | 22,291,615 |
| Encoder dictionary resets / prunes | 3,066 / 136 |
| Bit-field writes / emitted bytes | 4,135,159 / 5,650,168 |
| Bit-field reads | 6,320,476 |
| Expanded phrases / copied bytes | 3,613,320 / 12,280,157 |

The root comparisons motivated the index. Decoded phrases average only 3.4 bytes; copy and bit-reader samples approach the timer floor, so there is no evidence here for a bulk phrase-copy rewrite. Dictionary pruning and canonical compaction remain untouched.

**The first index version was not accepted as-is.** It cleared the entire child table at every reset. Mixed creation improved by 38.8%, but the separate Mozilla workload regressed by 12.24%, and a second eight-pair Mozilla run confirmed the regression. Mozilla has 2,417 dictionary resets per MiB but only 912,409 root sibling comparisons; a full-table reset was too expensive for that workload. The retained version invalidates tails and clears rows on first use. Mozilla then improves by 12.35% versus preceding Rust. Both unfavorable runs remain in the evidence.

Index maintenance work per pass, measured by isolated counters:

| Workload | Index clears | Rows cleared lazily | Whole-table clear bytes | Lazy tail + row clear bytes |
| --- | ---: | ---: | ---: | ---: |
| Mixed 12 MiB | 3,202 | 513,051 | 421,331,968 | 264,321,536 |
| Mozilla 1 MiB | 2,418 | 383,721 | 318,170,112 | 197,703,168 |

These byte counts describe requested clearing work, not measured memory-bus traffic, and exclude the initial Vec initialization. Preparation, clearing and rebuild costs are included in the production CLI measurements. In the mixed diagnostics, eager clear spans total about 7.56 ms per pass; lazy tail invalidation totals about 0.053 ms, with separate row-clearing and rebuild spans recorded. Each lazy row span is only about 17 ns and is timed on every call, so clock/probe overhead is material. Inclusive spans also overlap; summing them or comparing their sums as exclusive CPU time would be misleading. The uninstrumented paired CLI results decide retention.

| Trial | Mixed creation screen | Mixed extraction screen | Decision |
| --- | ---: | ---: | --- |
| Direct index with whole-table clearing | -38.08% | +2.64% | Replace reset strategy after confirmed Mozilla regression |
| Reserve output once per bit field, on top of the index | +0.70% | +0.68% | Reject: no measurable benefit |
| Direct index with lazy row clearing | -37.96% | -2.08% | Retain after seven-workload confirmation |

Screens use two pairs and are only trial filters. The writer trial is compared with the indexed CLI, independently from the lookup change; it is fully removed. All retained production bit widths, bit order, literal handling and terminal padding match the baseline.

## Correctness and validation

- **100 independent LZ78 reference cases pass**, selected by effective `-mw` options across expanded, gate and corpus manifests. They cover dictionary sizes, buffer transitions, solid/multiple members, filters, encryption and full Silesia/compressed input. Normalized archives and payload bytes match the frozen reference.
- Both C and Rust archives pass **200 archive-test commands and 200 extractions**. The full 731-case replay remains task 15; this local edit does not change shared serialization, transforms or range coding.
- **Eight focused checks pass in debug and eight in release**: two private tests, five core integration tests and the CLI original-fixture suite. The CLI suite checks 26 original archives, including pruning at all dictionary caps, escaped literals, code-width changes, special codes and run boundaries.
- The new index test compares all root/byte queries and missing-child tails with independent sibling walks before and after insertion, compaction, capacity changes and reset. Its initial rebuild stub failed after compaction; the completed rebuild passes. This validates a new cache invariant, not a pre-existing codec bug.
- An independent bit-by-bit oracle covers widths 1–16, residual offsets 0–7, masked upper bits, output-capacity crossings, wrapping counters and terminal zero padding. It passes the original and experimental writer and remains useful contract coverage.
- Existing tests cover reuse, independent/concurrent encoders, malformed and truncated streams and output bounds. The canonical dictionary and decoder sources are verified unchanged.
- Eight sequential benchmark runs verify **468 normalized archives and 468 extracted trees**, including warmups. Six isolated profile runs verify **14 payload outputs**. Mixed archive size remains **5,650,362 bytes**, normalized SHA-256 `6f9ec601eb72600fe2d9d0bcfd51c71694f56ec03e1e997347a65c5a14f8cab2`.
- Workspace Clippy with warnings denied, formatting and whitespace checks pass. Two new test expressions were adjusted to Clippy’s preferred `is_multiple_of` spelling; the production executable hash remains unchanged. Prior ALZ, LZP and PPM work is preserved.

## Measurement boundary and reproduction

The mixed workload is twelve one-MiB Silesia prefixes. Separate inputs use the Dickens, Mozilla, mr and x-ray prefixes, one byte, and a deterministic one-MiB eight-symbol stream that pressures pruning. Ordinary `-mw` flags are unchanged. An isolated copy of the existing Rust benchmark modifies only workload selection/preparation; its sequential timing, process CPU/RSS measurement and independent archive/tree verification remain intact. Unknown-case and odd-repetition guards pass.

No controlled benchmark overlaps compilation, tests, profiling, parity or another benchmark. Verification is outside timing. Caches are warm; there is no CPU affinity, cache flush or fsync. Background activity and host frequency remain limitations. Small percentage changes and startup-scale cases are inconclusive. These measurements describe macOS ARM64, not all CPUs or platforms.

Branch `perf/codec-throughput` is based on main `9a9606fff37aab08201fc015e123b4d64e3e2734`. Prior tasks remain uncommitted. Host/toolchain: macOS 27.2.1 ARM64, Rust 1.98.1 / LLVM 22.1.8, ordinary release with thin LTO and one codegen unit.

| Executable | SHA-256 |
| --- | --- |
| Preceding Rust | `bd3fb7b60cd46936cd9860cfc552654be151c9462ca7944d6b9e6de57433b518` |
| Rejected eager-clear index | `9b1d4de7acc528ef6e1f0630e8dcdca0804ac9fbd20d5fcda730f336c898fd49` |
| Rejected writer-reservation trial | `33405e344ed1e4912e8bf59e8e45b4a1d764fc5757ae1bcd0508157610977153` |
| Retained lazy-clear index | `a8c16832499a4423c35084e878b9669e2fe9c1943c9c78a81a53871cdd1a3b2f` |
| Frozen C | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |

The [JSON evidence](codec-performance-08.json) preserves all samples, commands, inputs, archive identities, selected parity cases, replay results, logs, baseline/trial/final sources, profiler sources and standalone benchmark files. The task-7 untracked PPM record module is pinned explicitly. The standalone benchmark was built during the writer trial; its build-time core is identified separately, while timed operations use the external pinned CLIs. Restore sources with fresh modification times and verify executable hashes to avoid stale Cargo artifacts.

No commit, push, release or hosted workflow was performed. GitHub Actions remain disabled. **Task 9 is next: RLE encoding and decoding costs.**
