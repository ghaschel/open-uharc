# Rust-native redesign acceptance

Date: 2026-11-21. Status: all 27 redesign tasks complete within the macOS ARM64 acceptance scope.
Performance regressions and deferred native-platform validation remain explicit below.

This report concerns the existing `rust/migration` worktree, based on
`7248be551b1bd9eff31788d1095fde9778de513b`, including its uncommitted redesign.
The root `main` checkout remains the historical C project. No Git metadata was
modified. This is the ownership and tooling redesign, following the earlier
functional Rust translation.

The production codecs, archive handling, CLI, tests, fixture/parity tools,
benchmark runner and package assembly are Rust. The portable core forbids unsafe
code. Per-operation state replaces internal C APIs, codec globals and manual C
allocation. Independent sequential, nested and concurrent jobs have explicit
coverage. Archive widths, coding semantics and compression ratios are unchanged.

## Verification

| Gate | Observed result |
| --- | --- |
| Clean stable release build | Passed in a new `build/rust-native-final` target directory |
| Workspace debug, release and AddressSanitizer | 166 tests passed in each configuration: full 165-test workspace, then the added original-0.4 corpus test in all three configurations |
| Frozen release archive replay | 731/731 normalized comparisons; 1,462 integrity/extraction checks; candidate and oracle unchanged |
| Frozen debug archive replay | 66/66 selected cases, including full Mozilla and solid PPM witnesses; candidate and oracle unchanged |
| Original executable, full-path interoperability | 16/16 cases and 64 decoding directions; platform name differences remain visible; this does **not** claim normalized archive equality |
| Complete original UHARC 0.4 corpus | All 103 archives pass integrity and extraction against independently recorded file names/hashes in debug, release and ASan |
| Formatting and strict workspace Clippy | Passed |
| Cross-target all-targets compilation | Windows x86_64 MSVC, Linux x86_64/ARM64 and macOS x86_64 passed |
| Packaging | Deterministic contents, formats, modes and hashes checked; real macOS unpacked executable passes self-tests |
| Retirement and dependency audit | Independently verified checkpoints and frozen reference; no active project C implementation or native C/C++ dependency implementation |

The two ignored developer-tool child fixtures are exercised by their parent
tests. Finite fixture coverage does not establish correctness for every input.
Native Windows/Linux/Intel-macOS execution and Windows/Linux installation remain
deferred. The updated native CI matrix has not been run during this session.
Cross compilation and synthetic package-container tests are not native runtime
evidence.

The final normal release executable is 1,312,464 bytes, SHA-256
`e6c3f1e85a694394ad7889cf408027878f309cd6d3aa165918493510ad179714`.
Host: macOS 27.2.1 ARM64, Homebrew Rust/Cargo 1.98.1, LLVM 22.1.8.
The [JSON evidence](rust-native-redesign.json) publishes source, fixture, binary, dependency and evidence
identities. Raw logs and reports remain under `build/parity/rust-native-27/`.

## Sanitizer scope and startup correction

ASan exposed padding of the immutable function pointer in the operating system's
pre-main initializer table used to preserve inherited SIGPIPE behavior. The
padded table could not be linked/loaded. An isolated reproduction failed with
the padded slot and passed when only that immutable slot disabled ASan global
redzones. The final code applies this narrow annotation only under the explicit
sanitizer configuration. The called function, atomics and remaining application
code stay instrumented. Ordinary stable builds need no nightly feature, and
the normal release executable is byte-identical before and after this change.

The full test suite passed with the matching external LLVM 22 ASan runtime.
Darwin leak detection was disabled; system libraries and Rust's standard library
were not rebuilt with ASan. Rust UBSan coverage is not claimed. See the exact
reproduction command in [development.md](../development.md).

Earlier failed sanitizer/linker attempts are retained but are not passing
evidence. The first debug replay was interrupted after rebuilding changed its
debug identity; the accepted 66-case run restarted from an isolated executable.
The first original-0.4 corpus test used the wrong password for three archives;
the manifest was corrected from the original recorded commands, without changing
expected content. All accepted reports use the corrected runs.

## Performance

Both nine-workload matrices completed. All 252 archive creations matched after
the established creation-time/header-checksum normalization, and all 252
extractions reproduced the exact input file/directory trees. This includes the
excluded warm-ups. Compressed sizes are identical to both baselines.

