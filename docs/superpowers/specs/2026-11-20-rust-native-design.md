# Rust-native UHARC design requirements

Status: all 27 tasks are complete within the macOS ARM64 acceptance scope. See
[final evidence](../../validation/rust-native-redesign.md); performance is mixed
and native execution on other platforms remains deferred.
See the plan, progress ledger and task acceptance records.
The user authorized all remaining tasks through Task 27 without batch pauses.

## User goal

Everything that can reasonably be implemented in Rust should be implemented
and designed in Rust. This includes the application, portable codecs, shared
models, tests and maintained project tooling. Keeping the project's old C API
is not a requirement. Work will be requested and completed one numbered task
at a time, with meaningful names, English comments and context-based folders.

## Required end state

- The production implementation uses Rust APIs, owned buffers, typed options
  and errors, and explicitly owned encoder/decoder state.
- Portable compression, decompression, models, filters, crypto and container
  serialization are safe Rust. Keep `#![forbid(unsafe_code)]` in `uharc-core`.
- No process-global mutable compression or progress state, manual C allocation,
  raw C strings, numeric C status protocols, internal C ABI adapters, or exported
  legacy C symbols remain in application/codec code.
- OS operations use Rust standard-library interfaces or Rust implementations
  where they preserve behavior. Necessary foreign calls and unsafe code are
  confined to small reviewed `platform/` modules with safe public interfaces.
  Dynamic linkage to macOS system libraries is expected; replacing the OS or
  Rust's standard-library allocator is not part of this project.
- Normal builds and all maintained tests/benchmarks are driven by Cargo and
  Rust. No C compiler, C2Rust, Python, Wibo or original executable is required
  for that workflow. An OS linker and the Rust toolchain remain necessary.
- A frozen C executable and original archives may be read or executed as
  optional external test references. They are never linked into the program.
  Reference source and licenses remain recoverable from versioned history.
- Legacy UHARC 0.4 decoding, all eight 0.6 modes, filters, encryption,
  metadata, file selection, progress and CLI behavior remain supported.
- Every active dependency is reviewed for C/C++ implementations and native
  build scripts. Prefer Rust implementations; any unavoidable platform
  dependency must have a concrete OS-facing purpose.

## Compatibility and performance

Preserve compressed bytes for the same inputs, member order and options.
Normalize only creation timestamp and its dependent header checksum as the
existing comparator does. Preserve serialized widths, intentional wrapping,
model update order, dictionary resets and filter/crypto sequencing. Wider
memory indices must not silently widen arithmetic that defines the bitstream.

Preserve file bytes, paths, links, permissions, timestamps, xattrs and supported
ACL behavior, including directory metadata applied after children. Preserve
non-UTF-8 Unix paths, Unicode Windows arguments, inherited signal behavior,
exit statuses, progress completion and partial-metadata reporting. Stronger
handling of invalid inputs must retain successful valid-archive behavior and
document intentional changes to malformed-input errors.

The existing baseline is 731 release comparisons, a 66-case debug subset,
CLI/metadata/process suites and original full-path interoperability coverage.
Keep raw evidence and binary/input hashes. Tests are finite evidence, not proof
of correctness for arbitrary inputs. Do not delete old tests until equivalent
Rust coverage has been demonstrated against the same fixtures.

Testing is proportional to the actual change. Compressed-output comparisons
and existing-functionality tests run only when the changed code can affect
their subject. A task may need all, some or no executable tests; documentation
and inventory work use consistency/hash checks instead. Test lists in the plan
are coverage guidance, not unconditional execution requirements. Reuse valid
unchanged evidence, avoid tests that mirror trivial implementation, and broaden
or repeat checks only for new changes, failures or concrete unresolved concerns.
Full acceptance remains an integrated final gate. No per-task blanket test or
benchmark requirement applies.

Measure wall/CPU time, peak memory and archive bytes. Resolve unexplained
repeatable regressions before declaring a performance change successful.
No promised percentage improvement. Algorithm/format changes and larger-limit
extensions are separate later projects. Independent operation state enables
concurrent jobs; it does not make a sequential solid stream parallel.

## Platforms and environment

- Current runtime acceptance: macOS ARM64.
- Preserve Linux ARM64/x86_64, Windows x86_64 MSVC and Intel macOS code and
  compile checks. Native runtime acceptance on those platforms remains deferred
  until after this Rust redesign and initial improvements, per the user.
- Current validated toolchain: Rust 1.98.1, edition 2024, locked Cargo inputs.
  Do not require nightly for ordinary builds/tests.
- Continue in `.worktrees/rust` on `rust/migration`; preserve existing work.
  Git metadata is currently read-only to the session. Do not work around that
  restriction or claim commits exist; when writing becomes available, checkpoint
  each completed task normally.

## Evidence and exceptions

Starting records: `docs/validation/rust-complete-2026-11-20.json` and
`docs/validation/c-vs-rust-performance-2026-11-20.json`. The first documents the
functional translation; the second benchmarks the same release artifact.

Ghidra extension scripts may need the language/API supported by their host.
Keep that exception limited to research integration; it cannot become a
production or test dependency. Retired one-time migration scripts need not be
rewritten merely to preserve history. Every remaining non-Rust executable
source in the active tree must have a documented purpose or be retired.
