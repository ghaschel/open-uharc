# Expanded original-encoder parity — 2026-11-19

The final expanded matrix passes **374/374 complete normalized archive
comparisons** and **1,496/1,496 test/extraction directions**. Original output is
repeatable in every case; there are no mismatches, unstable references or
execution errors. The [JSON report](original-parity-expanded-reviewed.json)
records every case and its provenance. Full macOS regression and ASan/UBSan
suites also pass with the production fixes and strengthened tests.

Only archive creation date/time and their dependent header checksum are
normalized. Every stored payload, file CRC table, names block, attributes block
and semantic header field matches. Password ciphertext is compared unchanged.
This is not a claim that wall-clock creation bytes are identical.

## What the matrix adds

| Group | Cases | Scope |
| --- | ---: | --- |
| Original baseline | 32 | Eight modes, single/solid/empty, passwords, relative paths, order and selected options |
| Generated patterns | 32 | One-byte, all-byte alphabet, deterministic noise and mixed data in all eight modes |
| LZ78 oracle inputs | 26 | Exact encoding of existing run/code-width/pruning/solid fixtures, all six dictionary sizes |
| RLE boundaries | 36 | Three literal/escape byte values across 12 run lengths, including 254/255 and 65,535/65,536 |
| Effective dictionaries | 80 | All 16 power-of-two sizes, 1 KiB–32 MiB, in LZP, PPM and three ALZ modes |
| Automatic sizing / boundaries | 45 | Before/at/after 1 KiB, 64 KiB and 256 KiB in five codecs |
| Dictionary switches | 12 | `-md+/-md-` in six dictionary-based modes |
| Large default windows | 5 | Inputs above 8 MiB with expected 4 MiB default windows |
| Media / executable inputs | 60 | Audio/bitmap valid and near-miss signatures, valid x86; multimedia enabled/disabled in five modes |
| Solid ties | 16 | Identical and distinct equal-size members, empty members and reversed input order in all eight modes |
| Additional passwords | 14 | Seven modes with encrypted/plain header metadata; the baseline covers ALZ Best |
| Already-compressed input | 8 | Existing original archive as input in all eight modes |
| Source-code input | 8 | The pinned 1,103,123-byte Ghidra C export, independent of synthetic generators |

The 101 generated inputs total 72,817,019 bytes. Each explicit dictionary case
uses a stream 257 bytes larger than its requested window; the largest input is
33,554,689 bytes. Both original invocations and native output must have the
expected family/order, as well as identical normalized container bytes. This
distinguishes effective dictionary coverage from simply passing a large option
on an input that auto-scales down.

The new direct filter checks verify that the generated valid audio/bitmap/x86
inputs actually change under preprocessing and restore exactly; near-miss
signatures bypass the corresponding filter. These are complementary to the
complete original/native encoding comparisons.

Review strengthened the tie cases with distinct contents of equal size alongside
the identical pair, so a swap of two payloads can no longer hide behind identical
data. Source hash insertion order is explicitly sorted; regeneration is checked
under four Python hash seeds. The `-md+` rows assert reference equivalence but
have no independent effective-order expectation (explicit caps, `-md-` and large
defaults do). Executable near misses are covered by the native filter test;
original/native near-miss comparisons currently cover audio and bitmap inputs.

## Bugs exposed and corrected

1. **Dictionary caps were ignored in LZP and PPM.** Their wrapper selection now
   honors explicit caps and the 4 MiB default. A shared selector also gives
   `-md-` the original 1 KiB descriptor in LZP, PPM and ALZ; LZ78 uses its own
   equivalent 1 KiB cap. ALZ continues to disable matching when requested.
2. **LZ78 chose the smaller window at exact-size boundaries.** Original UHARC
   chooses the next power of two when input equals a window size, subject to the
   cap. The native selection now uses that strict larger-than-input rule.
3. **PPM partially ignored `-mm-`.** Later block classification was disabled,
   but the initial multimedia class could still be selected. Initial selection
   now respects the switch too.

