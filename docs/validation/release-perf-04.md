# Task 4 — many-file STORE extraction

Date: 2026-12-01. Native Apple M3 Max, macOS 27.2.1; Rust 1.98.1 / LLVM 22.1.8.
Ordinary release settings: thin LTO, one codegen unit, no native CPU flags or PGO.

**Rejected:** the candidate improves many-file extraction, but the required
large-file comparison against campaign-start Rust remains adverse after a fixed
follow-up. All four production files were restored exactly to the preceding
accepted commit. Only strengthened filesystem/CLI tests and evidence are retained.
The accepted executable remains task 3's `b2fa1e…`, not this candidate.

Flat 1,024-file STORE candidate elapsed improves 1.54% / 10.50% in screen /
confirmation versus preceding Rust; nested-directory extraction improves
16.45% / 17.96%. These gains do not override the control requirement.

[Structured evidence](release-perf-04.json) contains all raw samples, command/log
identities, source and executable hashes, profiles, diagnostics and reproduction
scripts. Original failures are retained separately from successful timings.

## One mechanism

The rejected candidate applied DOS timestamps and the read-only attribute through
the existing owned temporary-file descriptor, before fallible close and atomic
publication. Previously it reopened the published path, traversed the parent again,
and opened the destination twice to restore those attributes. No format or codec
changes are involved. The full metadata-trailer path is unchanged; Windows uses
a wrapper that preserves its prior write-then-restore sequence.

The required parent/destination checks, no-follow/exclusive temporary creation,
write/flush and close-error handling, atomic publication and final identity/collision
bookkeeping remain. Metadata errors retain their previous best-effort legacy policy.
No direct overwrite, directory-handle cache, unsafe code or dependency was added.
The candidate kept the separate creation writer and the previous task's optional-metadata gain.

## Tests and independent expectations

A new owned-inode test first failed because the DOS timestamp was not applied; it
passes with the finalizer, including after renaming the owned file and replacing
its old pathname with a symlink to an outside sentinel. The CLI test checks nested
legacy extraction, exact access/modification times, read-only mode, repeated
replacement of hardlink/symlink destinations, fresh inodes and no temporary leftovers.
The failed-source cleanup, name-collision and parent-replacement/race tests were
extended to populated shared parents. Existing root-replacement coverage remains.

Candidate focused native tests passed: 7 engine unit, 5 filesystem, 3 POSIX metadata and
11 CLI metadata tests (26 total). Ordinary release CLI/dev-tool build passed. After restoring production,
all 25 retained-state tests passed (6 engine unit, 5 filesystem, 3 POSIX metadata,
11 CLI metadata); the candidate-only helper/unit test remains in its saved patch
and source tar. The two strengthened integration-test files remain in the commit.
The preflight covers 16 frozen extraction cases with 49 binary combinations,
each tested and extracted (98 child operations), plus 12 creation/test/extraction
operations. Every extracted byte, path and mode/mtime is checked against pinned
expectations; existing destinations must have new inodes. Full metadata extraction
also requires the CLI's exact restoration readback to return success.
All eight codecs are represented. No newly created candidate archive serves as
its own sole expectation: extraction archives and contents are independently pinned,
and creation output is checked against normalized frozen-C bytes.

The first integration compile failure (an archive-creation caller still required
`write_legacy`) and a test integer-type mismatch are preserved. Both were corrected
before the successful tests/build; no failed build supplied a timing executable.
Linux/Windows native tests were not run. The pre-existing task-3 test-fixture
`acl_init` declaration warning remains; task 4 introduces no additional such fixture.

## Diagnostic profile

The isolated baseline Rust stage probe measures nested spans, not additive CPU
shares. Its median whole CLI span is 214.576 ms. Legacy metadata restoration takes
45.999 ms, including 31.371 ms opening the existing destination. Temporary creation
is 54.026 ms, publication 61.477 ms, write/flush 8.203 ms, final identity 20.067 ms,
close 14.460 ms, destination check 1.103 ms and parent traversal 0.722 ms.
Removing the whole metadata stage was never the proposal: timestamp restoration
still has to happen. These instrumented spans are separate from the ordinary
whole-process measurements below.

| Observed native API calls per 1,024-file legacy extraction | Previous Rust | Candidate |
| --- | ---: | ---: |
| openat | 6144 | 4096 |
| fstat | 3077 | 1029 |
| close | 7172 | 4100 |
| write | 1024 | 1024 |
| renameat | 1024 | 1024 |

