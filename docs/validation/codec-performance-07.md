# Codec performance task 7: PPM records and prediction

Date: 2026-11-24. **Complete: retain grouped first-order records; reject both interval-query trials.**

The first-order model still owns 262,144 records of 32 bytes each. Previously, each bucket's eight candidates occupied separate banks one MiB apart. A private `FirstRecords` container now stores those eight candidates together, preserving the original logical indices through checked indexing. Lookup, replacement, ranking, pruning, promotion and probability update code continue to use the same indices and record bytes. Storage remains **8 MiB**, with no cached totals, extra model allocation or unsafe code.

The earlier excluded-fallback-mass optimization remains intact. The new result is a memory-layout improvement, not a different predictor or an attribution of earlier gains to this task.

## Comparison with preceding Rust

Eight alternating pairs and one excluded warmup per binary and operation. Negative percentages mean less time. Individual workloads are reported separately:

| Workload | Creation wall | Extraction wall | Creation CPU | Extraction CPU |
| --- | ---: | ---: | ---: | ---: |
| Mixed 12 MiB | -4.61% | -5.99% | -4.53% | -5.96% |
| Dickens 1 MiB | -6.18% | -1.98% | -6.28% | -1.96% |
| Mozilla 1 MiB | -9.24% | -12.76% | -9.27% | -12.47% |
| mr 1 MiB | +0.53% | -1.39% | +0.21% | -1.26% |
| x-ray 1 MiB | -4.02% | -4.64% | -3.99% | -4.65% |

The mixed repeat uses **4.6% less creation time and 6.0% less extraction time**. Seven of its eight creation pairs and all eight extraction pairs favor the candidate. Mozilla's separate confirmation uses **9.2% less creation time and 12.8% less extraction time**. The mr differences are small and should be treated as near-flat, not as a new benefit. These measured inputs do not establish universal improvement across all files or CPUs.

**Mixed extraction needed a repeat.** Its initial two-pair screen measured −7.68%. The first eight-pair confirmation had a +10.03% median change, despite six of eight paired comparisons favoring the candidate; individual times ranged roughly from 2.0 to 2.8 seconds. The mixed-only repeat measured −5.99%, with all eight pairs favoring the candidate. Initial confirmation creation was −6.08%, versus −4.61% on repeat. All samples, including the unfavorable initial extraction median, remain in the raw evidence. We retain the layout on the confirmed creation/Mozilla gains and repeat, while making no claim that the noisy first result never occurred.

## Fresh comparison with frozen C

Each workload below also uses eight alternating pairs, excluded warmups and independently verified outputs:

| Workload | Creation C → Rust (s) | Creation time | Extraction C → Rust (s) | Extraction time |
| --- | ---: | ---: | ---: | ---: |
| Mixed 12 MiB | 6.0346 → 3.2354 | -46.39% | 2.4879 → 2.4540 | -1.36% |
| Dickens 1 MiB | 0.3323 → 0.1972 | -40.65% | 0.1667 → 0.1854 | +11.19% |
| Mozilla 1 MiB | 0.6978 → 0.3469 | -50.29% | 0.2922 → 0.2315 | -20.77% |
| mr 1 MiB | 0.3924 → 0.2364 | -39.76% | 0.1774 → 0.1867 | +5.21% |
| x-ray 1 MiB | 0.6992 → 0.3576 | -48.86% | 0.3113 → 0.2864 | -8.01% |

These C comparisons include all previously retained Rust work. Only the preceding-Rust comparison isolates this task's effect. Signs are preserved for every workload; a C win is not hidden by an average.

Peak resident memory in MiB:

| Workload | Creation previous Rust → current | Extraction previous Rust → current | Creation C → Rust | Extraction C → Rust |
| --- | ---: | ---: | ---: | ---: |
| Mixed 12 MiB | 82.73 → 82.14 | 54.93 → 54.95 | 97.93 → 82.71 | 54.48 → 54.94 |
| Dickens 1 MiB | 26.23 → 26.24 | 23.52 → 23.52 | 25.86 → 26.23 | 21.80 → 23.52 |
| Mozilla 1 MiB | 34.03 → 34.04 | 28.02 → 28.02 | 32.44 → 32.55 | 25.22 → 28.02 |
| mr 1 MiB | 30.56 → 30.56 | 27.48 → 27.48 | 31.88 → 30.56 | 24.67 → 27.48 |
| x-ray 1 MiB | 30.55 → 30.55 | 27.75 → 27.75 | 31.88 → 30.56 | 23.97 → 27.75 |

The same number and width of records are allocated. Small peak-RSS variation does not establish a model-memory reduction.

## Profiling and rejected trials

Two isolated baseline profiles cover both directions: the second adds explicit promotion/quartering spans. Each direction uses a warmup and one sample, giving eight independently verified payload outputs across both profiles. Per mixed pass:

| Work | Count |
| --- | ---: |
| Literals / first-record selections | 8,242,505 |
| First-record tag queries, including promotion | 49,950,100 |
| First-record updates / replacements | 8,275,273 / 3,500,254 |
| Second-record updates | 3,981,782 |
| Cost evaluations | 9,485,548 |
| Existing excluded-mass scans | 1,060,217 calls / 271,415,552 frequencies |
| Encoder interval queries | 4,040,413 |
| Encoder excluded interval queries | 2,058,451 calls / 286,285,075 frequencies |
| Repeated encoder interval queries | 1,924,834 |
| Decoder symbol-tree queries | 2,115,579 |
| Encoder / decoder entropy intervals | 11,174,090 / 18,178,359 |
| Encoder / decoder row halvings | 61,473 / 61,225 |

