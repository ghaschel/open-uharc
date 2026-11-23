# Native function and module map

For the current implementation, use [the Rust code map](../code-map.md).
The C source is retired and recoverable from the verified checkpoint. For historical planning, use the [Rust-native redesign inventory](rust-native-inventory.md)
and its pinned baseline. The catalogs below describe the historical C organization.

The [combined native catalog](native-functions.tsv) maps **1,035 function
definitions** from their original names and locations to their current names
and locations. It covers every definition currently present in `src/`, including
header helpers, disabled code, and alternate compiler branches. The inventory
records 453 renamed definitions and 269 definitions moved to another file.

The native catalog and the historical-executable analysis answer different
navigation questions. Use the native catalog to find maintained C code; use the
[Ghidra function map](../../research/ghidra/function-map.tsv) to follow a binary
address into the reconstructed executable.

## Find a function

| Catalog | Definitions | Scope |
| --- | ---: | --- |
| [All native functions](native-functions.tsv) | 1,035 | Combined inventory with current source locations and preprocessor context |
| [ALZ orchestration](alz-functions.tsv) | 124 | Functions originally in `alz.c`: decoding, encoding, matching, parsing, scoring, selection, and diagnostics |
| [Application and archive](application-functions.tsv) | 103 | Commands, options, filesystem/output handling, archive writing, dispatch, and supporting utilities |
| [Codec helpers](codec-helper-functions.tsv) | 643 | Existing ALZ helpers, PPM, LZP, LZ78, RLE, filters, range coding, and SIMD helpers |
| [Legacy 0.4 codecs](legacy-functions.tsv) | 165 | Legacy decoder entry points, model operations, I/O, probabilities, and header helpers |

The combined table retains every source-catalog row. Its columns are:

| Column | Meaning |
| --- | --- |
| `domain` | The source catalog's area: `alz`, `application`, `codec-helper`, or `legacy` |
| `old_name`, `new_name` | Original and current C identifiers; equal values mean the name was retained |
| `responsibility` | The source catalog's description of the operation |
| `evidence` | The original evidence text, preserved without rewriting |
| `source` | Original source location; ALZ locations are extracted from its combined evidence/location field |
| `new_file` | Current source file and definition line, verified against the source snapshot |
| `preprocessor_context` | Enclosing conditional branches, including header guards; `unconditional` means no enclosing directive |
| `source_catalog`, `source_catalog_row` | The originating TSV and its physical row number, including the header |
| `catalog_destination` | The source catalog's destination value, preserved even when it contains only a filename |

Search either the old or new name, then open `new_file`. Paths are relative to
the repository root. For example:

```sh
rg -n 'ppm_d390_update|ppm_evaluate_symbol_cost_and_sse' docs/refactoring/native-functions.tsv
rg -n 'lz78_dictionary_reset' src
```

A catalog row describes a **source definition**, rather than a unique linked
symbol. The 1,035 definitions contain 1,032 distinct file/name pairs: the read,
write, and report audit helpers in `uha04_dec4_int.h` each have an enabled body
and a no-op alternative under `D4V_AUDIT`. Both versions have separate rows.
Two functions enclosed by `#if 0` are also retained. Compiler-specific SIMD
functions and optional LZP cross-check helpers remain in the inventory.

`preprocessor_context` records the enclosing directives; it does not evaluate
those directives for a particular build or summarize conditionals inside a
function body. Source line numbers describe this refactoring snapshot and can
move as code changes. Function names and source-catalog provenance provide the
more durable lookup keys. The names describe observed responsibilities; they
are not a claim to have recovered the original author's identifiers.

## Navigate the maintained modules