Three candidate legacy profiles reproduce the count reduction. Full metadata-on
openat/fstat counts remain 9216/7171. The interposer observes API calls crossing its
hooks; libc internal operations may bypass them, and nested timings are not additive.
Newer C records 11267 stat calls and uses 1025 fopen/fclose calls; it does **not**
simply perform fewer calls of every kind. Its write helper writes directly to the
destination, without Rust's per-file temporary publication sequence.

## Access-time diagnostic and measurement restart

The unmodified diagnostic baseline, candidate diagnostic and ordinary prior-accepted
binary each produced intermittent full-metadata access-time readback warnings in
the original output location. The first ordinary screen stopped on its first
measured baseline child (exit 2, five access-time differences), after two successful
warmups. This failed series and its exact original helper/pins are preserved under
`aborted-original-output/`; none of its samples enter the tables below.

A fixed location experiment used only the prior accepted executable and the same
1,024-file metadata-on archive, alternating location order for four repetitions.
The original location passed 3/4, a `.noindex` location passed 4/4 and `/private/tmp`
passed 4/4; all twelve content trees were correct. The full benchmark was therefore
restarted from zero with a common `output.noindex` destination for every binary.
No validation was weakened and no metadata-on case was dropped. All 1,440 children
in the restarted screen and confirmation returned success. This supports a
location-sensitive interference hypothesis, but does not identify its cause or
establish that the original access-time issue is fixed. All warnings remain visible.

## Measurement contract and identities

Base commit: `46c20d93d576ce375faf2546a925e2ea8b0229d7`.

| Executable | SHA-256 |
| --- | --- |
| New campaign start | `7f3ec5e83fe833ff2bbbe1900e0aee0d25145505b5db927185e7782347999a42` |
| Previous accepted Rust | `b2fa1e6391cc8cf7ddd59be1d702d9059257762ba24024b6e7015e1d8ce67ef5` |
| Candidate | `af261ca572163c6c95bdd253dc182c5ebc8b6ffffc1e8d2a21472026b92a2c1b` |

Frozen C remains `4170fe74aac125a89a0fbc55846a04c774248175`; newer C remains
`dde87c26501855069580ea44359b00519f9e4eaf`. All 134 pinned newer-C source files
were rehashed before this task; its snapshot is not itself a Git checkout.

The target is 1,024 regular files of 4,096 bytes each (4 MiB); the large control
is one 128 MiB file. Archive/output byte counts are pinned per case in JSON.

Each of 40 comparisons has one excluded warmup pair and eight alternating measured
pairs. The independent confirmation reverses job order and initial side order.
The two complete series contain 1,280 measured samples plus 160 excluded warmups.
No measured child was discarded. Whole CLI wall, user/system/total CPU and peak RSS
are recorded with wait4. Output cleanup, prefill and tree/metadata validation happen
outside the timer. Caches are warm; there is no fsync, cache flush or CPU affinity.
Builds, tests, profiles and other timing jobs never overlap a measured child.

Negative changes below mean less time. A is the named reference; B is the candidate,
except C comparisons (A = newer C, B = named Rust) and identical-binary controls.
Full ranges, pairs, archive/output sizes and commands are in JSON.

## Extraction against the preceding accepted Rust

