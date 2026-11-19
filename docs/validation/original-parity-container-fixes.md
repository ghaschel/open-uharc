# Container parity corrections — 2026-11-19

All three differences found by the initial direct comparison are fixed. The
unchanged 32-case matrix now passes complete normalized archive comparison,
original repeatability and all 128 decoding checks. The
[JSON report](original-parity-container-fixes.json) records the tested source,
binary and input hashes, commands, decoded fields and individual results.
The [initial report](original-parity-initial.md) remains the before-fix evidence.

| Check | Result |
| --- | --- |
| Complete normalized archive identity | 32/32 |
| Exact stored payload, CRC table, names and attributes | 32/32 for each region |
| Original repeatability | 32/32 |
| Original archives tested/extracted by original and native | 64/64 |
| Native archives tested/extracted by original and native | 64/64 |
| Direct comparison errors / unstable references | 0 / 0 |
| Full macOS regression suite | Passed, exit 0 |
| Full macOS ASan/UBSan suite | Passed, exit 0; no reported sanitizer errors |
| Additional directory suite with original decoder | 15/15 groups: 14 CLI cases plus API limits |
| Native local-time vectors | 7/7, regular and sanitized builds |
| Saved original empty/container fixtures | Eight empty modes and four directory-selection cases pass |
| Full-path current-directory selections | Eight combinations pass, regular and sanitized builds |

Only archive creation date/time and their dependent header checksum are
normalized, after decoding the header XOR mask. Member timestamps, codec
descriptors, directory tables, checksums and encrypted post-header bytes remain
compared. This is normalized identity, not an assertion that wall-clock archive
creation bytes are identical.

## Corrections

1. **Legacy timestamps:** removed the fixed one-hour offset from both creation
   and extraction. DOS member times now use local civil time and two-second
   precision; extraction uses local `mktime` with daylight-saving selection.
   The metadata extension continues to retain absolute timestamps separately.
2. **Empty streams:** the container writer now emits the original's canonical
   `family=1, order=0, psize=0` descriptor for all eight modes. Codec payload
   algorithms are unchanged.
3. **Directory tables:** collection retains each source search's directory
   entry and maps sorted members back to it. Separate explicit file arguments
   retain repeated parent entries; wildcard members share an entry within a
   search; recursive searches retain the root entry before their children.
   Existing 16-bit directory-count/index fixes remain intact. Callers without
   collection provenance and oversized search tables retain the compact writer
   fallback, without an original byte-identity claim for that fallback.

The wider directory regression also exposed a full-path mismatch between a
current-directory parent ending in `/.` and its member path. The scanner now
uses consistent full-path spelling. `file.txt`, `./file.txt`, `*` and `.` are
tested with metadata both on and off. Full paths still extract beneath the
selected target directory.

Five small original-generated fixtures, their hashes and exact inputs are in
[`tests/fixtures/container/`](../../tests/fixtures/container/README.md).
The new container and timestamp suites are included in `make test` and need no
original executable. Before the corresponding fixes, the timezone suite failed
six of seven vectors and the empty-container comparison failed seven of eight
modes. Directory fixtures reproduced the grouping differences before correction.

## Timezone scope of the original runner

The Ghidra routines `crt_filetime_to_dos_datetime` and
`crt_dos_datetime_to_filetime` in
[`runtime_files.c`](../../research/ghidra/exports/readable/runtime_files.c)
call the Win32 local FILETIME/DOS conversion pairs. They do not impose a fixed
UTC+1 timezone.

The installed Wibo version was observed applying the timezone offset twice.
For a file timestamp of `2024-01-15T12:34:57Z` / `2024-07-15T12:34:57Z`:

| Timezone | Expected local DOS time, winter / summer | Original through installed Wibo |
| --- | --- | --- |
| UTC | 12:34:56 / 12:34:56 | 12:34:56 / 12:34:56 |
| America/Sao_Paulo | 09:34:56 / 09:34:56 | 06:34:56 / 06:34:56 |
| Europe/Berlin | 13:34:56 / 14:34:56 | 14:34:56 / 16:34:56 |

The direct comparison therefore remains in UTC. Native timezone behavior is
checked independently against literal civil-time expectations, including a
date/year rollover, and extraction must restore the source epoch rounded down
to DOS precision. These checks do not establish behavior for every historical
timezone rule or ambiguous daylight-saving transition. Windows/Linux runtime
validation remains deferred as agreed.

## Build and validation

Native release: `build/macos-arm64/uharc`, Mach-O ARM64. Build command `make -j8`,
Apple Clang 21.0.0 (`clang-2100.4.1.1`), default `-O3`, ARM64 and macOS 11.0
deployment target. Release SHA-256:

`ea0f078d6b62602ef5d67fef38eb87b239656ab1024cc2f41c9a220151947c5b`

The machine-readable report pins the original and runner hashes and the complete
production source hash inventory. Those recorded hashes were checked against
the final working files. No root Git revision is claimed while repository
attachment is still pending.

The full regression and sanitizer builds used temporary directories, keeping
the regular executable at its existing project path:

```sh
PYTHONPYCACHEPREFIX=/tmp/uharc-parity-pycache \
  make -f Makefile.macos BUILD_DIR=/tmp/uharc-container-regression -j8 test

UBSAN_OPTIONS=halt_on_error=1 PYTHONPYCACHEPREFIX=/tmp/uharc-parity-pycache \
  make -f Makefile.macos BUILD_DIR=/tmp/uharc-container-sanitize \
  OPT='-O1 -g' \
  SANITIZERS='-fsanitize=address,undefined -fno-omit-frame-pointer' -j8 test

python3 tests/test_directory_metadata.py build/macos-arm64/uharc \
  --runner /opt/homebrew/opt/muharc/libexec/muharc/wibo \
  --original /opt/homebrew/opt/muharc/libexec/muharc/uharc.exe
```

Both full suites passed the 89 reference archives, 24 round trips, 72 saved
payload comparisons, 52 LZ78 checks, raw codec bounds/malformed-input checks,
progress checks, directory/path/wildcard suites, 257 POSIX metadata checks,
metadata format/CLI checks, seven Ghidra checks and 19 harness checks.
The additional eight full-path selection combinations were added after the
full-suite runs and passed separately with the release and sanitized binaries.
The standalone Python writer-boundary helper still builds its own unsanitized
shared library; CLI and C tests use the selected instrumented binary/objects.
The two existing unused-symbol warnings in ALZ diagnostics remain unchanged.

## Next milestone

The initial matrix is clean and ready for broader parity coverage. Remaining
work includes effective dictionary sizes and toggles, codec state transitions,
larger independent inputs, additional filter/path combinations and investigation
of the older solid ALZ witness provenance. This result does not freeze the full
C reference or start the Rust port. See the
[parity plan](../original-compression-parity.md) for the pre-Rust gate.
