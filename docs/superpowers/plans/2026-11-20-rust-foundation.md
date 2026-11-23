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

## Completed execution

All three tasks are complete. The worktree and local branch are retained for the next migration stage. The final validation record pins the production Rust/C source, executable, reports and recovered execution segments.

Task 1: complete (commits 4da260d..483379e, tests: cargo clippy -p uharc-core --all-targets -- -D warnings →     Finished `dev` profile [unoptimized + debuginfo] target(s) in 0.25s)

Task 1 evidence: baseline make -j8 test exited 0; all 7 behavioral core tests failed against placeholders, then passed in debug and release. Corrected one CRC literal using independent Python zlib before implementing it. Clippy requested array chunks; used as_chunks and reran the suite.
Task 2 evidence: CLI and ABI tests failed against placeholders, then 13 workspace tests passed in debug and release, including 582 differential inputs and malformed streams. A test initially tried to create an invalid UTF-8 filename, which APFS rejected; split Unicode filesystem roundtrip from raw non-UTF8 command-argument preservation. Clippy passed with warnings denied.
Task 2: complete (commits 483379e..929f6d0, tests: cargo fmt --all --check → (no output))

Task 3: Ruling: C decoder destinations can be uninitialized malloc memory, so constructing &mut [u8] imposes an invalid initialization precondition. Added a safe MaybeUninit output API sharing the same run parser, then used it at the ABI. A sentinel-prefix regression failed before implementation and passed after. Initial replay reports are preliminary; final candidates are rebuilt and retested.
Task 3: Ruling: The Mac disconnected during final validation and reconnected on user request. The interrupted edit did not reach disk; read-back confirmed this before resuming. The AIN URL is a separate archiver; documented reference methodology without importing algorithms or changing frozen C sources.

Final review: one fresh whole-branch review of 4da260d..48cfdfe identified null CRC semantics (high), inherited SIGPIPE (medium), final progress publication (low), and unsafe-contract wording (low). Confirmed each against C. Null CRC regression aborted before fix; progress regression observed unpublished slots; closed-pipe regression returned 0 rather than SIGPIPE. All now pass. C ABI main preserves inherited signals and arguments without Rust process initialization. Input aliasing/initialization requirements documented. No second review requested.
Task 3: Ruling: Additional reviewer fixes require final build identity and validation reruns. Earlier reports remain preliminary and are excluded from the final aggregate. The one final review ran while independent preliminary long corpus checks completed, to expose defects before the authoritative final run.

Task 3: Ruling: A further connection loss interrupted accepted corpus/debug runs after 37/44 completed cases. Saved immutable checkpoint copies; verified unchanged candidate hashes; launched only remaining 96/22 cases. Aggregates require exact case-ID union, matching baseline/candidate identities, checkpoint artifact hashes and zero exit from the resumed process. No partial run is presented as a successful full process.

Final: fixed null CRC semantics — crc_null_input_preserves_c_empty_input_behavior_for_any_length RED→GREEN; workspace 17/17 in debug and release.
Final: fixed SIGPIPE inheritance — test_rust_process.py and inherited_sigpipe_behavior_matches_the_c_process_entry RED→GREEN; workspace 17/17 in debug and release.
Final: fixed final progress publication — final_progress_observes_published_c_output RED→GREEN; workspace 17/17 in debug and release. Treated as an API contract defect because callbacks may inspect the completed allocation.
Final: clarified unsafe input initialization, single-allocation and aliasing obligations; this is a safety contract correction rather than behavior needing a text-assertion test. No review findings deferred.
Task 3: workspace verification complete; archive replay still pending (commits 929f6d0..0d5901c, tests: env CARGO_TARGET_DIR=target/review-fixes cargo test --workspace --all-features → test result: ok. 0 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s)
Task 3: complete (commits 929f6d0..0d5901c, tests: python3 /tmp/uharc-finalize-rust-record.py → Validated record: 731 release + 66 debug archive matches; 16 CLI suites; 4 C API suites; 17 Rust tests per profile)

Decisions and remaining costs: the C bridge preserves a usable executable but retains C global state and one RLE buffer copy; its unsafe contract requires valid and non-mutating input storage. Interrupted tests are accepted only from completed, successful cases with matching binary/baseline hashes and an exact case-ID union. AIN supplies methodological references only; its format and newer upstream UHARC features are not silently incorporated. Full Rust conversion, wider format limits, performance claims and other-platform validation remain separate stages.