| Workload | Screen elapsed / CPU | Confirmation elapsed / CPU | Confirmation elapsed A → B (ms) | Peak RSS A / B (MiB) |
| --- | ---: | ---: | ---: | ---: |
| store/m0-many-on | -0.27% / +0.36% | +1.06% / +0.30% | 355.594 → 359.375 | 11.094 / 11.125 |
| store/m0-many | -1.54% / -2.78% | -10.50% / -9.85% | 215.729 → 193.088 | 10.305 / 10.305 |
| standard/m0 | -1.61% / -0.82% | -3.34% / -3.40% | 13.619 → 13.164 | 18.008 / 18.000 |
| store/m0-large | +5.69% / +0.06% | -0.99% / -0.81% | 84.696 → 83.861 | 133.977 / 133.969 |
| store/empty | +0.21% / +0.55% | +1.71% / -0.57% | 4.339 → 4.413 | 5.953 / 5.938 |
| store/tiny | -1.98% / +0.48% | -2.19% / -0.49% | 4.633 → 4.532 | 5.953 / 5.938 |
| many/mr | -9.40% / -9.69% | -9.21% / -9.38% | 218.506 → 198.373 | 14.391 / 14.375 |
| many/mw | -9.21% / -9.75% | -10.30% / -9.90% | 255.965 → 229.596 | 11.891 / 11.898 |
| many/mz | -9.26% / -9.36% | -8.15% / -7.70% | 252.529 → 231.958 | 14.688 / 14.672 |
| many/mx | -4.73% / -5.32% | -5.62% / -5.61% | 401.923 → 379.323 | 31.914 / 31.898 |
| many/m1 | -11.73% / -11.49% | -9.26% / -10.61% | 241.808 → 219.420 | 14.828 / 14.836 |
| many/m2 | -8.72% / -8.63% | -9.90% / -10.08% | 235.892 → 212.544 | 14.836 / 14.812 |
| many/m3 | -6.85% / -7.14% | -9.59% / -9.79% | 237.231 → 214.470 | 14.805 / 14.797 |
| store/nested | -16.45% / -16.62% | -17.96% / -18.11% | 285.710 → 234.392 | 10.391 / 10.375 |
| store/nested-existing | -15.52% / -15.49% | -15.40% / -15.37% | 355.728 → 300.935 | 10.406 / 10.359 |
| store/m0-many-existing | -2.50% / -2.75% | -3.97% / -5.09% | 272.695 → 261.881 | 10.344 / 10.312 |

## Extraction against this campaign's start

| Workload | Screen elapsed / CPU | Confirmation elapsed / CPU | Confirmation elapsed A → B (ms) | Peak RSS A / B (MiB) |
| --- | ---: | ---: | ---: | ---: |
| store/m0-many-on | -4.59% / -3.57% | -0.57% / -0.72% | 354.991 → 352.955 | 11.188 / 11.109 |
| store/m0-many | -5.95% / -8.97% | -11.99% / -12.24% | 217.122 → 191.093 | 10.344 / 10.297 |
| standard/m0 | +4.19% / -2.31% | -1.62% / -1.91% | 13.116 → 12.903 | 18.016 / 18.000 |
| store/m0-large | +4.17% / +2.39% | +4.01% / +1.77% | 81.755 → 85.032 | 133.984 / 133.969 |
| store/empty | -3.37% / -0.35% | +4.40% / +3.84% | 4.457 → 4.653 | 5.953 / 5.938 |
| store/tiny | -2.60% / -3.15% | -4.51% / -6.12% | 4.537 → 4.333 | 5.953 / 5.938 |
| many/mr | -12.09% / -10.59% | -9.59% / -8.83% | 219.080 → 198.081 | 14.359 / 14.352 |
| many/mw | -9.65% / -8.96% | -7.92% / -8.03% | 252.020 → 232.048 | 11.914 / 11.883 |
| many/mz | -8.72% / -8.61% | -7.17% / -7.95% | 253.914 → 235.721 | 14.727 / 14.672 |
| many/mx | -5.63% / -5.38% | -3.94% / -4.37% | 401.997 → 386.154 | 31.945 / 31.922 |
| many/m1 | -9.51% / -9.84% | -9.22% / -8.60% | 238.726 → 216.712 | 14.828 / 14.797 |
| many/m2 | -8.40% / -8.83% | -11.04% / -10.09% | 237.116 → 210.934 | 14.844 / 14.781 |
| many/m3 | -10.30% / -10.89% | -7.44% / -8.08% | 234.939 → 217.448 | 14.812 / 14.805 |
| store/nested | -16.86% / -16.97% | -17.23% / -17.50% | 287.139 → 237.662 | 10.422 / 10.367 |
| store/nested-existing | -11.33% / -11.50% | -14.19% / -14.50% | 354.935 → 304.582 | 10.430 / 10.336 |
| store/m0-many-existing | -5.85% / -5.97% | -11.10% / -11.03% | 285.594 → 253.881 | 10.383 / 10.391 |

## Identical-binary controls

Both sides use the exact same candidate path and command.

