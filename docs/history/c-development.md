# Historical C development record

Retired workflow; use `../development.md` for current commands. Paths below refer to the historical checkout.

# UHARC for Apple Silicon: development baseline

For the production Rust implementation, use [the Rust build and validation guide](rust-migration.md).
The Makefile commands and historical results below describe the frozen C reference.

This checkout builds a native macOS ARM64 command-line compressor and extractor
from [seb3773/uharc](https://github.com/seb3773/uharc), upstream commit
`9aa314bb53cb986f2ff4ae32d76199cf55920f4a`. The project repository is
[ghaschel/open-uharc](https://github.com/ghaschel/open-uharc).
It is an independent reconstruction, not Uwe Herklotz's original source code.
The initial ARM64 port needed no codec changes. The incomplete LZ78 codec has
since been replaced to fix interoperability with original UHARC 0.6b.

The output is a Mach-O ARM64 executable linked only to macOS's `libSystem`.
Wibo, Wine and Rosetta are not runtime dependencies. The installed Wibo runtime
is used only to run the historical Windows executable in compatibility tests.

## Build and use

Requirements: Apple's command-line developer tools; Python 3 for the tests.
From the repository root:

```sh
make -f Makefile.macos -j8
./build/macos-arm64/uharc a -m3 -r archive.uha input-directory
./build/macos-arm64/uharc t archive.uha
./build/macos-arm64/uharc x -toutput-directory archive.uha
```

For PPM compression, replace `-m3` with `-mx`. Which produces the smaller file
depends on the input. Nothing is installed globally, so the existing `muharc`
wrapper remains available separately. The root Makefile selects the macOS build;
the portable GCC/MinGW rules live in `tools/build/Makefile.portable`.

The build targets macOS 11.0 or newer, but has only been exercised on this Mac's
current macOS version; compatibility with older OS releases is not yet tested.

## Verification on 2026-11-18

The subsequent [expanded parity milestone](validation/original-parity-expanded.md)
adds a 374-case original-encoder matrix and corrects dictionary option handling,
exact LZ78 window boundaries and disabled PPM multimedia classification. Its
report records current verification separately from the earlier milestones below.

For the current 2026-11-19 container corrections and fresh macOS regression and
sanitizer results, see [the follow-up validation](validation/original-parity-container-fixes.md).
The records below describe earlier milestones unless stated otherwise.

The full macOS suite passed again after moving the project to the root on
2026-11-19. See [root layout verification](validation/root-layout.md) for the
clean-build result and repository connection status. Sanitizers below describe
the earlier run, not a new sanitizer run after relocation.

```sh
make -f Makefile.macos test
UBSAN_OPTIONS=halt_on_error=1 make -f Makefile.macos -j8 sanitize
```

| Check | Result |
| --- | --- |
| Native executable architecture | ARM64 |
| Built-in self-tests | 4 passed |
| Upstream reference archive suite | 89 passed |
| Compression/extraction round trips | 24 passed |
| Exact encoded payload, CRC table and names block comparisons | 72/72 passed |
| Same suites with AddressSanitizer and UndefinedBehaviorSanitizer | Passed with no reported sanitizer errors |
| Additional original-binary compatibility cases | 19/19 passed, both directions |
| Focused LZ78 original-binary checks | 52/52 passed across 26 cases |
| Raw LZ78 API checks | Oracle vectors, truncation/bounds, 288 round trips and 2,000 malformed-input cases passed |
| Historical post-refactor native baseline comparison (before progress/metadata fixes) | 179/179 archives; exact payload and metadata after creation-time/checksum normalization |
| Additional external corpus, compared with native baseline | 104/104 archives; 453 extracted paths/content hashes identical |
| Ghidra export workflow | 7 regression tests passed; 515 named functions in 55 modules |

These results establish a development baseline, not universal format coverage.
Original-encoder checks still use a small reference corpus. The additional 104
archives extend legacy-decoder coverage, with the previous native binary as the
comparison reference. Large files, unusual paths and every optional switch have
not all been independently validated against original UHARC.

The parity test previously compared timestamps embedded in the trailing
attributes block, causing failures after a fresh Git checkout even when the
codec output was identical. It now verifies header checksums and boundaries,
requires exact payload/CRC/name bytes, and integrity-tests generated archives.
Timestamp-bearing attributes are explicitly excluded from bit-exact comparison.
This does not claim whole-archive byte identity.

The refactored Apple Clang build reports two existing unused diagnostic-symbol
warnings in `alz_d2score.c` and `alz_live.c`. The earlier duplicate-typedef
warning is absent after separating the modules. No warning suppression was added.

## Live progress and directory metadata

Compression now reports actual processed bytes in all eight codec modes. The
terminal display updates in place with percentage, MiB/s, elapsed time and a
phase-local ETA; `-d2` adds emitted packed bytes. Final statistics include input
and archive sizes, ratio and measured elapsed time. `-d0` stays quiet. Redirected
output uses occasional plain lines, with no terminal escape sequences.

The optional process-wide callback API is in `src/progress.h`; presentation is
in `src/cli_progress.c`. Callbacks are throttled by work in the codecs and by time
in the CLI. Metadata compression is suppressed from payload progress. Analysis
phases without a known work total show their name without a percentage. The
percentages describe the current phase, not the entire archive operation.
Extraction/testing show their phase and measured total time; they do not yet
provide intermediate decompression percentages.

The directory writer previously truncated a 16-bit directory count to one byte
and could associate sorted members with the wrong directory. It now writes
both index/count bytes and preserves each CLI source search's directory entry
through member sorting, matching original collection groups. API calls without
source-search information retain the compact directory-table fallback.
Full paths are extracted beneath the selected output directory, with
traversal above the target rejected. Existing archives are not rewritten. See the
[diagnosis and regression coverage](directory-metadata-fix.md).

Additional validation after these changes:

- All regular and ASan/UBSan suites pass, including live pseudo-terminal output,
  quiet/piped output, callback byte identity, and extraction-path regressions.
- Directory tests cover 255/256/257 entries and 65,535/65,536 API boundaries.
  Fourteen CLI cases are tested/extracted with native and original UHARC;
  one additional API group checks representable metadata limits.
- A synthetic 1,815-file tree in 19 directories passes with the reported
  `-ph+ -d2 -ed+ -pf -r+ -m3 -mm+ -md+ -md32768 -b32768` options. The full
  extracted file set and bytes match under both decoders.
- All eight modes retain exact payload bytes with callbacks on/off. A separate
  40-case comparison across five path modes also retained baseline payloads.

The standalone Python writer-boundary tests compile a temporary shared library
without sanitizers; the CLI and C callback tests use the selected native or
sanitized build. Directory metadata and CLI output intentionally differ from
the earlier refactoring snapshot, so its whole-archive/stdout equivalence test
is no longer an acceptance test for the current fixes.

## Function naming and module organization

The later [macOS bundle investigation](macos-bundles.md) found that the
`*.*` selector omitted extensionless files. Its literal-dot behavior is retained
by request; use `*` or a directory to include those files. Direct legacy UHA still does not preserve Unix
permissions, symbolic links or macOS extended attributes; the documented tar
workflow was checked against the real ROSilicon bundle. Codec round trips alone
must not be treated as proof that a macOS application bundle is fully restored.

The refactoring snapshot catalogs all 1,035 native function definitions: 453 definitions
renamed and 269 moved between files. CLI dispatch is now 226 lines; commands,
filesystem services, console handling and metadata writing have their own units.
ALZ, LZP, PPM classification and legacy decoders have responsibility-based modules
with explicit private interfaces. Some large algorithmic functions remain; see
the [complete catalog and module map](refactoring/README.md).

The original Ghidra project now names all 515 functions and records evidence
and confidence. There are 456 verified and 59 probable interpretations. The
named export is split into 55 analysis modules; original exports are retained.
Program bytes, function addresses/body sizes, thunk flags and signature types
were verified unchanged. Naming does not resolve every Watcom ABI inference.

Before the progress and metadata fixes, the refactor preserved codec behavior
in the tested matrix. That historical comparison used:

```sh
python3 tests/test_refactor_equivalence.py \
  build/refactor-baseline/uharc build/macos-arm64/uharc \
  --report build/macos-arm64/refactor-equivalence.json
```

All 179 archives passed, including eight modes, single/solid streams, multimedia
filters, passwords, dictionary sizes, path modes, environment defaults and SFX.
The comparison covered 9,534,829 payload bytes and every metadata byte, with
only header creation time and its dependent checksum normalized. Creation/test
output and exit statuses matched. That baseline binary and the old build folders
were removed during cleanup. The command above records the historical run;
rerunning it requires the matching baseline binary supplied externally. Reports
remain in [validation/](validation/README.md); hashes and scope are in the
[validation record](refactoring/validation.md).

## Original executable cross-check

The unpacked executable supplied for this project is SHA-256 identical to
the original upstream unpacked `UHARC.EXE`:

`a73c1b5e13fcb5a0fb7210f03d41ca67db0ab9f4b4ac4191ac169c90f72d2ea3`

Historical executables are external test tools and are no longer bundled.
Their checksums and original documentation remain in `docs/upstream/`.
To compare against an external packed original using the installed Wibo runtime:

```sh
python3 tests/test_original_compat.py \
  --binary build/macos-arm64/uharc \
  --original /path/to/uharc-original.exe \
  --runner /opt/homebrew/opt/muharc/libexec/muharc/wibo \
  --report build/macos-arm64/compatibility.json
```

The harness compares complete extracted file sets and SHA-256 hashes in both
directions, including empty files and a solid 12-file archive. It also checks
password protection, a smaller dictionary and disabled multimedia detection.
All six advertised compression modes (`-m0`, `-m1`, `-m2`, `-m3`, `-mx`, `-mz`)
and the tested RLE and LZ78 cases passed. The 19 passing cases represent 38
successfully tested encoding directions. Their total archive sizes matched the original
in that pre-metadata run; current default-on metadata intentionally adds bytes.
The saved [report](validation/compatibility.json) records that historical result.
Timings are single measurements and the original runs under translation; they
must not be interpreted as a native CPU performance comparison.

## LZ78 interoperability fix

The upstream `-mw` implementation contained sample-specific heuristics and an
invalid fallback: it wrote uncompressed bytes while retaining the LZ78 method
tag. Its decoder treated equal packed/unpacked lengths as raw data. These
matching mistakes could pass a self-round-trip while original UHARC rejected
the archive, and the decoder also failed on genuine original archives.

`src/lz78.c` now implements the format's LZW-style dictionary, MSB-first
variable-width codes, adaptive literal coding, reset symbols, long-run symbols,
and dictionary pruning/compaction. It replaces the sample replay paths with
general algorithms. `src/encode.c` propagates codec errors and always writes
an actual LZ78 payload for nonempty LZ78 streams, including when the payload is
larger than the input. There is no raw fallback under an LZ78 tag.

The decoder was adapted from James Carruthers' independent `uharc-rs` decoder
and checked against the corresponding routines in this project's original
binary. Attribution and its MIT license are in `THIRD-PARTY-NOTICES.md`.

The new suite started at 3/48 passing checks against the upstream codec. After
the replacement and two additional run-boundary cases, all 52 checks pass.
The 26 cases cover all six LZ78 dictionary sizes, dictionary pruning, code-width
transitions, repeated sequences, incompressible bytes, long runs (including the
32-bit length branch), solid files, and empty input. Expected archives were
created and self-verified by the original binary. Their hashes and input hashes
are recorded in `tests/fixtures/lz78/manifest.json`.

```sh
python3 tests/test_lz78.py build/macos-arm64/uharc \
  --original /path/to/uharc-original.exe \
  --runner /opt/homebrew/opt/muharc/libexec/muharc/wibo
```

With those arguments, original UHARC extracts every native-generated test
archive and the native decoder extracts every original reference archive;
complete file sets and bytes must match. Without those arguments (including
under `make test`), the suite uses the saved original archives for decoding and
native round trips for encoding. `tests/test_lz78_api.c` adds direct codec
checks, including rejection of truncated/oversized runs, output bounds, and a
bounded malformed-input smoke test. This is not exhaustive fuzzing.

The previously failing mixed input is 35,003 bytes. The old native archive was
35,076 bytes and incompatible; the corrected archive is 6,600 bytes, matching
the original. The solid 12-file LZ78 archive is 501,369 bytes in both encoders.
This restores the intended compression; it is not an improvement over original
UHARC's compression ratio.

## Roadmap after the C baseline

The next gate is broader **exact original-encoder parity**, followed by gradual
Rust migration, then deliberate expansion of size/memory limits. ARM64 execution
is already 64-bit. See the [roadmap](roadmap.md) for acceptance criteria and the
distinction between pointer width, algorithm arithmetic and archive fields.

Compression-ratio experiments follow that stable baseline:

1. Keep this native build as the reproducible baseline. Preserve exact extraction
   and original-decoder interoperability tests for format-compatible changes.
2. Build a larger, independent benchmark set representative of the intended
   workload: source code, structured data, executables, raw media, and already
   compressed data. Keep a held-out set and report total archive bytes, encode
   time, decode time and peak memory, with fixed options and repeated timings.
3. Investigate encoder decisions first: match selection/parsing, file order for
   solid archives, mode selection and existing reversible filters. These may
   improve ratio without changing what the decoder understands, but every
   candidate must demonstrate a measured gain and pass cross-decoding tests.
4. Treat larger dictionaries beyond the format's limits, new probability models,
   new filters or independently decodable blocks as a separate versioned-format
   project if they require decoder changes. Retain legacy `.uha` reading.

Native compilation and ARM vectorization primarily affect speed; they do not
by themselves make archives smaller. There is no demonstrated compression-ratio
improvement yet. No manual Ghidra work is required to use this baseline. Consult
the unpacked Ghidra project when a particular function or format detail needs
checking against the original machine code.

## Portable filesystem metadata

The CLI now defaults to a versioned metadata extension. The format and filesystem
backends are separate from the codecs: `metadata.c`, `fs_metadata_posix.c`,
`fs_metadata_windows.c`, with orchestration in `cli_metadata.c` and `cli_create.c`.
`--metadata=off` preserves the legacy writer path used by payload parity tests.

`make test` also runs format bounds/corruption tests, the POSIX backend test,
and metadata CLI integration tests. `make sanitize` covers those same tests.
The workflow `.github/workflows/metadata.yml` builds macOS ARM64, Linux and
Windows and runs platform tests. A configured workflow is not evidence of a
successful remote run: local validation here is macOS only.

See [metadata support](filesystem-metadata.md) for native/foreign field behavior
and [bundle validation](macos-bundles.md) for the actual ROSilicon result.

Local validation on 2026-11-19 passed the full normal and ASan/UBSan suites,
including the format tests, 257 POSIX backend assertions, and 14 metadata CLI
tests (one covering all eight codecs). Original UHARC interoperability also
passed 19 cases in 38 encoding directions with metadata-bearing native archives.
After removing duplicate reporting of OS-added xattrs, the focused backend/CLI
suites were repeated normally and under sanitizers, and the CLI progress test
passed. The actual ALZ-m3 app round trip reported exactly 1,868 OS-added provenance
attributes, zero restoration failures, no lost source attributes or file bytes,
and a valid strict deep code signature. The source bundle was not altered apart
from access-time effects inherent in reading.
