# Task 3 — many-file STORE creation

Date: 2026-12-01. Native Apple M3 Max, macOS 27.2.1, Rust 1.98.1 / LLVM 22.1.8.
Ordinary release: thin LTO, one codegen unit; no native CPU flags, PGO or dispatch.

**Retained:** skip optional POSIX metadata collection when `--metadata=off`.
On 1,024 files / 4 MiB, STORE creation uses **28.82% / 28.79% less elapsed time**
and **29.74% / 29.68% less CPU** in screen / independent confirmation.
The confirmation is **63.262 → 45.047 ms elapsed**, **61.087 → 42.959 ms CPU**.
Metadata remains enabled by default; its capture behavior is preserved.

[Structured evidence](release-perf-03.json) includes every benchmark sample,
preflight, profile, source/binary identity, command/log hash and reproduction script.
Original adverse observations and the bounded follow-up are retained in full.

## Mechanism and source safety

The prior creation path called full `capture` even with metadata disabled, putting
optional diagnostics into an ignored report and discarding the attributes later.
The 1,024-file profile recorded **2,048 attribute-list calls, 2,048 attribute reads,
1,024 ACL reads and 1,024 ACL-to-text calls** in both metadata settings. The local
inputs carry the OS-managed `com.apple.provenance` attribute.

The private `fs::capture_for_create(..., preserve_metadata, ...)` now selects whether
to collect xattrs/ACLs and Linux optional flag/birth-time queries. Public `capture`
still collects everything. Creation passes its existing metadata option. Windows
continues to use full capture; this task makes no Windows performance claim.

The initial stat/type/identity/size/mtime record, no-follow/nonblocking open,
opened-file identity comparison, final source stat check and all `read_source`
validation remain. Source/destination alias checks, move revalidation, DOS attributes,
ordering, progress, output publication, metadata encoding and core codecs are unchanged.
No handle reuse or stat removal was attempted. No unsafe code or dependency was added.

## Profile evidence

Each profile has three diagnostic invocations, separate from ordinary timings.
The isolated Rust probe measures complete public capture and source reads over the
same 1,024 files. Its two warm runs spend **32.86–33.84 ms capturing** and
**12.14–12.79 ms reading sources**. The first invocation is retained too.

| Boundary | Prior Rust calls | Candidate off calls | Candidate on calls | Prior Rust median diagnostic span (ms) | Newer C calls |
| --- | ---: | ---: | ---: | ---: | ---: |
| open | 2051 | 2051 | 2051 | 18.710 | 2 |
| openat | 3 | 3 | 3 | 0.108 | 0 |
| stat | 3072 | 3072 | 3072 | 2.517 | 2049 |
| lstat | 3074 | 3074 | 3074 | 3.460 | 0 |
| fstat | 4102 | 4102 | 4102 | 1.431 | 2056 |
| read | 2048 | 2048 | 2048 | 1.727 | 0 |
| flistxattr | 2048 | 0 | 2048 | 2.436 | 0 |
| fgetxattr | 2048 | 0 | 2048 | 14.216 | 0 |
| acl_get_fd_np | 1024 | 0 | 1024 | 0.843 | 0 |
| acl_to_text | 1024 | 0 | 1024 | 0.145 | 0 |
| fopen | 0 | 0 | 0 | 0.000 | 1025 |
| fread | 0 | 0 | 0 | 0.000 | 1024 |

Interposition adds overhead; libc spans can nest and are not additive CPU shares.
C uses stdio (`fopen`/`fread`), so its low-level `open`/`read` counters do not describe
all internal work. C also lacks Rust's full metadata preservation and several owned
source checks. The profile motivates eliminating unused metadata only. Candidate
profiles confirm all optional calls disappear when off and stay present when on;
required open/stat/read counts remain unchanged.

## Correctness

A new independent source-state test failed against an unchanged full-capture stub,
then passed after the implementation. It verifies omitted optional attributes while
retaining identity/mtime, normal reads, same-size modification detection, same-size/
mtime inode replacement detection, symlink substitution rejection and FIFO rejection.
A new CLI test checks exact normalized metadata-off bytes before/after adding an xattr,
and rejects both direct output-as-input and hardlink aliases in both metadata modes.

Passed: **6 engine unit tests, 5 filesystem tests, 3 native metadata tests and
10 CLI metadata tests**. Existing native tests restore binary/empty xattrs, resource
forks, ACLs, modes/times, symlinks and hardlinks, including default metadata behavior
through all codecs. The ordinary release CLI/dev-tool build passed.

