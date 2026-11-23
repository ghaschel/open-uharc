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