Each comparison uses the exact Task 1 pinned binary, six measured alternating
repetitions per executable and operation, one excluded warm-up, and per-child
wall time, CPU time and peak RSS. Verification occurs outside timing. Eight
workloads use twelve 1-MiB Silesia prefixes; the ninth uses the full
51,220,480-byte Mozilla file with `-m3 -md32768 -b32768`. No builds or test suites
overlap timing. Results use a warm OS cache, with no fsync, CPU affinity or
control over unrelated host activity. These are local workload observations;
small differences are provisional. Negative time changes mean faster.

### Frozen C versus final Rust

| Workload | C compress s | Final compress s | Change | C extract s | Final extract s | Change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `m0` | 0.0122 | 0.0135 | +10.6% | 0.0111 | 0.0123 | +11.0% |
| `mr` | 0.0354 | 0.0351 | -0.7% | 0.0176 | 0.0245 | +39.0% |
| `mw` | 0.3051 | 0.3193 | +4.7% | 0.1186 | 0.1202 | +1.3% |
| `mz` | 0.4570 | 0.5335 | +16.7% | 0.4774 | 0.4857 | +1.7% |
| `mx` | 4.8240 | 2.8366 | -41.2% | 2.0564 | 2.3332 | +13.5% |
| `m1` | 1.9352 | 1.7603 | -9.0% | 0.3846 | 0.3508 | -8.8% |
| `m2` | 2.2871 | 2.1853 | -4.5% | 0.3856 | 0.3501 | -9.2% |
| `m3` | 2.5694 | 2.7323 | +6.3% | 0.3845 | 0.3485 | -9.4% |
| `m3-32m-mozilla` | 15.4208 | 15.8279 | +2.6% | 1.2886 | 1.1524 | -10.6% |

### Starting Rust versus final Rust

| Workload | Starting compress s | Final compress s | Change | Starting extract s | Final extract s | Change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `m0` | 0.0123 | 0.0135 | +9.4% | 0.0112 | 0.0125 | +11.4% |
| `mr` | 0.0602 | 0.0363 | -39.7% | 0.0368 | 0.0252 | -31.5% |
| `mw` | 0.3081 | 0.3256 | +5.7% | 0.1260 | 0.1239 | -1.7% |
| `mz` | 0.4691 | 0.5376 | +14.6% | 0.4807 | 0.4922 | +2.4% |
| `mx` | 5.1767 | 2.8411 | -45.1% | 2.1684 | 2.3551 | +8.6% |
| `m1` | 1.9383 | 1.7708 | -8.6% | 0.3649 | 0.3515 | -3.7% |
| `m2` | 2.2845 | 2.1841 | -4.4% | 0.3654 | 0.3449 | -5.6% |
| `m3` | 2.6021 | 2.5955 | -0.3% | 0.3646 | 0.3457 | -5.2% |
| `m3-32m-mozilla` | 15.6704 | 15.8486 | +1.1% | 1.2308 | 1.1493 | -6.6% |

The two final-build columns come from separate paired runs; they should not be
averaged into a single supposedly controlled three-way measurement. Full CPU,
wall-time, RSS and per-iteration samples are in the accompanying JSON.

### Memory and archive sizes

Median peak RSS in MiB. Final values below use the C comparison; the second
matrix retains its own samples in JSON.

| Workload | Archive bytes | C compress RSS | Starting compress RSS | Final compress RSS | C extract RSS | Starting extract RSS | Final extract RSS |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `m0` | 12,583,106 | 42.2 | 42.0 | 54.2 | 29.6 | 29.5 | 30.0 |
| `mr` | 11,989,041 | 53.0 | 52.9 | 41.6 | 29.0 | 28.9 | 29.5 |
| `mw` | 5,650,362 | 41.0 | 40.9 | 41.0 | 23.0 | 23.0 | 23.4 |
| `mz` | 4,559,392 | 45.0 | 45.1 | 45.5 | 26.0 | 26.0 | 26.4 |
| `mx` | 3,722,562 | 97.7 | 98.6 | 82.0 | 54.5 | 54.5 | 54.9 |
| `m1` | 4,164,105 | 139.2 | 139.1 | 132.9 | 25.7 | 25.8 | 26.1 |
| `m2` | 4,114,519 | 138.9 | 140.4 | 134.5 | 25.7 | 25.7 | 26.1 |
| `m3` | 4,089,113 | 127.1 | 126.9 | 120.8 | 25.6 | 25.7 | 26.1 |
| `m3-32m-mozilla` | 14,467,287 | 621.6 | 622.5 | 619.2 | 100.4 | 100.4 | 100.8 |