| Responsibility | Entry points and implementation modules |
| --- | --- |
| CLI dispatch and argument parsing | [`uharc.c`](../../src/uharc.c), [`cli_options.c`](../../src/cli_options.c) |
| Create, extract, test, and list commands | [`cli_create.c`](../../src/cli_create.c), [`cli_read.c`](../../src/cli_read.c) |
| CLI filesystem, console, and output services | [`cli_filesystem.c`](../../src/cli_filesystem.c), [`cli_console.c`](../../src/cli_console.c), [`cli_output.c`](../../src/cli_output.c), [`cli_selftest.c`](../../src/cli_selftest.c) |
| Archive metadata and payload dispatch | [`archive_writer.c`](../../src/archive_writer.c), [`container.c`](../../src/container.c), [`encode.c`](../../src/encode.c), [`decode.c`](../../src/decode.c) |
| ALZ encoding and decoding | [`alz.c`](../../src/alz.c), [`alz_decode.c`](../../src/alz_decode.c), [`alz_core.c`](../../src/alz_core.c) |
| ALZ match search and parsing | [`alz_matchfinder.c`](../../src/alz_matchfinder.c), [`alz_parser.c`](../../src/alz_parser.c), [`alz_match.c`](../../src/alz_match.c) |
| ALZ literal costs and learning | [`alz_literal_cost.c`](../../src/alz_literal_cost.c), [`alz_literal_live.c`](../../src/alz_literal_live.c), [`alz_literal_prepass.c`](../../src/alz_literal_prepass.c), [`alz_bm.c`](../../src/alz_bm.c) |
| ALZ block selection and replay | [`alz_selector.c`](../../src/alz_selector.c), [`alz_live.c`](../../src/alz_live.c), [`alz_multipass.c`](../../src/alz_multipass.c), [`alz_replay.c`](../../src/alz_replay.c) |
| PPM streams, context coding, and model updates | [`ppm.c`](../../src/ppm.c), [`ppm_encode.c`](../../src/ppm_encode.c), [`ppm_kernel.c`](../../src/ppm_kernel.c), [`ppm_post.c`](../../src/ppm_post.c) |
| PPM adaptive literal selection and cost evaluation | [`ppm_c550.c`](../../src/ppm_c550.c), [`ppm_d390.c`](../../src/ppm_d390.c); their function names now describe adaptive literal coding and symbol-cost evaluation |
| PPM block classification and candidate costs | [`ppm_class_select.c`](../../src/ppm_class_select.c), [`ppm_legacy_cost.c`](../../src/ppm_legacy_cost.c), [`ppm_blk_cost.c`](../../src/ppm_blk_cost.c), [`ppm_blocklen.c`](../../src/ppm_blocklen.c) |
| LZP prediction and literal probability model | [`lzp.c`](../../src/lzp.c), [`lzp_model.c`](../../src/lzp_model.c), [`lzp_model.h`](../../src/lzp_model.h) |
| Other codecs and shared transforms | [`lz78.c`](../../src/lz78.c), [`rle.c`](../../src/rle.c), [`filter.c`](../../src/filter.c), [`rangecoder.c`](../../src/rangecoder.c) |
| Legacy 0.4 decoder dispatch | [`uha04_codec.c`](../../src/uha04/uha04_codec.c), [`uha04_dec2.c`](../../src/uha04/uha04_dec2.c), [`uha04_dec3.c`](../../src/uha04/uha04_dec3.c) |
| Legacy core 4: initialization, block driver, and I/O | [`uha04_dec4_init.c`](../../src/uha04/uha04_dec4_init.c), [`uha04_dec4_clean.c`](../../src/uha04/uha04_dec4_clean.c), [`uha04_dec4_io.c`](../../src/uha04/uha04_dec4_io.c), [`uha04_dec4_memory.c`](../../src/uha04/uha04_dec4_memory.c) |
| Legacy core 4: literal, order, and predictor models | [`uha04_dec4_literal.c`](../../src/uha04/uha04_dec4_literal.c), [`uha04_dec4_orders.c`](../../src/uha04/uha04_dec4_orders.c), [`uha04_dec4_predictor.c`](../../src/uha04/uha04_dec4_predictor.c), [`uha04_dec4_predictor_order.c`](../../src/uha04/uha04_dec4_predictor_order.c) |
| Legacy core 4: history, probabilities, and range coding | [`uha04_dec4_history.c`](../../src/uha04/uha04_dec4_history.c), [`uha04_dec4_probability.c`](../../src/uha04/uha04_dec4_probability.c), [`uha04_dec4_range.c`](../../src/uha04/uha04_dec4_range.c), [`uha04_dec4_rc.c`](../../src/uha04/uha04_dec4_rc.c) |
| Legacy core 5: driver, I/O, model, and predictor | [`uha04_dec5.c`](../../src/uha04/uha04_dec5.c), [`uha04_dec5_io.c`](../../src/uha04/uha04_dec5_io.c), [`uha04_dec5_model.c`](../../src/uha04/uha04_dec5_model.c), [`uha04_dec5_predictor.c`](../../src/uha04/uha04_dec5_predictor.c) |