| Workload | Screen elapsed / CPU | Confirmation elapsed / CPU | Confirmation elapsed A → B (ms) | Peak RSS A / B (MiB) |
| --- | ---: | ---: | ---: | ---: |
| store/m0-many-on | -2.20% / -1.90% | +4.83% / +4.74% | 345.634 → 362.319 | 11.250 / 11.164 |
| store/m0-large | -3.76% / -0.65% | +1.51% / +2.17% | 86.749 → 88.060 | 133.969 / 133.969 |
| store/empty | +0.59% / +1.48% | +3.25% / -4.03% | 5.423 → 5.600 | 5.938 / 5.938 |
| store/tiny | -0.91% / +0.13% | +12.14% / +4.34% | 5.127 → 5.750 | 5.938 / 5.938 |

Mixed STORE elapsed initially rose versus campaign start but reversed in
confirmation; tiny elapsed improved in both series. Metadata-on elapsed signs
reverse versus previous Rust while its CPU differences are +0.36% / +0.30%; the
same-binary metadata-on changes are −2.20% / +4.83% elapsed. No metadata-on gain
or causal regression is established. The large-versus-start and empty-versus-prior
observations warranted the fixed follow-up below rather than acceptance as noise.

## Fixed adverse-control follow-up and rejection

The complete screen and confirmation are retained unchanged. Before further runs,
we fixed two more series, each with one excluded warmup and eight measured pairs
for all three Rust pairings plus all three identical-binary controls, for large
and empty STORE. The second series reverses comparison and initial side order.
All 432 follow-up children passed; including the primary series, this is **1,664
measured samples and 208 excluded warmups**. There is no favorable-result stopping
rule. The follow-up has its own script/manifest/log pins and per-child checkpoints.

| Series | Case / comparison | Elapsed change | CPU change |
| --- | --- | ---: | ---: |
| 1 | store/m0-large / candidate-start | +1.43% | +1.00% |
| 1 | store/m0-large / previous-start | -5.86% | -3.03% |
| 1 | store/m0-large / candidate-previous | -4.77% | -2.77% |
| 1 | store/m0-large / start-null | -1.80% | -0.72% |
| 1 | store/m0-large / previous-null | -2.15% | -0.30% |
| 1 | store/m0-large / candidate-null | -2.08% | +0.02% |
| 1 | store/empty / candidate-start | -3.21% | -4.72% |
| 1 | store/empty / previous-start | -1.89% | -3.48% |
| 1 | store/empty / candidate-previous | +0.61% | +7.46% |
| 1 | store/empty / start-null | -0.76% | +2.26% |
| 1 | store/empty / previous-null | +1.05% | +0.18% |
| 1 | store/empty / candidate-null | -2.08% | -0.31% |
| 2 | store/empty / candidate-null | -0.20% | -2.12% |
| 2 | store/empty / previous-null | -4.40% | -7.78% |
| 2 | store/empty / start-null | -1.50% | -2.34% |
| 2 | store/empty / candidate-previous | -4.45% | -5.18% |
| 2 | store/empty / previous-start | -4.28% | -3.46% |
| 2 | store/empty / candidate-start | +4.02% | +3.57% |
| 2 | store/m0-large / candidate-null | -0.47% | +0.10% |
| 2 | store/m0-large / previous-null | -2.88% | -0.56% |
| 2 | store/m0-large / start-null | -1.46% | -0.67% |
| 2 | store/m0-large / candidate-previous | -1.28% | -0.29% |
| 2 | store/m0-large / previous-start | -0.21% | -0.30% |
| 2 | store/m0-large / candidate-start | +3.76% | +1.36% |

Large versus campaign start remains adverse: primary elapsed +4.17% / +4.01%,
CPU +2.39% / +1.77%; follow-up elapsed +1.43% / +3.76%, CPU +1.00% / +1.36%.
Against preceding Rust, candidate large-file performance improves in both follow-up
series. Prior/start comparisons and same-binary shifts show that the pairings do
not support a simple causal attribution to the finalizer. That is an unresolved
adverse result, not proof that this source change caused the whole difference and
not proof of noise. The both-baselines/control gate is unmet, so the candidate is
rejected. Empty-versus-prior elapsed changes from +0.61% to −4.45% in follow-up;
that initial adverse direction does not persist.

No gain is claimed for the committed production state. A future reconsideration
must first isolate the large-file result; neither the retained report nor the
candidate-only syscall reduction authorizes accepting the implementation.

## Creation control

These rows check that this extraction-only mechanism preserves task 3's gain.

Against the preceding accepted Rust:

