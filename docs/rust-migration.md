# Rust migration

The `rust/migration` branch starts the staged port with a runnable macOS ARM64
executable. CRC32 and RLE encoding/decoding now run in safe Rust. CLI parsing,
archive/container handling, filesystem metadata, filters and the remaining
codecs still use the unchanged C implementation through a temporary bridge.
This is the first migration milestone, not a complete Rust port. No compression
ratio or speed improvement is claimed.

## Build and use

From the Rust worktree (`.worktrees/rust` in the original checkout):

```sh
cargo build --release -p uharc-cli
./target/release/uharc a -m3 -r archive.uha input-directory
./target/release/uharc t archive.uha
./target/release/uharc x -toutput-directory archive.uha
```

The executable is **`target/release/uharc`**. Cargo debug builds are at
`target/debug/uharc`. `build/macos-arm64/uharc` remains the separate C build.
Cargo's `deps` and `build` subdirectories contain internal compiler artifacts;
you do not need to select a binary from them.

The initial bridge builds on macOS ARM64 with Apple's command-line tools and
Rust/Cargo. It has no external Cargo dependencies and requires no Wine, Wibo,
Rosetta, downloaded compressor executable or separately installed runtime.
The portable core has no OS APIs; the bridge deliberately rejects unconfigured targets. Windows/Linux
build integration and runtime validation remain deferred as agreed.

## Folder map

| Location | Responsibility |
| --- | --- |
| `crates/uharc-core/src/encoders/` | Safe compression algorithms; initially RLE |
| `crates/uharc-core/src/decoders/` | Safe decompression algorithms; initially RLE |
| `crates/uharc-core/src/shared/` | Algorithms used in both directions; initially CRC32 |
| `crates/uharc-core/src/error.rs` | Shared codec errors |
| `crates/uharc-compat/src/cli.rs` | Temporary process entry into the C CLI |
| `crates/uharc-compat/src/codecs.rs` | C ABI, allocation ownership and progress forwarding |
| `crates/uharc-compat/build.rs` | Compile the remaining C engine; exclude C CRC32/RLE |
| `crates/uharc-compat/tests/oracle.c` | Original C codecs under distinct symbols, enabled only for differential tests |
| `crates/uharc-cli/` | Rust executable and process integration tests |
| `src/` | Existing C implementation, retained unchanged as the migration reference |
| `tools/validation/test_rust_cli.py` | Run the existing CLI suites against a Cargo binary |

Add `archive`, `metadata`, `platform` and `utils` modules as their responsibilities
move into Rust. Keep shared algorithms in `shared`; use `utils` only for actual
cross-cutting helpers, not as a catch-all. All new comments and documentation
are English, including explanations translated from inherited C comments.

## Compatibility boundary

`uharc-core` forbids unsafe Rust. CRC preserves the reflected polynomial,
slicing-by-16 update, little-endian interpretation and UHARC-specific final XOR.
RLE preserves escape rotation, run lengths, output bytes and progress points.
The decoder also retains C's acceptance of trailing input after the requested
output is complete, zero-length runs, and writes to the decoded prefix before
an error. Input validation improvements do not silently change format semantics.

The C bridge exports the original codec symbol names. It checks null/length
arguments before making slices and documents the remaining caller guarantees:
valid storage, correct lifetimes, and non-overlapping input/output buffers.
C decoder output is represented as `MaybeUninit<u8>` because `malloc` does not initialize it;
the safe core writes each validated run without reading untouched storage.
Encoder output uses C `malloc`, so existing C callers can use `free`; a Rust
`Vec` never crosses that ownership boundary. Empty successful encodes return a
non-null C allocation. Allocation failures return the legacy error code.
RLE catches Rust unwinding at the boundary. CRC preserves the C API convention
that a null input is empty for any length; oversized non-null CRC slices abort
because that interface has no error channel. No raw-pointer interface
can validate whether a non-null pointer actually refers to live memory.

`run_cli` is explicitly unsafe: call once, on the main thread, with exclusive
access to the process-global C engine. The Rust executable uses a minimal
C-ABI `main` without Rust process startup,
so the inherited signal dispositions (including SIGPIPE), raw argument bytes
and C exit status are preserved. It satisfies that single-call contract.
It is not a thread-safe library API. The temporary bridge copies the Rust-encoded RLE buffer
into C-owned storage; performance should be measured after migration boundaries
are removed, not assumed from the language change.