The new modules compile as independent translation units. Private headers carry
shared interfaces; codec state keeps its owning definition and lifetime. See the
[project code map](../code-map.md) for the wider source layout and the
[test map](../../tests/README.md) for validation entry points.

## Remaining large code and constant data

Responsibility-based modules make the code easier to locate, but several
functions still contain substantial control flow. These are useful targets for
later work with byte-parity checks around each change:

| Function | Current module | Lines in the definition, including comments |
| --- | --- | ---: |
| `uha_alz_encode` | [`alz.c`](../../src/alz.c#L265) | 4,217 |
| `alz_literal_prepass_walk_four_passes` | [`alz_literal_prepass.c`](../../src/alz_literal_prepass.c#L1013) | 849 |
| `alz_literal_prepass_walk_master` | [`alz_literal_prepass.c`](../../src/alz_literal_prepass.c#L159) | 842 |
| `uha04_core4_decode_ppm_literal` | [`uha04_dec4_literal.c`](../../src/uha04/uha04_dec4_literal.c#L61) | 838 |
| `alz_find_match_legacy` | [`alz_matchfinder.c`](../../src/alz_matchfinder.c#L1229) | 702 |
| `uha04_core4_update_predictor` | [`uha04_dec4_predictor.c`](../../src/uha04/uha04_dec4_predictor.c#L259) | 586 |

Large data files have a different role. The legacy
[`uha04_dec4_seed.c`](../../src/uha04/uha04_dec4_seed.c),
[`uha04_dec4_tables.c`](../../src/uha04/uha04_dec4_tables.c), and
[`uha04_dec5_tables.c`](../../src/uha04/uha04_dec5_tables.c) contain immutable
initialization and lookup data. The ALZ `*_vecs.inc` files hold reference
vectors, and [`selclk_data.h`](../../src/selclk_data.h) retains classifier image
data. Their size alone does not indicate a large function. Address-derived
table names, state fields, and historical filenames remain where they preserve
layout or provenance; this catalog inventories function definitions, not every
constant or field.

## Historical executable and Ghidra maps

The [full binary function map](../../research/ghidra/function-map.tsv), also
available as [JSON](../../research/ghidra/function-map.json), contains **515
functions: 456 verified and 59 probable, with zero unresolved entries**. Those
labels describe confidence in the assigned responsibility. A probable name
still requires care when reconstructing ABI details or algorithmic behavior;
zero unresolved entries does not mean every detail of the binary is proven.

Use the [readable export index](../../research/ghidra/exports/readable/README.md)
to navigate exports grouped by responsibility. These files are analysis
artifacts and are excluded from the native build. Keep the original binary
addresses as the key when comparing them with maintained source.

The original export and analysis inputs remain separate:

- [Raw Ghidra function index](../../research/ghidra/exports/uharc-unpacked-functions.tsv)
- [Raw decompiled C](../../research/ghidra/exports/uharc-unpacked-decomp.c) and [raw type declarations](../../research/ghidra/exports/uharc-unpacked-decomp.h)
- [Codec naming evidence](ghidra-codecs.json) and [application/runtime naming evidence](ghidra-application-runtime.json)
- [Ghidra project and export instructions](../../research/ghidra/README.md)

Native definitions and binary functions have different counts and granularity.
A helper split, inline function, alternate branch, or reconstructed operation
need not have a one-to-one counterpart in the executable. Use each map's
evidence to connect the two inventories.

## Work sequence after organization

1. Establish exact compressed-byte parity with the historical compressor across
   the intended modes, settings, and corpus. Round trips and comparison with
   the pre-refactor native executable support validation, but do not establish
   universal historical-compressor parity.
2. Port the understood behavior to Rust with the same fixtures and differential
   checks, preserving format and model-update semantics during the transition.
3. Expand size and memory limits deliberately, auditing format fields, counters,
   indices, arithmetic, allocation bounds, and compatibility decisions together.

The current ARM64 build is already a 64-bit executable. Larger archive or
working-set limits require examining those explicit constraints; changing the
host pointer width is not the remaining task. See
[development and validation](../development.md) for the current build workflow
and [the implementation plan](plan.md) for the organization work's scope.
