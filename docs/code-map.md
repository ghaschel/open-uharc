# Code map

All production source lives in `src/`. Headers and generated codec tables stay
beside their consumers, so the existing include paths remain straightforward.

| Area | Start here |
| --- | --- |
| CLI dispatch and options | [`uharc.c`](../src/uharc.c), [`cli_options.c`](../src/cli_options.c) |
| Create, extract, test, and list commands | [`cli_create.c`](../src/cli_create.c), [`cli_read.c`](../src/cli_read.c) |
| Filesystem, console, logging, and display | [`cli_filesystem.c`](../src/cli_filesystem.c), [`cli_console.c`](../src/cli_console.c), [`cli_output.c`](../src/cli_output.c), [`wildcard.c`](../src/wildcard.c) |
| Portable filesystem metadata and safe restoration | [`metadata.c`](../src/metadata.c), [`cli_metadata.c`](../src/cli_metadata.c), [`fs_metadata_posix.c`](../src/fs_metadata_posix.c), [`fs_metadata_windows.c`](../src/fs_metadata_windows.c), [`cli_windows.c`](../src/cli_windows.c) |
| Progress callbacks and terminal display | [`progress.h`](../src/progress.h), [`progress.c`](../src/progress.c), [`cli_progress.c`](../src/cli_progress.c) |
| Shared archive types and container parsing | [`uha.h`](../src/uha.h), [`container.c`](../src/container.c) |
| Archive payload dispatch and metadata writing | [`encode.c`](../src/encode.c), [`decode.c`](../src/decode.c), [`archive_writer.c`](../src/archive_writer.c) |
| ALZ encode/decode (`-m1`, `-m2`, `-m3`) | [`alz.c`](../src/alz.c), [`alz_decode.c`](../src/alz_decode.c) |
| ALZ search, parsing, and literal costs | [`alz_matchfinder.c`](../src/alz_matchfinder.c), [`alz_parser.c`](../src/alz_parser.c), [`alz_literal_cost.c`](../src/alz_literal_cost.c), [`alz_literal_prepass.c`](../src/alz_literal_prepass.c) |
| PPM mode (`-mx`) | [`ppm.c`](../src/ppm.c), [`ppm_encode.c`](../src/ppm_encode.c), then `ppm_*` |
| PPM class selection | [`ppm_class_select.c`](../src/ppm_class_select.c) |
| LZP mode (`-mz`) and probability model | [`lzp.c`](../src/lzp.c), [`lzp_model.c`](../src/lzp_model.c) |
| LZ78 mode (`-mw`) | [`lz78.c`](../src/lz78.c) |
| Run-length coding (`-mr`) | [`rle.c`](../src/rle.c) |
| Reversible preprocessing and filters | [`filter.c`](../src/filter.c) |
| Range coding, checksums, and encryption | [`rangecoder.c`](../src/rangecoder.c), [`crc32.c`](../src/crc32.c), [`crypto.c`](../src/crypto.c) |
| Legacy UHARC 0.4 extraction | [`uha04_codec.c`](../src/uha04/uha04_codec.c), then the `uha04_dec4_*` and `uha04_dec5_*` modules |

The [complete function and module map](refactoring/README.md) catalogs the
1,035 native definitions in the refactoring snapshot, with old/new identifiers, responsibilities, source
locations, and conditional branches. It also explains the remaining large
functions and immutable tables. Public `uha_*` APIs retain their names.

For codec changes, start with a failing input, preserve its original bytes,
and compare decoded output byte for byte. The test map is in
[`tests/README.md`](../tests/README.md). Encoder/decoder round trips alone do
not establish compatibility: matching mistakes on both sides can hide a bug.

The [named Ghidra export](../research/ghidra/exports/readable/README.md)
contains 515 functions grouped into 55 responsibility modules. Its function
map records 456 verified and 59 probable interpretations. Raw exports remain
beside it for comparison. These are analysis files, not native build inputs;
the Ghidra project preserves the assembly and references behind the pseudocode.