**39 preflight combinations / 117 child operations** passed creation, test and
complete-tree extraction across 13 workloads. All metadata-off Rust output matches
independent frozen-C normalized bytes. Metadata-on's legacy body matches after
clearing its metadata-present bit; its trailer is tested and extracted, and native
mode/mtime/owner restoration is checked. Every metadata-on timing archive also gets
an untimed integrity test. No checksum test overlaps a timed child.

C's many-file output has the same 4,199,535-byte size but its historically different
normalized bytes. Its own integrity check and Rust extraction match the full input
tree. It is valid comparative evidence, not frozen-C byte parity.

Two initial profiler-helper assumptions were corrected and their artifacts retained:
metadata-on sets header bit 0x08; newer C's normalized hash differs from frozen C.
Neither was a candidate correctness failure, and neither affected benchmark samples.

## Pinned executables and method

Source base is `9d2572c379a0ad6875a41e157f0316c0bbcfa874`. Initial sources are saved in
`source.tar`; implementation manifests and the exact candidate patch are preserved
before benchmark timings. The new campaign start and preceding accepted Rust are
both the same baseline executable in this task. Future tasks must keep that campaign
start distinct from this task's newly accepted candidate.

| Executable | SHA-256 |
| --- | --- |
| baseline-rust | `7f3ec5e83fe833ff2bbbe1900e0aee0d25145505b5db927185e7782347999a42` |
| frozen-c | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |
| newer-c | `ae4c54e3f04b8c5a610f2d2fb9adf17ef0383d2bf6178f5887a653a67ca063df` |
| candidate-rust | `b2fa1e6391cc8cf7ddd59be1d702d9059257762ba24024b6e7015e1d8ce67ef5` |

Frozen C remains `4170fe74aac125a89a0fbc55846a04c774248175`; newer C remains
`dde87c26501855069580ea44359b00519f9e4eaf`. Input hashes and historical recipes are
verified; copied originals retain timestamps. Empty/tiny cases and the seven codec
variants acquire independent frozen-C expectations before timings.

Every series has one excluded warmup pair and eight alternating measured pairs.
Confirmation reverses comparison order and initial side order. Timings include CLI
startup, source reads, compression and archive publication. Cleanup and validation
are outside the timed child. `wait4` records elapsed, user/system/total CPU and RSS.
Caches are warm; no affinity, cache flush or fsync. Instrumentation variables are
removed. Builds, profiling, tests and other timings never overlap a timed child.

All **792 benchmark children** passed their pinned byte/size checks: **704 measured
samples plus 88 excluded warmups**, including the fixed tiny follow-up. There are
72 additional untimed metadata-trailer tests. No measured sample was discarded.
Negative changes mean less time. CPU/RSS ranges, sizes and every pair are in JSON.

## Archive measurements

| Workload | Screen elapsed / CPU change | Confirmation elapsed / CPU change | Confirmation elapsed baseline → candidate (ms) | Confirmation peak RSS baseline / candidate (MiB) |
| --- | ---: | ---: | ---: | ---: |
| store/m0-many | -28.82% / -29.74% | -28.79% / -29.68% | 63.262 → 45.047 | 15.391 / 14.984 |
| store/m0-many-on | -0.25% / -0.17% | -1.15% / -0.61% | 66.246 → 65.486 | 15.938 / 15.906 |
| standard/m0 | +10.59% / -2.21% | -1.06% / -2.24% | 12.861 → 12.724 | 30.109 / 30.078 |
| store/m0-large | +35.20% / +1.13% | -40.68% / -1.38% | 172.836 → 102.520 | 262.000 / 261.969 |
| store/empty | -2.50% / +0.39% | -2.18% / -2.72% | 4.053 → 3.965 | 5.953 / 5.930 |
| store/tiny | +0.74% / -0.94% | +0.69% / +1.80% | 4.135 → 4.164 | 5.953 / 5.953 |
| many/mr | -29.43% / -30.93% | -29.27% / -30.16% | 63.641 → 45.015 | 19.406 / 19.008 |
| many/mw | -14.67% / -15.06% | -13.71% / -13.91% | 136.110 → 117.452 | 17.023 / 16.609 |
| many/mz | -20.43% / -20.77% | -19.41% / -19.90% | 93.296 → 75.187 | 19.859 / 19.477 |
| many/mx | -6.89% / -6.93% | -6.03% / -6.08% | 312.304 → 293.486 | 41.148 / 40.750 |
| many/m1 | -7.80% / -7.82% | -6.13% / -6.39% | 319.589 → 300.008 | 56.109 / 55.719 |
| many/m2 | -4.29% / -4.34% | -4.25% / -4.24% | 500.501 → 479.238 | 56.102 / 55.719 |
| many/m3 | -2.13% / -2.15% | -2.76% / -2.71% | 715.260 → 695.486 | 52.078 / 51.703 |

