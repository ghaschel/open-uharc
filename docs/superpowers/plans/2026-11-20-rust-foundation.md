# Rust foundation implementation plan

> For agentic workers: execute inline with executing-plans. Keep the Rust worktree for subsequent migration stages.

**Goal:** Produce a runnable macOS ARM64 Cargo executable with CRC32 and RLE encoding/decoding implemented in safe Rust and validated against the frozen C behavior.

**Architecture:** A Cargo workspace separates `uharc-core` (portable algorithms), `uharc-compat` (temporary C engine and unsafe ABI/allocator boundary), and `uharc-cli` (process entry). Core modules are grouped into `encoders`, `decoders`, and `shared`; add archive, metadata, platform and utility modules when those responsibilities move to Rust. Existing C files remain unchanged.

**Tech Stack:** Rust 2024, standard library, Apple Clang, existing Python validation tools. No external Cargo dependencies in this stage.

**Spec:** `docs/roadmap.md`, `docs/validation/c-reference.md`, and the user's requests for a separate worktree, responsibility-based organization, and English comments.

## Global Constraints

- Preserve byte order, unsigned wrapping, escape-state transitions, decoder acceptance and all original format semantics. No compression changes.
- C retains ownership through its allocator; never give C a Rust allocation to free. Validate ABI lengths/null handling before constructing slices. Isolate every unsafe operation with a documented contract.
- The temporary C CLI remains process-global and non-reentrant. Its invocation must not imply a thread-safe reusable engine API.
- Preserve byte-oriented Unix arguments, progress reports, metadata behavior and exit status.
- C sources and the frozen reference bundle are immutable for this stage. macOS is the only validated executable platform; portable core must not depend on OS APIs.
- All new comments and documentation are English. Keep generated objects and validation outputs ignored; check in Cargo.lock.

## Review Focus

Check C/Rust allocator compatibility, pointer validity/aliasing and panic boundaries; RLE long runs and rotating escape bytes; partial output/trailing input behavior; complete linkage to the Rust replacements; and whether reported parity results match actual executed checks.

### Task 1: Safe CRC32 and RLE core

Files: `Cargo.toml`, `Cargo.lock`, `crates/uharc-core/{Cargo.toml,src/lib.rs,src/error.rs,src/shared/{mod.rs,crc32.rs},src/encoders/{mod.rs,rle.rs},src/decoders/{mod.rs,rle.rs},tests/codecs.rs}`.

1. Add workspace and testable placeholder API. Write independent CRC vectors, literal RLE streams, long-run boundaries, escape cycling, malformed/truncated/output-length cases and progress checks.
2. Observe behavioral failures, then implement raw/sliced CRC state and fallible RLE allocation with safe bounded decoding.
3. Run `cargo test -p uharc-core` in debug and release. Record decisions and test evidence.

### Task 2: Runnable staged executable and differential checks

Files: `crates/uharc-compat/{Cargo.toml,build.rs,src/lib.rs,src/cli.rs,src/codecs.rs,tests/oracle.c}`, `crates/uharc-cli/{Cargo.toml,src/main.rs,tests/cli.rs}`.

1. Test exported ABI contracts and compare the real C codecs with Rust on generated inputs, boundaries and malformed streams, enabled only by a test-oracle feature.
2. Compile the unchanged C engine except its CRC/RLE files; rename its entry point. Export Rust replacements with C allocation ownership, progress forwarding, null/length validation and panic containment.
3. Launch the Cargo binary in integration tests to validate status, raw Unix arguments and archive round trips.
4. Run all workspace tests in debug/release, formatting and Clippy. Confirm the binary is ARM64 and its codec symbols resolve to Rust.

### Task 3: Regression replay and migration handoff

Files: `tools/validation/test_rust_cli.py`, `docs/rust-migration.md`, `docs/roadmap.md`, `README.md`, and a compact `docs/validation/rust-foundation-2026-11-20.json` evidence record.

1. Run all existing executable-level CLI suites against the Cargo binary without overwriting it through Makefile target substitution.
2. Replay frozen normalized archive cases against the release executable; retain reports and record exact scope, reference identifiers, source/build evidence and limitations. Run debug parity checks as well.
3. Document executable path, build/test commands, ownership contracts, current Rust/C boundary, contextual folder map and next migration steps.
4. Perform one fresh whole-branch review, address important findings, rerun affected checks plus the workspace suite, and retain the worktree. Do not merge or push this migration branch automatically.

## Execution decisions

- The existing roadmap and explicit instruction to start authorize this staged implementation without an additional design approval step.
- The initial milestone is CRC/RLE plus a working transitional executable; CLI/container and the other codec families are subsequent stages, not claimed complete here.
