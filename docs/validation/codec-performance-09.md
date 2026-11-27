# Codec performance task 9: RLE encoding and decoder follow-up

Date: 2026-11-24. **Complete: retain bulk literal encoding and direct stores for short escaped tokens.**

Ordinary encoder literals are now copied in spans instead of one or two bytes per append. A safe eight-byte scanner stops before either current escape marker or the start of a three-byte run. It uses two-byte lookahead across a progress boundary without emitting beyond that boundary. Canonical run discovery, token selection, escape rotation and 65,535-byte splitting remain intact. After split runs, a literal span begins at the unencoded remainder, avoiding duplicate bytes.

The decoder handles escaped singleton/pair selectors 0–3 with direct bounded stores. Its existing eight-byte ordinary-literal fast path is unchanged, as are three-byte runs and other short/extended tokens. Output bounds are checked before writing; zero-length extended runs, ignored trailing input and partial output on error retain their existing behavior.

No new allocation, persistent state, output-sized buffer, unsafe code, dependency or public interface was introduced. The existing output Vec reservation and fallible append remain.

## Comparison with preceding Rust

Eight alternating measured pairs, plus one excluded warmup per executable and operation. Negative percentages mean less time.

| Workload | Creation wall | Extraction wall | Creation CPU | Extraction CPU |
| --- | ---: | ---: | ---: | ---: |
| Mixed 12 MiB | -50.85% | +0.45% | -52.78% | +0.72% |
| Dickens 1 MiB | -33.33% | +0.53% | -37.33% | +1.55% |
| Mozilla 1 MiB | -22.19% | -4.94% | -27.64% | -6.48% |
| Ordinary literals 16 MiB | -61.48% | -0.89% | -63.45% | -0.71% |
| Single run 16 MiB | -2.03% | +1.99% | -2.35% | +1.31% |
| Rotating escapes 16 MiB | +1.66% | -32.67% | +1.87% | -33.72% |
| Four-byte runs 16 MiB | +3.69% | -3.46% | +3.54% | -3.29% |

Mixed creation takes **50.8% less time** (0.0392 → 0.0193 seconds), about **2.03× the throughput**. The 16 MiB literal workload uses 61.5% less creation time. Escape-heavy extraction improves by **32.7%**, while mixed extraction is essentially unchanged.

**Tradeoff:** four-byte-run creation takes **3.7% longer** in the retained confirmation. Earlier arm-only and outlined confirmations measured roughly 6% more time; those unfavorable samples are preserved. The larger literal/mixed gains justify retaining this modest short-run penalty, rather than presenting a universal improvement. Escape-heavy creation (+1.7%) and single-run changes around 2% are near noise. One-MiB CLI cases finish in a few milliseconds, so their percentages are less robust than the longer diagnostics and stress cases.

## Fresh comparison with frozen C

A separate eight-pair comparison uses the immutable C executable. These results include earlier retained Rust work; the preceding-Rust table isolates this task.

| Workload | Creation C → Rust (s) | Creation time | Extraction C → Rust (s) | Extraction time |
| --- | ---: | ---: | ---: | ---: |
| Mixed 12 MiB | 0.0376 → 0.0176 | -53.20% | 0.0190 → 0.0162 | -14.65% |
| Dickens 1 MiB | 0.0066 → 0.0047 | -29.08% | 0.0051 → 0.0047 | -8.02% |
| Mozilla 1 MiB | 0.0067 → 0.0052 | -23.63% | 0.0051 → 0.0049 | -3.37% |
| Ordinary literals 16 MiB | 0.0493 → 0.0184 | -62.68% | 0.0222 → 0.0152 | -31.33% |
| Single run 16 MiB | 0.0193 → 0.0205 | +6.43% | 0.0119 → 0.0121 | +1.08% |
| Rotating escapes 16 MiB | 0.0549 → 0.0604 | +10.10% | 0.0286 → 0.0356 | +24.44% |
| Four-byte runs 16 MiB | 0.0289 → 0.0307 | +6.10% | 0.0284 → 0.0290 | +1.87% |

Mixed input uses **53.2% less creation time and 14.7% less extraction time than C**. Rust remains slower on the synthetic escape-heavy stream: **10.1% more creation time and 24.4% more extraction time**, even after the decoder improvement. Single-run and four-byte-run creation also remain about 6% slower than C. These are explicit remaining gaps.

Peak resident memory in MiB:

