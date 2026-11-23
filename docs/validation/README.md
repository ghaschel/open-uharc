# Current Rust-native validation

All 27 tasks are complete within the macOS ARM64 scope.
[Final acceptance](rust-native-redesign.md) and [raw evidence](rust-native-redesign.json)
include tests, parity, dependency/source audits, mixed performance and deferred
native-platform checks.

[Performance steps 1–2](rust-performance-01-02.md) record the subsequent codec
profiling and LZP encoder optimization against that committed baseline.
[Performance step 3](rust-performance-03.md) follows with PPM cost evaluation
and separate paired measurements against Rust and C.
[Performance step 4](rust-performance-04.md) records the RLE decoder optimization
and checks for literal-heavy and run-heavy input.
[Performance step 5](rust-performance-05.md) evaluates range-output preallocation
and byte emission; both experiments were discarded after measurement.
[Performance step 6](rust-performance-06.md) reduces archive creation copies
through owned results, reused payload storage and earlier metadata validation.

Tasks 23–26 acceptance: [Rust test coverage](rust-native-task-23.json),
[fixture/parity tooling](rust-native-task-24.json),
[benchmark tooling](rust-native-task-25.json),
[packaging and retirement](rust-native-task-26.json).
The [retirement manifest](rust-native-retirement.json) preserves hashes of every
retired source/tool file.

Reports below are historical snapshots. Source paths and commands in them refer
to their recorded revision, not the maintained Rust workflow. Use the current
[development guide](../development.md) and [tool guide](../../tools/uharc-dev/README.md).

# Saved validation records

These small reports preserve the evidence from earlier validation runs. Paths
inside the reports describe their original run locations; the old build trees,
binaries, extracted copies and generated archives were removed during cleanup.
They are historical evidence, not a claim that every result describes the current
source revision. See [development](../development.md) and
[parity coverage](../original-compression-parity.md) for scope and remaining gates.

- `compatibility.json`: original/native cross-decoding results.
- `refactor-compatibility.json`: cross-decoding after the module refactor.
- `refactor-equivalence.json`: comparisons against the pre-refactor native binary.
- `native-metadata-roundtrip.json`: direct ROSilicon metadata and signature verification.
- [Root layout verification](root-layout.md): clean build/tests after relocation,
  retained inputs, and the remaining manual Git attachment step.
- [Initial direct parity run](original-parity-initial.md) and its
  [JSON report](original-parity-initial.json): 32 original/native comparisons,
  four decoding directions and the remaining container differences.
- [Container corrections](original-parity-container-fixes.md) and its
  [JSON report](original-parity-container-fixes.json): fixes for the three
  initial differences, rerun parity, and macOS regression/sanitizer validation.
- [Expanded parity](original-parity-expanded.md) and its
  [JSON report](original-parity-expanded-reviewed.json): 374 cases, effective
  dictionary assertions, boundary/media/solid/password coverage and option fixes.
- [Solid witness recheck](solid-witness-recheck.json): current checked-in `ALL`
  payloads versus the pinned direct original-generated archives.

- [C reference gate and replay](c-reference.md): 731 normalized archive matches,
  16 separate full-path cases and 2,988 passing cross-decoding checks. Links the
  frozen reference, acceptance replay and deliberate scope differences for Rust.
  The completed corpus report records its checkpoint/resumed execution segments;
  historical incomplete and failing runs remain preserved separately.

- [Complete Rust implementation](rust-complete.md): current Rust acceptance status,
  source/binary identity, platform scope and compatibility evidence.
- [C versus Rust performance](c-vs-rust-performance-2026-11-20.md): repeated native
  macOS measurements of compression, extraction, archive size and process memory,
  with raw samples and exact binary/input hashes.
- [Rust-native redesign baseline](rust-native-baseline.json) and its
  [readable inventory](../refactoring/rust-native-inventory.md): Task 1 source,
  binary, reference/corpus identities and migration assignments, verified by
  inspection and hashes without rerunning executable tests or benchmarks.
- [Rust-native Task 2](rust-native-task-02.json): typed core options, errors,
  contexts and progress contracts; focused debug/release tests, workspace
  compilation and unchanged production codec sources/binary identities.
- [Rust-native Tasks 3–8](rust-native-tasks-03-08.md): owned core algorithms, integrated production paths, focused
  acceptance, resumed parity and measured timing/memory.

- [Owned ALZ decoding](rust-native-task-11.md)
- [Owned ALZ encoding](rust-native-task-12.md)

- [Task 13: owned PPM model](rust-native-task-13.md)
- [Task 14: safe PPM decoder](rust-native-task-14.md)

- [Rust-native Task 15: PPM encoder](rust-native-task-15.md) — owned encoding, frozen option replay, isolation and measured compression results.

- [Rust-native Task 16: legacy basic codecs](rust-native-task-16.md) — owned 0.4 dispatch, 40 original archives, and explicit remaining PPM failures.

- [Rust-native Task 17: owned legacy ALZ/PPM](rust-native-task-17.md)

- [Tasks 18](rust-native-task-18.md), [19](rust-native-task-19.md), [20](rust-native-task-20.md): safe archive/platform implementation and evidence; final CLI adapter cleanup pending.
