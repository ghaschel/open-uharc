# Open UHARC

A native macOS ARM64 compressor and extractor, based on the independent
[seb3773/uharc](https://github.com/seb3773/uharc) C99 reconstruction of UHARC 0.6b.
See [how this fork differs from upstream](docs/upstream-comparison.md).
The project goals are to understand UHARC, preserve lossless interoperability,
and then investigate improvements to compression ratio.

The native executable runs directly on Apple Silicon. It needs no Windows
DLLs, Wine, Wibo, or Rosetta. The DLLs under `research/ghidra/` are analysis
references only. Original UHARC executables are supplied externally when running
optional original-binary comparisons or creating Windows self-extractors.

## Rust implementation

The production implementation is Rust with owned operation state and safe portable
codecs. The core forbids unsafe code; OS calls are isolated in platform modules.
Internal C adapters, mutable codec globals and linked C test helpers are removed.
See the [source map and development guide](docs/rust-migration.md).
All 27 redesign tasks are complete within the macOS ARM64 acceptance scope.
See [final validation and measured performance](docs/validation/rust-native-redesign.md).
Subsequent [profiling and LZP performance results](docs/validation/rust-performance-01-02.md)
compare the optimized encoder with that committed Rust baseline and frozen C.
[PPM performance results](docs/validation/rust-performance-03.md) cover the next
optimization to shared encoding/decoding cost evaluation.
[RLE performance results](docs/validation/rust-performance-04.md) cover bounded
literal copying and extraction measurements.
[Range-output experiments](docs/validation/rust-performance-05.md) document
the measured decision to retain the current buffer strategy.
[Archive buffer results](docs/validation/rust-performance-06.md) cover owned
archive assembly, reduced copying and measured memory use.

## Build and use

Install stable Rust/Cargo and your platform linker/SDK. From this worktree:

```sh
cargo build --release --locked -p uharc-cli
./target/release/uharc a -m3 -r archive.uha input-directory
./target/release/uharc t archive.uha
./target/release/uharc x -toutput-directory archive.uha
```

**The Rust executable is `target/release/uharc`.** Debug builds use
`target/debug/uharc`; the other Cargo subdirectories are compiler artifacts.

Tests run with `cargo test --workspace --all-features --locked`.
[Developer commands](tools/uharc-dev/README.md) provide Rust fixture generation,
parity replay, benchmarks and packaging. The large C parity bundle is stored
separately; its retired source is recoverable from a verified checkpoint. The
exact measured C executable and its provenance are retained under [references/c/](references/c/README.md)
for ongoing comparisons; the full C source remains pinned in Git history.
Generated Cargo artifacts and reports in `target/` and `build/` are ignored.

Compression displays live percentage, throughput, elapsed time and ETA. Use
`-d2` to include packed bytes or `-d0` for quiet output. The final report includes
file count, exact byte sizes and compression ratio.

New archives correctly preserve directory tables beyond 255 entries. With
`-pf`, extraction restores the stored path below the chosen output directory.
See the [directory fix](docs/directory-metadata-fix.md) for details.

New archives preserve filesystem metadata by default, including executable modes,
directories, symbolic links and hardlinks. Native backends handle macOS/Linux
attributes and ACLs, and Windows attributes, security descriptors and named streams.
See [metadata support and limits](docs/filesystem-metadata.md) and
[macOS application bundles](docs/macos-bundles.md). Use `--metadata=off` to create
a legacy archive. Existing legacy archives remain readable.

Use a directory or `*` to include extensionless files; `*.*` still requires a dot
in the filename. Metadata does not change file selection. Extraction returns
status **2** when contents are extracted but metadata is unsupported, denied,
or differs after restoration; it does not silently claim a perfect copy.

## Find your way around

| Location | What belongs here |
| --- | --- |
| [crates/](docs/rust-migration.md) | Rust core, complete engine, and CLI |
| [tests/](tests/README.md) | Regression tests and additional original-binary fixtures |
| [corpus/](corpus/README.md) | Reference input files and original archives used by the tests |
| [docs/](docs/README.md) | Development workflow, code map, format notes, and validation results |
| [research/ghidra/](research/ghidra/README.md) | Ghidra projects, decompiler exports, and imported Windows DLL references |
| [docs/upstream/](docs/upstream/) | Original manual, license, binary checksums, and upstream README snapshot |
| [bench/](bench/README.md) | Rust benchmark guide and historical optimization reports |
| [references/c/](references/c/README.md) | Frozen C benchmark executable, hashes and source/build checkpoint |
| [tools/](tools/README.md) | Rust developer commands and research-only Ghidra hooks |

Start with [the code map](docs/code-map.md) to understand the implementation.
The [function catalog](docs/refactoring/README.md) records the 1,035 native
definitions present at the refactoring snapshot and links the original binary's 515 named Ghidra functions.
The [roadmap](docs/roadmap.md) records the sequence: establish exact compression
parity, migrate gradually to Rust, then expand size/memory limits. The native
ARM64 executable already runs in 64 bits.
The [original-compression parity specification](docs/original-compression-parity.md)
defines the macOS gate for the Rust migration. The [C reference record](docs/validation/c-reference.md)
links its results, exact scope, source/binary identities and freeze/replay commands.
For reverse engineering, open
[`research/ghidra/projects/unpacked/uharc-unpacked.gpr`](research/ghidra/projects/unpacked/uharc-unpacked.gpr).
The decompiler's `.c` exports are analysis material, not buildable source.

## C reference verification

The frozen C reference macOS ARM64 parity gate passes **731/731 complete normalized
archive comparisons** against original UHARC 0.6b. Sixteen additional full-path
cases pass their separate interoperability contract. Together these provide
**2,988 passing cross-decoding checks**. Only archive creation time and its
dependent header checksum are normalized; compressed payloads are unchanged.
The matrix covers all eight modes, CLI/options/transitions, twelve complete
Silesia files, mixed solid archives, ZIP inputs and retained failure witnesses.
See the [C reference record](docs/validation/c-reference.md) for reports and
intentional platform/CLI differences. Windows/Linux execution remains deferred.

The historical C Apple Silicon build passed 89 reference-archive tests, 24 round trips,
72 exact payload/CRC/name comparisons, and the focused LZ78 suite. Independent
cross-checks against original UHARC passed all 19 general cases and all 52
LZ78 checks. The full macOS suite also passed ASan/UBSan, and a clean source
rebuild passes the same suite and produces an identical binary. See
[development and validation](docs/development.md) for commands, scope, and
limitations; these results do not imply every possible archive is covered.

LZ78 (`-mw`) has been repaired by replacing the incomplete upstream codec and
removing its invalid raw-data fallback. No compression-ratio improvement over
original UHARC has been demonstrated yet.

After function renaming and module splitting, all 179 comparisons with the
then-preserved native baseline matched (creation time/checksum normalized). Another
104 external archives produced identical paths and bytes for 453 extracted
files. These checks predate the intentional metadata/progress changes and validate
the refactor; historical-compressor parity remains
limited to the cases explicitly covered by original-binary fixtures and tests.

## Provenance

The starting upstream commit is `9aa314bb53cb986f2ff4ae32d76199cf55920f4a`.
Its README is preserved as a [historical snapshot](docs/upstream/README.md).
The LZ78 decoder reference and MIT notice are recorded in
[THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md). The original executable's
license is preserved separately in [docs/upstream/LICENSE.DOC](docs/upstream/LICENSE.DOC).
The original Windows executables and obsolete test builds have been removed;
the frozen native C comparison binary is retained separately. Saved validation
reports are in [docs/validation/](docs/validation/README.md).
