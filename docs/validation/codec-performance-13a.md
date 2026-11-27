# Task 13a — UHA03 PPM compatibility completion

Date: 2026-11-25. **The missing UHA03 PPM decoder is implemented and validated.**
Task 13's earlier review checkpoint was not completion: it left methods 22–35
unsupported. This follow-up closes that implementation gap before task 14.
Historical task 13 results remain unchanged in their report and JSON.

## Implementation and verification

The independent safe Rust model owns its dictionary, 48-row match model,
frequency planes, compact context records, distance rankings, channel predictors,
text expansion and member-boundary state. It uses the existing UHA03 byte-reservoir
range coder and preserves the complete family byte, including Kennedy handling.
There is no C-address emulator, unsafe code or C linkage.

UHA04 supplied the Rust structure, but its semantics were not substituted:
UHA03 uses different match hashes/classes, two match-length contexts, rolling
three-bit decision history, smaller binary prediction tables and distance ranking.
Its excluded order prediction stops updates unconditionally. The immutable text
words are inverted in the original table. An independent C/Rust diagnostic trace
matched all 50,000 random-case symbols and 100,142 range/symbol events after the
history correction. All diagnostic code was removed from production before timing.

The original-corpus test first failed at the unsupported PPM gate. It now requires
all 10 PPM archives to list, test and extract with the independent member hashes.
Both complete workspace suites pass: **200 debug and 200 release tests**, covering
**219 original extraction trees**: 48 UHA02, 68 UHA03 and 103 UHA04. Five final debug
legacy tests also pass after a final review narrowed promotion reset to UHA03's
two match planes. Release validation uses that final source. Formatting,
Clippy with warnings denied, and whitespace checks pass.

Additional coverage includes wrong passwords and corrupt PPM without published
files, truncation, output canaries, reuse after failure, simultaneous PPM jobs,
and 14 dictionary-size variants of the one-byte witness. These variants are
explicitly derived; they do not expand the count of independently generated
original archives. Existing UHA04/UHA06, archive, metadata and isolation tests
remain passing. The external 731-case modern replay passed task 12; no encoder or
shared codec implementation changed here, so it was not repeated.

## Ordinary release comparison

Eight measured samples after one warmup; medians below. Time includes CLI startup,
archive reading, table decoding, PPM, transforms and CRC, without extraction writes.
Negative change means Rust takes less elapsed time. Small jobs are dominated by
startup/model initialization and do not establish isolated codec throughput.

UHA03 uses the separately pinned legacy C `ae4c54e3…` from seb3773 revision
`dde87c26501855069580ea44359b00519f9e4eaf`. The unchanged frozen campaign C
`12e9b242…` cannot decode UHA03. Task 13 Rust `a54128f2…` also rejects PPM03, so
there is no preceding-Rust PPM03 speed baseline. The UHA04 control compares it
with current Rust and frozen C.

| Original archive | Rust ms | C ms | Rust elapsed change | Rust / C CPU ms | Rust / C RSS MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| filt_fax_mx.uha | 45.68 | 186.32 | -75.5% | 43.32 / 183.43 | 23.5 / 25.4 |
| ppm_kennedy.uha | 93.15 | 416.85 | -77.7% | 90.75 / 413.33 | 23.0 / 24.7 |
| ppm_md1.uha | 140.26 | 506.14 | -72.3% | 137.27 / 502.37 | 21.6 / 24.0 |
| pwph_mx.uha | 77.71 | 284.49 | -72.7% | 75.28 / 280.01 | 21.9 / 24.4 |
| single_image_mx.uha | 31.39 | 121.59 | -74.2% | 29.18 / 118.61 | 21.2 / 23.8 |
| single_one_mx.uha | 5.28 | 5.59 | -5.5% | 3.56 / 3.69 | 20.9 / 23.6 |
| single_random_mx.uha | 31.61 | 84.99 | -62.8% | 29.51 / 82.46 | 21.1 / 23.8 |
| single_sound_mx.uha | 62.37 | 212.86 | -70.7% | 60.18 / 209.97 | 21.4 / 24.1 |
| single_text_mx.uha | 24.51 | 78.13 | -68.6% | 22.26 / 75.39 | 21.5 / 24.0 |
| single_zeros_mx.uha | 6.59 | 9.24 | -28.7% | 4.63 / 7.14 | 21.1 / 23.8 |

UHA04 PPM control: current Rust 325.53 ms, preceding Rust 323.88 ms,
frozen C 319.24 ms; current versus preceding +0.51%.
No universal speed claim or speed-only optimization is made. This work provides
compatibility and establishes the missing baseline. Raw samples, CPU, RSS,
commands, hashes and profile results are in [the evidence JSON](codec-performance-13a.json).

## Profiles, preservation and limits

All 10 PPM cases have separate instrumented profiles with verified extraction
trees. Setup, block maintenance, literal/match/history and promotion work are
recorded separately. Sampled/inclusive spans overlap and add overhead; they are
not percentages of ordinary runtime. Timings never overlap builds, validation,
profiles or another measurement in this session.

Only three pre-existing Rust files changed: the UHA03 dispatch, engine dispatch,
and early-corpus tests. The 16 new PPM modules preserve the previous codec work.
Both C binaries, Cargo dependencies/build profiles and GitHub Actions files are
unchanged. No commit, push, PR or workflow dispatch was performed.

Task 13 is complete within the available corpus. UHA03 methods 78/79 still lack
independent valid original fixtures; method 80 and SFX have derived checks.
This is not proof of every historical archive or every malformed stream, and no
legacy encoder was added. **Task 14 — build tuning experiments — is next.**
