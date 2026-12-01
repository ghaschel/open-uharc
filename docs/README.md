# Documentation

| Read this | When you want to… |
| --- | --- |
| [Rust implementation](rust-migration.md) | Build the production Rust CLI and locate encoders, decoders, shared models and OS backends |
| [C comparison baseline](../references/c/README.md) | Reuse the pinned executable, recover C source and preserve benchmark/parity evidence |
| [Rust-native final acceptance](validation/rust-native-redesign.md) | Review tests, parity, performance, dependencies and remaining platform limits |
| [Performance steps 1–2](validation/rust-performance-01-02.md) | Review codec profiling, the LZP optimization and paired C/Rust measurements |
| [Performance step 3](validation/rust-performance-03.md) | Review PPM cost evaluation, decoding gains and preserved archive parity |
| [Performance step 4](validation/rust-performance-04.md) | Review RLE literal copying, run handling and paired extraction measurements |
| [Performance step 5](validation/rust-performance-05.md) | Review range-output experiments and why the existing writer was retained |
| [Performance step 6](validation/rust-performance-06.md) | Review archive buffer ownership, copy reduction, memory measurements and parity |
| [Codec performance baseline](validation/codec-performance-01.md) | Compare all eight current modes with C and review the new ALZ-first profiling evidence |
| [ALZ match-search optimization](validation/codec-performance-02.md) | Review bounded word comparisons, exact parity and paired speed measurements against previous Rust and C |
| [ALZ parsing investigation](validation/codec-performance-03.md) | Review density-query profiling and why both parsing experiments were rejected |
| [ALZ models and memory](validation/codec-performance-04.md) | Review bounded density storage, 32–39% lower peak memory, the normal-mode time tradeoff and fresh C comparisons |
| [ALZ decoding investigation](validation/codec-performance-05.md) | Review rejected tree/literal lookup trials, new decoder boundary tests and fresh extraction comparisons with C |
| [LZP escape-query optimization](validation/codec-performance-06.md) | Review 22% lower creation time versus preceding Rust, the unchanged decoder and 98 passing reference cases |
| [PPM record-layout optimization](validation/codec-performance-07.md) | Review grouped record storage, five-workload Rust/C comparisons, the noisy mixed repeat and 112 passing reference cases |
| [LZ78 dictionary optimization](validation/codec-performance-08.md) | Review lazy child indexing, 37% lower creation time versus preceding Rust, the memory tradeoff and 100 passing reference cases |
| [RLE encoding and decoder optimization](validation/codec-performance-09.md) | Review bulk literal output, short-token decoding, mixed-input gains, remaining stress-case penalties and 71 passing reference cases |
| [STORE and archive I/O optimization](validation/codec-performance-10.md) | Review borrowed STORE payloads, 128 MiB lower extraction RSS, paired Rust/C results and 67 passing reference cases |
| [Shared range-coder experiments](validation/codec-performance-11.md) | Review four rejected variants, confirmed tradeoffs, strengthened boundary tests and exact baseline restoration |
| [CRC, filters and encryption review](validation/codec-performance-12.md) | Review multimedia stride specialization, measured Rust/C gains, rejected mono regressions and full 731-case parity |
| [Legacy version/family review](validation/codec-performance-13.md) | Review the initial UHA02/UHA03 decoding and C comparisons |
| [UHA03 PPM completion](validation/codec-performance-13a.md) | Follow the missing model implementation, full original corpus checks and separate C comparison |
| [Build tuning experiments](validation/codec-performance-14.md) | Review PGO/native trials, confirmed regressions, unchanged portable settings, full parity and reproducible recipes |
| [Final legacy/NEON acceptance](validation/legacy-neon-29-final.md) | Review all 28 experiments, 71 modern workloads, 1,007 comparisons, full parity, every original legacy archive and retained adverse results |
| [Final README verification](validation/legacy-neon-30-final.md) | Check the final tables, links, provenance and documentation-only scope |
| [Pre-merge acceptance after four legacy optimizations](validation/legacy-neon-29.md) | Review fresh all-mode Rust/C comparisons, every original legacy archive, reference failures, full parity and resumable checkpoints |
| [Final codec campaign acceptance](validation/codec-performance-15.md) | Compare final portable Rust with starting Rust and frozen C; review full parity, legacy coverage, corrections, remaining costs and cleanup |
| [Legacy and ARM NEON performance plan](superpowers/plans/2026-11-26-legacy-neon-performance.md) | Review all 30 completed tasks, retained/rejected experiments, final acceptance and README evidence |
| [Completed codec performance plan](superpowers/plans/2026-11-24-codec-performance.md) | Review the completed ALZ, LZP, PPM, LZ78, RLE, STORE, shared-code and legacy-decoder performance campaign |
| [Rust-native redesign tasks](superpowers/plans/2026-11-20-rust-native-redesign.md) | Follow the numbered ownership, codec, CLI, test and tooling redesign tasks |
| [Rust-native baseline and inventory](refactoring/rust-native-inventory.md) | Find accepted hashes, effective options, ownership/reset contracts and per-file migration assignments |
| [Development and validation](development.md) | Build, test, reproduce original-binary comparisons, or review the LZ78 fix |
| [Directory metadata fix](directory-metadata-fix.md) | Understand the entry-count bug, corrected path tables and regression coverage |
| [macOS application bundles](macos-bundles.md) | Understand missing files/metadata and preserve a bundle directly and review macOS-managed attributes |
| [Filesystem metadata](filesystem-metadata.md) | Use metadata preservation, check platform support and interpret partial results |
| [Metadata extension format](metadata-format.md) | Review framing, validation, encryption and legacy compatibility |
| [Windows metadata backend](windows-metadata.md) | Review Windows-specific support, test setup and remaining runtime validation |
| [Code map](code-map.md) | Find the implementation responsible for a behavior |
| [Function catalog and module organization](refactoring/README.md) | Look up old/new names and source locations for every native function |
| [Project roadmap](roadmap.md) | Follow the parity, Rust migration, and larger-limit stages |
| [Original-compression parity](original-compression-parity.md) | See the exact comparison rules, planned coverage, and Rust baseline acceptance gate |
| [Saved validation records](validation/README.md) | Inspect reports retained after removing old test builds |
| [UHARC format](format.md) | Study the upstream container and codec reconstruction notes |
| [Ghidra workspace](../research/ghidra/README.md) | Open a project or regenerate the decompiler exports |
| [Upstream README snapshot](upstream/README.md) | Consult the original project's documentation and claims |

Commands in these documents are run from the repository root, not `docs/`.
The format notes and upstream snapshot retain historical claims; the locally
verified results and current workflow are in `development.md`.