| Workload | Screen elapsed / CPU | Confirmation elapsed / CPU | Confirmation elapsed A → B (ms) | Peak RSS A / B (MiB) |
| --- | ---: | ---: | ---: | ---: |
| store/m0-many | -1.33% / -1.02% | -2.16% / -2.76% | 52.711 → 51.572 | 15.023 / 15.016 |

Against campaign-start Rust:

| Workload | Screen elapsed / CPU | Confirmation elapsed / CPU | Confirmation elapsed A → B (ms) | Peak RSS A / B (MiB) |
| --- | ---: | ---: | ---: | ---: |
| store/m0-many | -29.81% / -30.85% | -33.31% / -34.29% | 73.447 → 48.978 | 15.398 / 15.000 |

## Fresh newer-C comparison

Previous accepted Rust:

| Workload | Screen elapsed / CPU | Confirmation elapsed / CPU | Confirmation elapsed A → B (ms) | Peak RSS A / B (MiB) |
| --- | ---: | ---: | ---: | ---: |
| store/m0-many | +59.14% / +60.13% | +68.79% / +69.36% | 134.187 → 226.501 | 13.656 / 10.391 |

Candidate Rust:

| Workload | Screen elapsed / CPU | Confirmation elapsed / CPU | Confirmation elapsed A → B (ms) | Peak RSS A / B (MiB) |
| --- | ---: | ---: | ---: | ---: |
| store/m0-many | +39.79% / +40.58% | +58.38% / +55.96% | 124.347 → 196.942 | 13.641 / 10.367 |

These fresh comparisons use the exact same metadata-off archive. Historical +94.4%
extraction overhead is a separate session and must not be subtracted from today's
numbers to estimate this change. Metadata-on has extra behavior absent from C.

## Why STORE differs, and what remains

The pinned newer-C project describes itself as a standalone C99 reimplementation
of UHARC 0.6b. Its STORE decoder (`src/decode.c:29`) only bounds-checks and copies
bytes with memcpy. It is not a new compression algorithm. Rust's modern STORE
container path already borrows the validated decrypted payload; see
`store_members_borrow_the_validated_decrypted_archive_payload` in container.rs.

For this many-small-file workload, filesystem orchestration is a measured major
cost. C's `src/uharc.c:188` uses fopen("wb"), fwrite and fclose on the destination;
its extraction loop at line 1274 writes before checking that member's CRC. Rust
validates all CRCs before filesystem writes, anchors operations to an owned root,
checks paths and collisions, writes a fresh temporary inode, checks close failures,
then atomically publishes and checks its identity. This comparison is of different
work and guarantees, not a controlled experiment showing a language penalty.
The observed C function does not establish every security property of that project.

Task 3 removed optional metadata capture when disabled. The rejected task-4 candidate targeted a redundant
post-publication reopen while retaining the owned-file guarantees. Future STORE
work should separately measure source-handle reuse during creation, remaining
redundant metadata/identity operations, and allocations/copies/checksum passes on
large files. Preserve source-change and destination-race checks in any such design.
Parent caching is not automatically the next win: flat-workload traversal was only
0.722 ms here, and caching introduces replacement/race concerns. SIMD or rewriting
STORE in C would not remove per-file creation/publication costs. Direct truncation
would trade away atomic replacement and is outside this plan.

## Scope and resumption

The four production files match the base exactly; only the two integration-test
files differ among the 239 pinned sources. `decision.json` records that state and
the prior accepted executable for task 5. Candidate sources, implementation and
unit test remain in `candidate-source.tar` and `candidate.patch`.

Raw artifacts, source snapshots, immutable executables, logs and child checkpoints
remain in `build/release-perf-04/`. Reproduce the evidence audit with:

```sh
python3 build/release-perf-04/verify.py
```

The completed timing drivers reuse verified samples; do not rerun to select a more
favorable outcome. Preflight's original helper is preserved in the aborted-series
directory; ordinary timing pins the replacement output-location helper separately.
Full 731 modern parity cases and 219 original legacy archives remain task 9;
19 modern direction exclusions, 12 UHA02 path failures and deferred original
UHA03 method-78/79 coverage are unchanged. The historical Dickens observation and
the original-location access-time issue remain unresolved observations.

GitHub Actions remains disabled. This task does not push, update the installed
v0.1.0 release/Homebrew binary or start task 5.
