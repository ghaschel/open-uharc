# Ghidra analysis workspace

Start with **[`projects/unpacked/uharc-unpacked.gpr`](projects/unpacked/uharc-unpacked.gpr)**.
It analyzes the real UHARC 0.6b executable after UPX unpacking. All 515 internal
functions now have responsibility-based names and evidence comments in the
project. The [function map](function-map.tsv) records 456 verified and 59 probable
interpretations; [JSON](function-map.json) retains additional ABI/source notes.

| Location | Contents |
| --- | --- |
| `projects/unpacked/` | Main project: unpacked executable and analysis database |
| `projects/initial/` | The initial user project, preserved with its imported DLLs and earlier analysis |
| `exports/uharc-unpacked-*` | Original, unnamed C/header/function-index snapshot retained for comparison |
| [`exports/readable/`](exports/readable/README.md) | Named pseudocode grouped into 55 responsibility modules, globals, types, and a function index |
| `function-map.json`, `function-map.tsv` | Original address/name, assigned name, responsibility, confidence, and evidence |
| `libraries/` | `kernel32.dll` and `user32.dll`, retained as Windows import references |

A `.gpr` file and its same-named `.rep/` directory are a pair. Keep them
together. Files inside `.rep/`, including Ghidra's indexes and journals, are
database internals; do not clean them by filename or edit them as source.
Both projects were moved with their database contents hash-verified. The main
unpacked project was subsequently updated with the reviewed names/comments;
the initial project remains preserved. The temporary pre-naming build backup
was removed during cleanup. Ghidra can rewrite session indexes
even on read-only opens; compare program contents rather than database-file
hashes when checking an analysis edit.

The naming script verified that initialized program memory was unchanged
(SHA-256 `991994a020c480b732244da4302bb458d13f1d8edea1f2217cb01315aeefd50f`).
All 515 entry addresses, body sizes, signature types, and thunk flags also
match the original function index. This memory hash covers initialized Ghidra
memory blocks, not the PE file on disk.

The DLLs are useful for reproducing the initial analysis; the native macOS
program does not load or link against them. The unpacked analysis and native
build can be used without installing those DLLs into the operating system.

## Executables and exports

The standalone historical executables are no longer bundled. Their hashes
remain in [`docs/upstream/SHA256SUMS`](../../docs/upstream/SHA256SUMS). The existing
Ghidra projects retain their imported programs and can be opened without the
external PE files. Supply a matching original externally only for a fresh import
or original-executable comparisons.

The exports were produced with Ghidra 12.2 and Java 25. The scripts apply names
and comments without changing signatures or re-running analysis. The current
Windows compiler specification still has unresolved Watcom register/calling
conventions; named pseudocode is **analysis material, not compilable C**.

To reproduce the named export, close the project in the GUI and run from the
repository root, with `GHIDRA_HOME` set to the Ghidra installation directory:

```sh
python3 tools/ghidra/organize_exports.py merge \
  --parts docs/refactoring/ghidra-application-runtime.json \
          docs/refactoring/ghidra-codecs.json \
  --index research/ghidra/exports/uharc-unpacked-functions.tsv \
  --out research/ghidra/function-map.json
mkdir -p build/ghidra-named-export
"$GHIDRA_HOME/support/analyzeHeadless" \
  research/ghidra/projects/unpacked uharc-unpacked \
  -process uharc-unpacked.exe -noanalysis \
  -scriptPath tools/ghidra \
  -postScript ApplyFunctionNames.java research/ghidra/function-map.tsv \
  -postScript ExportUharc.java build/ghidra-named-export
python3 tools/ghidra/organize_exports.py split \
  --source build/ghidra-named-export/uharc-unpacked-decomp.c \
  --header build/ghidra-named-export/uharc-unpacked-decomp.h \
  --mapping research/ghidra/function-map.json \
  --out research/ghidra/exports/readable
```

Applying the same map again is supported. An unexpected existing function name
causes validation to fail before edits, protecting subsequent manual renames.
Keep the original exports untouched; use `build/ghidra-named-export/` for the
intermediate monolithic export. The splitter preserves function text verbatim,
including inference warnings and imperfect types.

The import name inside the existing project remains `uharc-unpacked.exe`.
Moving the original binary does not rename that database entry. If creating a
fresh project instead, import an externally supplied canonical unpacked
`UHARC.EXE` and verify it against the saved checksum.

The old export of only the UPX loader was removed. It did not describe UHARC's
compression algorithms.