| Workload | Creation previous Rust → current | Extraction previous Rust → current | Creation C → Rust | Extraction C → Rust |
| --- | ---: | ---: | ---: | ---: |
| Mixed 12 MiB | 41.61 → 41.59 | 29.47 → 29.47 | 53.03 → 41.59 | 29.03 → 29.47 |
| Dickens 1 MiB | 8.55 → 8.55 | 6.97 → 6.97 | 9.58 → 8.55 | 6.56 → 6.97 |
| Mozilla 1 MiB | 8.44 → 8.43 | 6.86 → 6.86 | 8.49 → 8.43 | 6.45 → 6.86 |
| Ordinary literals 16 MiB | 54.00 → 54.00 | 38.00 → 38.00 | 70.03 → 54.00 | 37.59 → 38.00 |
| Single run 16 MiB | 38.00 → 38.00 | 21.98 → 21.98 | 38.02 → 38.00 | 21.56 → 21.98 |
| Rotating escapes 16 MiB | 70.00 → 70.00 | 54.00 → 54.00 | 102.03 → 70.00 | 53.59 → 54.00 |
| Four-byte runs 16 MiB | 50.00 → 50.00 | 34.00 → 34.00 | 62.03 → 49.99 | 33.59 → 34.00 |

The algorithm introduces no extra buffer. Process RSS includes archive buffers, allocator behavior and mappings; small differences do not establish a model-memory saving.

## Profiling and isolated payload diagnostics

The fresh mixed baseline performs **11,276,556 ordinary-literal appends**, representing 11,660,954 bytes, out of 11,409,714 total appends. There are 57,911 three-byte runs, 58,358 short runs, 1,073 longer runs and 15,816 escaped literal groups. Initial reservation covers the entire output: **zero capacity-growth events** occur on this mixed input. The useful target is repeated tiny output operations, not a larger initial allocation.

The existing decoder copies 11,530,645 literal bytes in 126,988 spans. Its remaining token fills are relatively sparse on mixed input. The escape stress input exposes a different path: **16,777,216 one-byte fills**, one per rotating escape token. That measurable workload motivates direct short-token stores. The encoder grows its Vec once on this deliberately expanding input; no new reservation heuristic was retained.

Uninstrumented payload medians, with one excluded warmup and eight samples per direction:

| Workload | Encode previous → retained (ms) | Decode previous → retained (ms) |
| --- | ---: | ---: |
| Mixed 12 MiB | 24.927 → 4.743 | 3.227 → 3.042 |
| Single run 16 MiB | 7.103 → 6.914 | 0.266 → 0.233 |
| Rotating escapes 16 MiB | 43.367 → 41.922 | 35.361 → 18.709 |

These payload timings include codec allocation and owned-state cleanup but exclude filesystem work, filter preparation, CRC, verification and returned-output deallocation. Baseline/final diagnostic runs are sequential, not alternating pairs; the paired CLI measurements determine production speed claims. The 16 MiB streams distinguish codec behavior from process startup.

Instrumented profiles use an isolated baseline copy. Counts include warmup plus one pass and are divided by two above. Short timings sample every 1,024 calls; allocation is always timed. Inclusive spans overlap and approach the timer floor. The decoder literal-prefix “work” field records the available bounded slice length, not bytes inspected; it is not used as a throughput count.

## Trial decisions

| Trial | Evidence | Decision |
| --- | --- | --- |
| Bulk literals before token classification | Mixed screen about −53%; four-byte runs about +5% | Move work into the ordinary-literal token arm |
| Bulk dispatch after run discovery, before token selection | Mixed screen about −55%; four-byte runs about +12% | Reject this placement |
| Word comparisons for run discovery | Long-run screen improved, but four-byte runs about +10% | Reject |
| Apply word scans only after eight equal bytes | Eight-pair confirmation: long-run creation about −30%, four-byte runs about +24% | Reject; restore the original scalar run scan |
| Ordinary-literal token arm only | Eight-pair confirmation: mixed creation about −52%, four-byte runs about +6% | Retain bulk literal mechanism with explicit tradeoff |
| Force scanner out of line; direct decoder stores | Decoder escape gain confirmed; out-of-line scanner does not resolve the short-run penalty | Keep stores; remove forced outlining |
| Final ordinary compiler inlining plus direct stores | Fresh seven-workload Rust/C confirmations and exact reference replay | Retain |

Every two-pair screen and eight-pair confirmation is preserved, including the unfavorable short-run results and noisy mixed extraction screen. The forced-outlining/direct-store screen compares against arm-only Rust; final confirmations compare the complete retained build with task 8 and with C. Encoder and decoder effects are reported by their respective operations.

## Correctness and validation

