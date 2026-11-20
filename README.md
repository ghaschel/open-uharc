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

## Rust migration branch

This branch starts the staged Rust port. Build it with `cargo build --release -p uharc-cli`
and run `./target/release/uharc`. CRC32 and RLE encode/decode are Rust; the
remaining engine currently uses a temporary C bridge. See the
[Rust folder map, commands and remaining stages](docs/rust-migration.md).

## Build and use

Install Apple's command-line developer tools. Python 3 is needed for tests.
Run these commands from this directory:

```sh
make -j8
./build/macos-arm64/uharc a -m3 -r archive.uha input-directory
./build/macos-arm64/uharc t archive.uha
./build/macos-arm64/uharc x -toutput-directory archive.uha
make test
```

`make` selects the macOS build on macOS and the upstream portable build on
other systems. `make -f Makefile.macos` remains available explicitly. Generated
binaries and reports belong in `build/` and are excluded from Git.

The C macOS executable is `build/macos-arm64/uharc`; the Cargo executable is
`target/release/uharc`. The former `native/`
directory has been flattened into this repository root. User apps and archives
are kept separately in the ignored `local-inputs/` directory.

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
| [crates/](docs/rust-migration.md) | Rust core, compatibility bridge, and CLI |
| [src/](src/) | Compilable C source, headers, and codec tables |
| [tests/](tests/README.md) | Regression tests and additional original-binary fixtures |
| [corpus/](corpus/README.md) | Reference input files and original archives used by the tests |
| [docs/](docs/README.md) | Development workflow, code map, format notes, and validation results |
| [research/ghidra/](research/ghidra/README.md) | Ghidra projects, decompiler exports, and imported Windows DLL references |
| [docs/upstream/](docs/upstream/) | Original manual, license, binary checksums, and upstream README snapshot |
| [bench/](bench/README.md) | Upstream performance and corpus-generation tools; several require Linux/GNU tools |
| [tools/](tools/README.md) | Ghidra export script and optional Linux/Windows build and packaging helpers |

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

## Current verification

The declared macOS ARM64 parity gate passes **731/731 complete normalized
archive comparisons** against original UHARC 0.6b. Sixteen additional full-path
cases pass their separate interoperability contract. Together these provide
**2,988 passing cross-decoding checks**. Only archive creation time and its
dependent header checksum are normalized; compressed payloads are unchanged.
The matrix covers all eight modes, CLI/options/transitions, twelve complete
Silesia files, mixed solid archives, ZIP inputs and retained failure witnesses.
See the [C reference record](docs/validation/c-reference.md) for reports and
intentional platform/CLI differences. Windows/Linux execution remains deferred.

The Apple Silicon build passes 89 reference-archive tests, 24 round trips,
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
The original executables and old test builds have been removed; saved validation
reports are in [docs/validation/](docs/validation/README.md).
