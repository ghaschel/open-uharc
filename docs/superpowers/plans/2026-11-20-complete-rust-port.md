# Complete Rust port

> Execute inline. Continue until the finish gate passes; retain this worktree.

## Goal and constraints

Replace every production C implementation with Rust while preserving the frozen
macOS ARM64 behavior. Keep the original C tree unchanged as a reference. Preserve
all compression modes, UHARC 0.4 decoding, archive handling, CLI behavior, progress
and filesystem metadata. Windows/Linux execution remains deferred. Do not change
compression decisions or serialized field widths during the migration.

Use a mechanical translation for the coupled legacy models if it preserves their
semantics, followed by explicit integration and differential validation. Such
code is Rust but is not automatically memory-safe or idiomatic: document unsafe
contracts and remaining global state. Keep existing safe CRC/RLE implementations.
All new comments and documentation must be English. Group code by responsibility.

## Tasks

### Task 1: Toolchain and inventory

Establish a reproducible translation toolchain and source inventory. Probe the
   coupled models, platform types and variadic CLI logging before integration.
### Task 2: Codec engine

Move all compression/decompression, filters, range coding, crypto and legacy
   decoding into Rust modules. Preserve integer wrapping and allocation semantics.
### Task 3: Archive and process integration

Move container, archive writer, CLI and metadata/platform implementations into
   Rust. Remove production C compilation and engine linkage. Keep OS ABI calls
   separate from compressor code; C is permitted only as a test oracle.
### Task 4: Compatibility gate

Validate native release/debug builds against the complete frozen reference,
   CLI suites and API tests. Investigate mismatches rather than normalize them.
### Task 5: Review and final evidence

Perform one fresh whole-change review, resolve findings, update migration and
   evidence documentation, and make a local checkpoint commit. Do not push/merge.

## Finish gate

- Production Cargo builds compile Rust only: no C engine, embedded C objects,
  external compressor process or emulation layer.
- All existing codec/CLI/archive/metadata behavior is implemented in Rust and
  the macOS ARM64 executable passes the existing parity and behavior suites.
- Responsibility-based module layout, English comments and reproducible build
  instructions describe the implementation truthfully, including unsafe code.
- The frozen C reference remains unchanged; generated build/test debris is ignored.

## Execution record

- Starting point: `7248be5`, completed safe CRC/RLE foundation. The remaining C
  implementation is approximately 63,000 lines including headers.
- Investigating C2Rust with the already installed Homebrew LLVM 22. Toolchain and
  Cargo download caches are local to ignored `build/migration/`.

## Completed implementation and validation

- All production codecs, legacy decoding, archive, CLI, progress and metadata
  implementations are Rust. The temporary C bridge was removed.
- Modules follow encoders/decoders/shared/archive/cli/metadata/platform/utils
  responsibilities. New comments are English; LZ78 attribution was carried over.
- Final macOS ARM64 candidate: 731/731 release and 66/66 debug reference cases,
  20 workspace tests in each profile, 16 CLI suites, 4 C API harnesses, 16 direct
  original full-path cases (64 cross-decodes), 16 ASan CLI suites; format/Clippy pass.
- A clean release build is byte-identical. All 175 frozen C source files are unchanged.
- Fresh review findings fixed: Intel macOS INODE64 bindings, Linux ARM64 filesystem
  constants/layouts and Windows UCRT symbols/import libraries. Windows builds
  require MSVC/UCRT; native Windows/Linux tests remain deferred.
- Source/binary hashes and per-case results: [acceptance JSON](../../validation/rust-complete-2026-11-20.json).
- Local checkpoint commit is blocked by this session's protected `.git` access
  (`index.lock`: Operation not permitted). All changes remain in the registered
  `rust/migration` worktree; no push or merge was attempted.