The many-file gains repeat for all eight codecs. Metadata-on has no established
regression. Mixed STORE's initial elapsed increase reverses while CPU improves in
both series. Large STORE elapsed changes from +35.20% to −40.68%, while its identical-
binary control changes from −43.77% to +2.15%. Its CPU signs also reverse. These
observations do not establish an implementation regression or a large-file gain;
the original adverse screen remains visible rather than being averaged away.

## Same-binary controls and tiny follow-up

A/B in these rows are the exact same candidate executable path and command.

| Workload | Screen elapsed / CPU change | Confirmation elapsed / CPU change | Confirmation elapsed baseline → candidate (ms) | Confirmation peak RSS baseline / candidate (MiB) |
| --- | ---: | ---: | ---: | ---: |
| store/m0-many-on | -3.36% / -3.11% | +0.61% / +0.18% | 65.248 → 65.647 | 15.922 / 15.922 |
| store/m0-large | -43.77% / -2.95% | +2.15% / -0.08% | 100.448 → 102.605 | 261.984 / 261.977 |
| store/empty | +0.27% / -1.98% | -1.69% / -1.39% | 3.538 → 3.478 | 5.922 / 5.922 |
| store/tiny | -3.25% / -2.95% | -0.36% / +4.14% | 3.629 → 3.616 | 5.953 / 5.953 |

Tiny-file elapsed initially increases by +0.74% / +0.69% (about 28–29 microseconds),
with CPU −0.94% / +1.80%. A fixed, predeclared two-series follow-up adds both baseline/
baseline and candidate/candidate controls. All original samples remain; there was no
repeat-until-favorable stopping rule.

| Follow-up series / comparison | Elapsed change | CPU change |
| --- | ---: | ---: |
| 1 / candidate | +1.57% | -1.86% |
| 1 / baseline-null | +2.40% | +0.65% |
| 1 / candidate-null | +3.58% | +3.03% |
| 2 / candidate-null | +1.21% | +1.14% |
| 2 / baseline-null | -0.74% | -0.79% |
| 2 / candidate | -1.86% | -1.31% |

The follow-up candidate elapsed direction changes and CPU decreases in both runs.
Identical-binary shifts are comparable to or larger than these small observations.
No consistent implementation regression is established. No tiny-file speed gain or
proof of noise is claimed. Acceptance rests on repeated many-file gains and the
absence of an established repeatable control regression, not a cross-case average.

## Remaining gap against newer C

These are fresh paired comparisons on metadata-off many-file STORE; positive means
Rust takes more time. Metadata-on has extra behavior C does not implement.

| Series / Rust executable | C → Rust elapsed (ms) | Elapsed overhead | CPU overhead |
| --- | ---: | ---: | ---: |
| screen / baseline-rust | 24.613 → 67.332 | +173.57% | +192.85% |
| screen / candidate-rust | 24.787 → 48.487 | +95.62% | +105.15% |
| confirmation / baseline-rust | 22.397 → 63.569 | +183.83% | +202.55% |
| confirmation / candidate-rust | 22.075 → 43.855 | +98.66% | +107.67% |

The candidate still takes approximately twice as long as newer C here. The fresh
baseline gap differs from the historical +340.1%; do not compare absolute timings
across those sessions or attribute the whole historical gap to this mechanism.
This task retains source validation costs; later mechanisms require separate evidence.

## Scope and resumption

Task 3 accepts only this optional-metadata mechanism. Task 2's unexplained historical
Dickens observation remains open evidence; this task does not resolve it. Existing
C compatibility exclusions and deferred original method-78/79 fixtures are unchanged.
Full 731-case/219-original acceptance remains task 9. Linux/Windows native validation
was not run here; performance results apply only to this Mac.

All raw work is in `build/release-perf-03/`, with `RESUME.md`, source snapshots,
preflight/log files and per-child atomic timing checkpoints. Candidate SHA and source
hashes in `candidate.json` define the next task's preceding accepted executable;
task 2's `current-rust` remains the new campaign start. Do not overwrite either.

```sh
python3 build/release-perf-03/verify.py
```

The completed timing drivers reuse saved samples; do not run them again to select a
more favorable result. Drivers and diagnostic sources are embedded in the JSON for
restoration. Exact binary/input sources and hashes are pinned there. Preserve all
checkpoints. GitHub Actions stays disabled. No push, release update or task 4 is
automatic; the installed v0.1.0 binary is unchanged.