| Executable | File bytes |
| --- | ---: |
| Frozen C | 763,480 |
| Starting Rust | 1,118,752 |
| Final Rust | 1,312,464 |

### Regression investigation and limits

Performance is mixed. RLE improves substantially over starting Rust, while its
extraction remains slower than C. Earlier isolated decoder measurements already
showed the benefit of its direct single-byte path. PPM compression removes the
previous encoder's duplicate internal decode; this is a concrete source of
reduced work, not an inherent benefit of using Rust. ALZ results vary by level.

LZP compression and PPM extraction remain slower than starting Rust. CPU-time
medians agree with the wall-time direction, so these are not dismissed as merely
filesystem waiting. Store compression also has about 12 MiB additional peak RSS;
current solid-input and final-archive buffers coexist. Those copies are a visible
future memory optimization opportunity, not a demonstrated source of every
timing difference. No unverified algorithm or unchecked-access change was made
to hide a measured regression.

The focused diagnostic below runs integrity testing (`t`) on the same frozen
archives, removing extracted-file writes. It uses one excluded warm-up, six
rotating rounds across the three pinned binaries, and per-child CPU/RSS. The
table reports median CPU seconds, not an alternative compression benchmark.

| Mode | C integrity CPU s | Starting Rust CPU s | Final Rust CPU s | Final vs starting |
| --- | ---: | ---: | ---: | ---: |
| `m0` | 0.00679 | 0.00701 | 0.00721 | +2.9% |
| `mr` | 0.01356 | 0.03235 | 0.01960 | -39.4% |
| `mz` | 0.48243 | 0.47574 | 0.48626 | +2.2% |
| `mx` | 2.06404 | 2.16089 | 2.32476 | +7.6% |
| `m3` | 0.37941 | 0.36479 | 0.34030 | -6.7% |

These results locate the extraction cost within the read/decode/check path when
it persists without extracted-file writes. Exact hot-function attribution is
still unproven: macOS `sample` could not attach under the host restrictions.
Checked model transitions, bounds handling and changed model layouts are
candidates for further profiling, not established causes. The identical-binary
control in Task 25 agrees within 1% for PPM but shows noise on ~13-ms Store runs.
This closes the redesign's measurement requirement, while explicitly retaining
performance tuning as follow-up work; it does not certify zero regressions.

## Remaining boundaries and retired material

Eight production platform modules contain necessary unsafe OS bindings. These
cover filesystem handles, rooted access, metadata and process startup; they do
not expose an application C API. The Linux `libc` crate supplies Rust OS bindings,
not a compiled project C implementation. The developer tool separately isolates
process-group termination and per-child resource measurement. Its CPU/RSS
benchmark command currently supports macOS/Linux, matching the prior native
benchmark scope; Windows measurement is not implemented.

The resolved runtime/development graph contains 21 registry crates. Its five
Rust build scripts configure Rust code or target behavior. No dependency C/C++
or assembly source is compiled on the maintained targets. There is no workspace
`build.rs`. The host release executable links only the normal system library.

The [retirement inventory](rust-native-retirement.json) records 250 retired C,
Python, build and migration files, with every checkpoint member verified before
deletion. An earlier checkpoint retains 51 translated engine files. Frozen C
oracle binaries and their 741-file/731-case bundle are external validation inputs,
not build dependencies. Licenses, fixture provenance and historical reports are
preserved. Two Java Ghidra hooks and decompiler C exports remain research-only
because they are inputs to that host application, not product implementation.

Normal build/test/tool commands require Cargo, Rust and the platform linker/SDK.
Python, a C engine/compiler, Wibo and original UHARC executables are not maintained
build/test requirements. Optional original-executable comparisons still use the
externally supplied executable and runner. Historical commands and source names
in older reports describe their original snapshots.

See the [source map](../code-map.md), [development guide](../development.md),
[test coverage mapping](rust-native-test-map.md) and
[Rust developer commands](../../tools/uharc-dev/README.md).
