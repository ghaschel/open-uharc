# Refactoring validation — 2026-11-18

The function/module refactor preserves behavior in the measured cases below.
It does not establish universal original-encoder parity or improve compression
ratio. Native baseline comparisons and original-binary comparisons are listed
separately because they establish different properties.

## Native build and behavior

| Check | Result |
| --- | --- |
| Binary | Mach-O 64-bit ARM64; linked only to `libSystem` |
| Built-in self-tests | 4 passed |
| Reference archive tests | 89 passed |
| Compression/extraction round trips | 24 passed |
| Original-fixture payload/CRC/name comparisons | 72/72 passed |
| LZ78 original-fixture/native round-trip checks | 52/52 passed |
| LZ78 raw API | Oracle vectors, bounds/truncation, 288 round trips and 2,000 malformed inputs passed |
| Full native suite with ASan/UBSan | Passed; `UBSAN_OPTIONS=halt_on_error=1` |
| Preserved native executable vs refactored executable | 179/179 archives identical after header creation-time/checksum normalization; stdout/stderr/status also match |
| Additional external archives vs native baseline | 104/104 integrity/extraction passes in both builds; all 453 file paths and SHA-256 values match |
| Original Windows executable, general cross-decoding | 19/19 cases, 38 encoding directions; total sizes match |
| Original Windows executable, focused LZ78 cross-decoding | 52/52 checks across 26 cases |
| Decoder benchmark library linkage | Built without CLI modules; decoded `hello.txt__m3.uha` with matching CRC |
| Export tooling regression tests | 7 passed |

The native equivalence matrix compares 9,534,829 payload bytes and all metadata
bytes. It contains 96 corpus singles, 8 full-corpus solid streams, 8 shared-boundary
solid streams, 24 EXE/BMP/WAV filter singles, 16 password/header variants,
3 default/environment cases, 4 path modes, 8 multimedia settings, 6 LZ78
dictionary sizes, 5 ALZ dictionary sizes and 1 SFX archive.

The external corpus comes from `bench/fetch_ext_corpus.sh` and contains 103
UHARC 0.4 archives plus one 0.6 archive. It is cached locally and not tracked.
Passwords were `secret` for `v04_pw*`, `secret42` for other `*_pw*`, and absent
otherwise. Both binaries ran `t` and `x`; there were no baseline failures,
candidate failures, missing files, extra files or changed contents.

The original executable ran through Wibo/Rosetta only for the explicit original
cross-tests. Original cross-decoding and matching archive sizes do not themselves
prove identical compressed bytes; exact-byte claims above refer only to the
explicit payload/equivalence suites.

## Structural and Ghidra checks

All 1,035 native source definitions are represented in the combined catalog,
including alternate preprocessor branches and disabled helpers. Per-domain
checks compared original function tokens after reversing identifier changes,
and verified constant data and shared-state ownership. Modified units and
optional LZP/legacy audit branches were compiled separately. Public codec APIs
were retained. Independent review found no native state/linkage regression.

All 515 original binary functions have mapped names and evidence: 456 verified,
59 probable. The saved project and named export preserve all entry addresses,
body sizes, thunk flags and signature types. Naming changed metadata only;
initialized program memory hash before/after:

`991994a020c480b732244da4302bb458d13f1d8edea1f2217cb01315aeefd50f`

The readable export contains 55 responsibility modules plus `globals.c` and
`types.h`. Function declarations/bodies are preserved verbatim from the named
Ghidra export. Original unnamed exports remain available for comparison.
These exports are not compilable native C; inferred register parameters and
conflicting types remain visible.

## Reproduction and identity

```sh
make -j8 test
UBSAN_OPTIONS=halt_on_error=1 make -j8 sanitize
python3 tests/test_refactor_equivalence.py \
  build/refactor-baseline/uharc build/macos-arm64/uharc \
  --report build/macos-arm64/refactor-equivalence.json
python3 tests/test_original_compat.py \
  --binary build/macos-arm64/uharc \
  --original /path/to/uharc-original.exe \
  --runner /opt/homebrew/opt/muharc/libexec/muharc/wibo \
  --report build/macos-arm64/refactor-compatibility.json
python3 tests/test_lz78.py build/macos-arm64/uharc \
  --original /path/to/uharc-original.exe \
  --runner /opt/homebrew/opt/muharc/libexec/muharc/wibo
```

| Artifact | SHA-256 |
| --- | --- |
| Pre-refactor native binary | `afa94f58b5c7a1714dd6cad77ebe6dc852c79f28a489284d3bff25ac1760e28a` |
| Refactored native binary | `69d93a90fa3ac10295d291b9f93f204256ac0fed3173bc7c00845f20bdfec117` |
| User's packed original | `a473281bce53d0dae8dc563eb2e20aee99476833dc3d4b2929bf576b8e368e1c` |
| Canonical unpacked original | `a73c1b5e13fcb5a0fb7210f03d41ca67db0ab9f4b4ac4191ac169c90f72d2ea3` |

Binary hashes identify that local build; they are not a promise of reproducible
Mach-O bytes across compiler versions. The old executable baseline and build
folders have been removed. Small [reports](../validation/README.md) remain; the
commands above record the original validation workflow and require an externally
supplied pre-refactor binary to repeat the equivalence comparison. The plan and
catalogs are tracked project material.
