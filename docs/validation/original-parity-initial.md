# Initial direct parity run — 2026-11-19

This is the historical before-fix result. The three differences below were
subsequently corrected; see [container corrections](original-parity-container-fixes.md).

The comparison harness is implemented and its initial 32-case matrix has run on
macOS ARM64. [Machine-readable report](original-parity-initial.json) includes
binary/input/source hashes, arguments, source order, decoded headers, per-region
byte comparisons, first differing offsets, process results and extraction checks.

| Check | Result |
| --- | --- |
| Harness regression tests | 19 passed |
| Original repeatability, excluding only creation time and dependent header checksum | 32/32 |
| Exact compressed payload bytes, including password ciphertext where applicable | 32/32 |
| Exact stored file CRC tables | 32/32 |
| Exact stored names blocks | 31/32 |
| Exact stored attributes blocks | 0/32 |
| Complete normalized archive identity | 0/32 |
| Original archives extracted by original UHARC | 32/32 |
| Original archives extracted by native UHARC | 32/32 |
| Native archives extracted by original UHARC | 32/32 |
| Native archives extracted by native UHARC | 32/32 |

The harness correctly exits **1**: 32 cases are `DIFFERENT`, with no execution
errors or unstable references. Extraction also verifies complete file/directory
sets and content hashes. Successful decoding does not override byte differences.

## Findings to investigate next

1. **Member timestamps:** stored attributes differ in every case under the fixed
   `TZ=UTC` environment. Inspecting the single-file case shows original UHARC
   recording `2024-07-03 09:46:40` and native UHARC recording `10:46:40`. The
   native legacy writer explicitly adds 3,600 seconds before UTC conversion in
   `src/archive_writer.c`; the legacy extraction conversion also has a fixed
   offset in `src/cli_filesystem.c`. Do not normalize away member timestamps to
   claim complete parity. Establish matching conversion semantics and retest.
2. **Empty input headers:** seven of eight modes also differ in `family` or
   `order`. Their zero-length payloads match, but these semantic header bytes
   remain compared and fail the normalized archive comparison.
3. **Nested directory representation:** the original stores three directory
   entries and the native implementation stores two for the three-member nested
   case. Names and dependent checksums/lengths differ. Both representations now
   extract correctly in all four directions; exact container parity still needs
   a decision and implementation consistent with the declared baseline.

Fresh solid ALZ `-m1/-m2/-m3` payloads match the original in this manifest.
The historical `ALL__m*` witness discrepancy was not reproduced with these fresh,
explicitly ordered inputs and options. This does not establish the provenance
or explain the bytes of those older witnesses.

During harness development, the nested original self-extraction check initially
failed when original UHARC received POSIX member separators. Using Windows path
spelling for that executable resolved the failure. The final report uses this
correction and has 128/128 successful decoder checks. No compressor or decoder
implementation was changed during this task.

## Reproduction and scope

Native build: `make -j8`, Apple Clang 21.0.0 (`clang-2100.4.1.1`), default
`Makefile.macos` options (`-O3`, ARM64, macOS 11.0 deployment target).
Native SHA-256:
`c1836f8e42d67f12409fe8ed3a7c6e200d63ab10b2c13602cbf8b2849c4e51ed`.
Original and runner hashes are pinned in the manifest and included in the report.

Run instructions are in [tests/README.md](../../tests/README.md). Choose a new
report/artifact path each time; existing evidence is never silently overwritten.
The initial failing cases are retained under `build/parity/initial-cases/`, with
inputs, all three archives and `case.json`. Recorded command working directories
refer to their temporary execution locations; each case supplies `replay_cwd`
for the retained copy. Build artifacts remain ignored by Git.

Only the initial matrix has run. Large inputs, all effective dictionary sizes,
additional filters, codec transition boundaries and the remaining path modes
still belong to the broader [parity plan](../original-compression-parity.md).
Windows/Linux runtime validation remains deferred until after the Rust port and
initial improvements. This task did not rerun the unrelated macOS sanitizer suite.