The promotion phase runs once per pass and takes about 20 ms inclusive; record quartering is about 1.8 ms inside it. Preparation, block resets, candidate lookup, predictions, record updates, row scans and entropy operations are recorded separately. Unhinted record updates also repeat short slot scans, but the profile's much larger tag-lookup workload motivated the grouped-layout trial rather than another short-scan change.

Tiny spans sample every 1,024th call; preparation, reset, halving and promotion/quartering are always timed. Inclusive nested spans overlap, probes perturb their parents, and many short samples approach clock resolution. Do not sum them into exclusive CPU percentages. Production speed claims use ordinary uninstrumented release CLIs.

| Independent trial | Creation screen | Extraction screen | Decision |
| --- | ---: | ---: | --- |
| Fenwick prefix query with exclusions | +7.06% | +1.66% | Reject |
| Reuse already computed encoder interval | -1.02% | +3.99% | Reject as inconclusive/unfavorable |
| Group first-order record candidates | -2.33% | -7.68% | Retain after workload confirmations and mixed repeat |

The table's screens use two mixed-input pairs. Reducing arithmetic work alone did not establish a gain. Both rejected production changes were removed before the layout trial. The retained `kernel.rs` change is test coverage only; its production interval arithmetic and the shared probability helper match the baseline.

## Correctness and validation scope

- **112 independent PPM reference cases pass**, selected by effective `-mx` options from all three frozen manifests, including Mozilla transition witnesses whose names lack `mx`. They cover dictionary pressure, buffers, text/binary/multimedia, filters, encryption, member ordering, full Silesia files, solid and compressed input. All normalized archive regions and payload bytes match.
- Both frozen C archives and new Rust archives are tested and extracted: **224 archive-test commands and 224 extractions** succeed. The full 731-case replay remains the final campaign gate; this local PPM layout change does not modify shared serialization, range coding or transforms.
- **14 focused checks pass in debug and 14 in release**: four private PPM tests (including encoding-model fixtures and kernel reference streams), eight encoder/decoder/state integration checks and two operation-isolation checks. Existing fixtures cover malformed and truncated data, dictionary wrap, rescaling, member transitions, reset/reuse and concurrent/reentrant operation.
- The new layout test checks every logical index, non-aliasing, empty/unprepared and invalid `get`, reset, and candidate adjacency in boundary buckets. It first failed with the old one-MiB spacing, then passed with 32-byte adjacency. This is a new layout requirement, not a pre-existing correctness-bug claim.
- The new linear interval oracle covers duplicate exclusions, endpoints, empty/sparse rows, 16-bit wrapping and rescaling. It passes before and after the trials and remains as useful contract coverage.
- Six sequential benchmark runs verify **240 normalized archives and 240 extracted trees**, including warmups. The mixed archive remains **3,722,562 bytes**, normalized SHA-256 `aa72eeabf7ac18164b190d49180c8e963a3cab6a4836d5e5fbda03d048716bd5`.
- Workspace Clippy with warnings denied, formatting and whitespace checks pass. Previous ALZ and LZP changes remain intact. No dependency, release flag, public API or workflow changes were introduced.

## Measurement boundary and reproduction

The mixed workload uses twelve one-MiB Silesia prefixes. Additional workloads isolate the Dickens, Mozilla, mr and x-ray prefixes to avoid hiding class-specific changes in the mixture. They use the same hashes and ordinary `-mx` options. An isolated copy of `uharc-dev` changes only workload selection/preparation; its sequential scheduling, process CPU/RSS measurement and archive/tree validation remain the existing code. Guards reject unknown workloads and odd repetition counts before producing output.

No controlled benchmark overlaps a build, test, profiler, parity run or another benchmark. Verification is outside timing. Caches are warm; no CPU affinity, fsync or cache flush is imposed. Uncontrolled host activity and frequency variation remain limitations, as the repeated mixed case demonstrates. This is macOS ARM64 evidence, not a cross-platform performance guarantee.

Branch `perf/codec-throughput` is based on main `9a9606fff37aab08201fc015e123b4d64e3e2734`, with prior task work uncommitted. Host: macOS 27.2.1 ARM64, Rust 1.98.1 / LLVM 22.1.8, thin LTO and one codegen unit.

| Executable | SHA-256 |
| --- | --- |
| Preceding Rust | `78332f83c2cd20f53c04853ae896bedc9516f7ae961b36a209bcafd2279112f9` |
| Retained record layout | `bd3fb7b60cd46936cd9860cfc552654be151c9462ca7944d6b9e6de57433b518` |
| Rejected prefix query | `2a121b05e1c07c1d0b1d2e82513c316b893d54d7c6deea4c664b1246ce69ebfc` |
| Rejected interval reuse | `f25d27ed1566be7f9143f6390e3232441016ce8afadb96a36318f6806a8f31b8` |
| Frozen C | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |

The [JSON evidence](codec-performance-07.json) contains baseline/trial/retained sources, both profiler snapshots, standalone benchmark sources/manifests/lockfile, every sample and command, input/archive identities, explicit parity selection and full replay, and validation logs. Build the ordinary CLI with `cargo build --release --locked -p uharc-cli`. Exact standalone benchmark/profile commands are recorded in the JSON. The standalone harness was built during the interval-reuse trial; its build-time core source is identified separately for exact hash reproduction. Timed operations use the external pinned CLI arguments. Restore source with fresh modification times and verify binary hashes to avoid stale Cargo artifacts.

No commit, push, release or hosted workflow was performed. GitHub Actions remain disabled. **Task 8 is next: LZ78 dictionary and bitstream work.**
