# Rust implementation

The production CLI, archive formats, codecs and portable models are Rust with
owned per-operation state. The core forbids unsafe code; narrowly isolated OS
bindings remain in platform modules. The initial pointer-for-pointer translation
is historical. Internal compatibility exports and linked C test helpers are gone.

See [development commands](development.md), [source map](code-map.md), and
[developer tooling](../tools/uharc-dev/README.md). The 27-task ownership redesign
is tracked in the [plan](superpowers/plans/2026-11-20-rust-native-redesign.md).
All 27 tasks are complete within the macOS ARM64 acceptance scope. See the
[final report](validation/rust-native-redesign.md) for 166 tests per profile,
731 release/66 debug replay cases, measured performance and deferred platforms.

Cargo builds `target/release/uharc`; no original executable, Wibo, C engine,
Python interpreter or shell wrapper is a runtime/build requirement. The system
linker and OS SDK remain normal Rust requirements. Source targets retain
macOS ARM64/x86_64, Linux ARM64/x86_64 and Windows MSVC x86_64. Compile checks
are distinct from native runtime validation, which is currently macOS ARM64.

Historical [translation acceptance](validation/rust-complete.md) and
[C reference evidence](validation/c-reference.md) remain unchanged. Retired
source and tools are recoverable using the
[verified checkpoint inventory](validation/rust-native-retirement.json).
Archived source paths in old reports are historical identities.

Archive widths, dictionary limits and coding semantics remain unchanged. This
redesign does not claim a compression ratio improvement or inherent Rust speedup.

For an archive in memory, `uharc_engine::archive::encode_archive` returns the
validated owned buffer directly. `ArchiveWriter` supports `Write + Seek`
destinations and reports their write/flush progress. Both share the same assembly,
metadata validation and encryption path. See the
[archive buffer measurements](validation/rust-performance-06.md).