The initial 16-case option probe reproduced eight differences. After dictionary
selection fixes, the first 359-case expansion passed 350 cases with nine byte
differences and all 1,436 decoding directions passing. Four differences were
the LZ78 header boundary; five were PPM multimedia-off payloads. All fourteen
saved original regression fixtures pass after their corresponding fixes.
The fixes restore original behavior; they are not compression improvements.

Fixtures and exact input recipes are in
[`tests/fixtures/encoder-options/`](../../tests/fixtures/encoder-options/README.md).
Each fixture test was observed failing before its production correction.

## Historical solid witness finding

The six current `ALL__m0/m1/m2/m3/mx/mz` archives have the same payload and file
CRC bytes as original-generated solid archives from the pinned direct harness.
The [witness recheck](solid-witness-recheck.json) records the hashes and per-region
comparison. Remaining container differences reflect path-table layout and
member timestamps in the old files. The earlier claim that current solid ALZ
witness payloads differ is therefore obsolete. This comparison does not recover
the historical creation commands or prove how the checked-in witnesses were made.

## Reproduction and stability checks

```sh
make -j8
python3 tests/generate_parity_matrix.py
python3 tests/test_original_parity.py \
  --binary build/macos-arm64/uharc \
  --original /opt/homebrew/opt/muharc/libexec/muharc/uharc.exe \
  --runner /opt/homebrew/opt/muharc/libexec/muharc/wibo \
  --manifest tests/fixtures/parity/expanded.json \
  --timeout 600 --report build/parity/expanded-run-002.json
```

Choose a new report path. The generator refuses changed existing inputs or
manifest bytes; it does not silently refresh reference pins. The full direct
comparison remains an explicit run requiring the pinned external tools. Ordinary
`make test` uses saved original regression archives and portable generator checks.

The final build is Apple Clang 21.0.0, `-O3`, ARM64, macOS 11.0 deployment target.
The executable remains `build/macos-arm64/uharc`; the JSON report records its
hash and the exact production/harness/generator source hashes. The final
release SHA-256 is
`005adb49379d0f1bab8b71b8994322c2636078d5c0181e9b234d4c92999afcbc`. Test builds use
temporary directories rather than adding project build trees:

```sh
PYTHONPYCACHEPREFIX=/tmp/uharc-parity-pycache \
  make -f Makefile.macos BUILD_DIR=/tmp/uharc-expanded-fixes -j8 test

UBSAN_OPTIONS=halt_on_error=1 PYTHONPYCACHEPREFIX=/tmp/uharc-parity-pycache \
  make -f Makefile.macos BUILD_DIR=/tmp/uharc-expanded-sanitize \
  OPT='-O1 -g' \
  SANITIZERS='-fsanitize=address,undefined -fno-omit-frame-pointer' -j8 test
```

Both full suites exited 0, with no reported sanitizer errors. The suites include
22 harness tests, seven generator tests, two filter-activation tests, fourteen
option regression vectors, 89 reference archives, 72 saved payload comparisons,
24 round trips, 52 LZ78 checks, raw codec malformed-input/bounds checks, progress,
directory/path/wildcard checks, metadata format/CLI checks and 257 POSIX metadata
checks. The filter-activation and Python writer-boundary helpers build temporary
uninstrumented shared libraries; the CLI and C test programs use the selected
instrumented build. The existing two unused ALZ diagnostic warnings remain.

## Remaining pre-Rust gate

This expansion exercises larger synthetic streams and a small independent
source/archive sample. A versioned, multi-domain real-world corpus in the tens
to hundreds of MiB is still needed, along with additional CLI/path/exclusion
interactions and deeper codec-state transitions beyond the listed boundaries.
The final C reference must then be frozen with its source, binary and evidence.

Direct comparisons remain in UTC because of the installed Wibo timezone behavior
documented in [container corrections](original-parity-container-fixes.md).
The native timezone and metadata suites run separately. Native Windows/Linux
runtime testing remains deferred until after the Rust port and initial
improvements. No Rust migration or compression-ratio improvement is claimed.
