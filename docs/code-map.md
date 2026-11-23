# Rust source map

| Responsibility | Maintained location |
| --- | --- |
| Process entry, OS arguments and exit | `crates/uharc-cli/src/main.rs` |
| Options, selection, command handling, display and progress | `crates/uharc-engine/src/app/` |
| Typed archive reader, writer, wire fields, members and errors | `crates/uharc-engine/src/archive/` |
| Metadata serialization and restoration policy | `crates/uharc-engine/src/metadata/` and `src/app/restore.rs` |
| Safe filesystem facade and isolated OS bindings | `crates/uharc-engine/src/platform/` |
| Encoders and decoders for all eight modes | `crates/uharc-core/src/encoders/` and `src/decoders/` |
| Owned ALZ, PPM, LZP and LZ78 models | `crates/uharc-core/src/shared/` |
| UHARC 0.4 decoders | `crates/uharc-core/src/decoders/legacy04/` |
| Per-operation options, context and progress | `crates/uharc-core/src/{options,context,progress}.rs` |
| Rust fixtures, replay, benchmarks and packaging | `tools/uharc-dev/src/` |
| Behavior and API tests | Each crate's `tests/` directory |
| Independent input/archive/model witnesses | `corpus/` and `tests/fixtures/` |

The portable core forbids unsafe code. There are no internal C ABI adapters,
mutable codec globals or manual C allocations. Owned operation state allows
independent sequential, nested and concurrent jobs. Platform modules isolate OS
handles, ACLs, extended attributes, streams, timestamps and process signals.

The [historical function catalog](refactoring/README.md) and
[Ghidra exports](../research/ghidra/README.md) trace the reconstruction. Their C
names describe retired source or decompiler output, never an active build.