- **71 selected RLE reference cases pass**, selected by the last effective `-mr` option across expanded, gate and corpus manifests. They cover dictionary/buffer options, filters, encryption, solid and multiple members, full Silesia inputs and compressed input. All normalized archive and payload bytes match.
- Both C and Rust archives pass **142 archive tests and 142 extractions**. Full 731-case replay remains task 15; no shared range coder, transformation or archive serializer changed.
- **12 focused checks pass in debug and 12 in release**: one private scanner test, four encoder tests, six decoder tests and the frozen raw-codec oracle. That oracle independently checks **582 C-generated cases**, including exact encoded bytes, CRC and malformed-stream prefix/status behavior.
- The new literal scanner test uses independent marker lookup and three-byte windows to check every byte, four escape rotations, all alignments, tails and progress-boundary lookahead. Its initial stub fails before implementation; the completed scanner passes.
- The new encoder test checks exact tokens and final tails for 14 lengths around short/extended/maximal/split boundaries at 11 positions around 65,536 bytes. It verifies monotonic progress and bounded reporting gaps. Existing long-run progress coverage remains.
- A rejected run-scanner prototype also received an initially failing helper test and complete byte/alignment/end checks. Its helper and unit test were removed with the rejected production experiment; trial sources and logs preserve that evidence.
- Existing decoder tests exercise all selectors, escape rotations, byte alignments, truncation, output overflow, zero-length runs, ignored trailing input and preserved initialized prefixes on failure.
- Nine sequential benchmark runs verify **798 normalized archives and 798 extracted trees**, including warmups. Profiles and payload diagnostics verify **116 outputs**. Mixed archive size remains **11,989,041 bytes**, normalized SHA-256 `df27bd413719e35c62f555a6b8322e4c2b224c2c017d0931a777f675b9522b63`.
- Clippy with warnings denied, formatting and whitespace checks pass. All prior ALZ, LZP, PPM and LZ78 changes remain intact.

## Measurement boundary and reproduction

The mixed input uses twelve one-MiB Silesia prefixes. Separate text/binary prefixes and four deterministic 16 MiB inputs expose literals, maximal runs, rotating escapes and four-byte runs. All use ordinary `-mr` options. The isolated Rust benchmark changes only workload preparation; alternating scheduling, timing, CPU/RSS collection and archive/tree validation remain unchanged. Guards reject unknown workloads and odd repetition counts before output creation.

No controlled measurement overlaps builds, tests, profiling, parity or another benchmark. Verification is outside timing. Caches are warm; there is no affinity, cache flush or fsync. Background activity and host frequency remain limitations. These are macOS ARM64 measurements, not a cross-platform guarantee.

Branch `perf/codec-throughput` remains based on main `9a9606fff37aab08201fc015e123b4d64e3e2734`; previous tasks are uncommitted. Host/toolchain: macOS 27.2.1 ARM64, Rust 1.98.1 / LLVM 22.1.8, ordinary release with thin LTO and one codegen unit.

| Executable | SHA-256 |
| --- | --- |
| Preceding Rust | `a8c16832499a4423c35084e878b9669e2fe9c1943c9c78a81a53871cdd1a3b2f` |
| Pre-token literals | `c869195c1935053436c8347eab0042c3d0c41af605d6c66a993cd51b0d46b7e5` |
| Post-scan dispatch | `5425d87aee5d25c0353f135fb6539fe4a45bb7b61b53a6e55765b871af3a18f9` |
| Word run scan | `9a52e6b03069090370be6d4827fec564934e3a6e4e8671448d8eb1cddddb0d15` |
| Gated word run scan | `4d6947a90fa97a6d5905074c04143e06acfab874eb1dbc4b15d56c33a8866fe3` |
| Literal token arm | `0387e121d131710e23c2f15eeba6ab7235b30c4bbc11516d32cb9a7b054fdfd0` |
| Outlined scan plus decoder stores | `c99c834b89cdb27730c72da50ec82ec9f880a5fee74b0d81f75bd3397fca7115` |
| Retained build | `53b63593ee4ec6666aed5e873f4908a116bf7288d05db3fad90e9648087f810c` |
| Frozen C | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |

The [JSON evidence](codec-performance-09.json) preserves sources, build manifests/lockfiles, diagnostics, all samples and commands, archive/input hashes, explicit parity selection/replay, rejected trials and validation logs. Synthetic diagnostic adapters preserve preceding-Rust archive bytes; their normalized hashes are independently matched to the final C benchmark. The standalone harness was built from task-8 core before RLE edits, and timed operations use external pinned CLI paths. Restore sources with fresh modification times and check executable hashes to avoid stale Cargo artifacts.

No commit, push, release or hosted workflow was performed. GitHub Actions remain disabled. **Task 10 is next: STORE and archive I/O.**