## Validation

The first milestone passes **731/731 release** normalized archive comparisons,
**66/66 debug** comparisons, **17 Rust tests** in each profile, **16 CLI suites**
and **four C API suites** linked against the Rust library. Corpus/debug runs
interrupted by a disconnected Mac were resumed from verified completed cases;
the report records both execution segments. Only timestamp/checksum fields are
normalized. These are explicit test results, not a universal compatibility claim.

```sh
cargo test --workspace --all-features
cargo test --workspace --all-features --release
cargo fmt --all --check
cargo clippy --workspace --all-features --all-targets -- -D warnings
cargo build --release -p uharc-cli
python3 tools/validation/test_rust_cli.py target/release/uharc \
  --output build/parity/rust-cli-run-001
```

`c-oracle`, enabled by `--all-features`, compiles the C CRC/RLE implementations
under different names for test-only comparisons. Normal builds exclude them.
The tests cover fixed vectors, 582 deterministic raw-codec inputs, CRC initial
states, both decoding directions, malformed streams and partial output, ABI
empty/null/length handling, final progress publication order, CLI status,
Unicode filenames, non-UTF8 arguments and inherited SIGPIPE behavior. Cargo
integration tests use Python 3 for the signal-disposition checks.

The existing [frozen reference replay](validation/c-reference.md) accepts
`--binary target/release/uharc` directly. It needs the pinned generated/corpus
inputs in this checkout and the frozen bundle; the original Windows executable
is not needed. The [foundation validation record](validation/rust-foundation-2026-11-20.json)
records the executed scope and artifact hashes. Reports and logs live under
`build/parity/`; use a fresh output path for each run.

Do not use `make TARGET=target/release/uharc test`: Make can relink that path
with C objects, replacing the candidate you meant to test. Use the CLI runner
above. `make -j8 test` separately validates the unchanged C baseline, including
its C API tests; it does not prove those API test binaries use Rust replacements.

The foundation validation additionally linked the progress, metadata format,
POSIX metadata and LZ78 C API tests against a Rust-produced static library:

```sh
cargo rustc -p uharc-compat --release --lib --crate-type staticlib
mkdir -p build/parity
xcrun clang -std=c99 -O2 -fno-strict-aliasing -Isrc -Isrc/uha04 \
  tests/test_progress_api.c target/release/libuharc_compat.a -lm \
  -o build/parity/test-rust-progress
./build/parity/test-rust-progress
```

That progress check covers intermediate events in all eight modes, including
the Rust RLE encoder, and verifies that observation does not alter payload bytes.

## Next stages

1. Move container/header parsing and serialization into safe Rust, with exact
   fixtures and malformed-input coverage. Keep fixed-width serialized fields.
2. Move command parsing and orchestration, preserving selection, progress and
   metadata behavior; then migrate platform backends with explicit ownership.
3. Migrate each remaining encoder **and** decoder and its filters, keeping exact
   differential checks. Defer the tightly coupled ALZ/PPM state machines until
   their surrounding interfaces are stable.
4. Remove the C bridge only when all required behavior has migrated and passed
   its gate. Validate Windows/Linux at the agreed later stage.
5. Treat larger format/memory limits and compression improvements as separate
   measured changes. Both the current C and Rust ARM64 executables are already
   64-bit; language migration does not widen serialized fields automatically.

## Additional reference projects

Reviewed on 2026-11-20 after the user shared [seb3773/AIN](https://github.com/seb3773/AIN).
That repository reconstructs **Transas AIN 2.32**, a separate archiver with its
own LZ77/Huffman format. The same author's [seb3773/uharc](https://github.com/seb3773/uharc)
is already this project's C starting point (see the root README for the pinned
upstream commit). No AIN source or new upstream changes were imported.

AIN's [performance work notes](https://github.com/seb3773/AIN/blob/main/tests/perf/README.md)
are useful methodological references: deterministic boundary corpora, paired
A/B timing, and comparing optimized match-finding decisions with the old path.
The notes also distinguish a frozen C implementation from the original DOS
encoder and describe a possible discrepancy above 64 KiB. We retain our saved
original-UHARC archives as the compatibility authority; AIN's format, reported
speedups and compression results are not evidence about UHARC or this Rust port.
