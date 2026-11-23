# Rust-native UHARC Redesign Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. The user wants numbered tasks completed one at a time. This document authorizes planning only; implementation starts with the task the user requests. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the faithful C-shaped translation with a Rust-designed application, codecs, tests and maintained tools while preserving compression and CLI behavior.

**Architecture:** `uharc-core` owns safe portable algorithms and data; `uharc-engine` owns archives, application workflows and platform integration; `uharc-cli` owns executable startup. Encoder/decoder instances own their models and buffers. A Rust developer tool runs parity and benchmarks; the frozen reference is external only.

**Tech Stack:** Rust 1.98.1, edition 2024, Cargo workspace, standard library, reviewed Rust dependencies, narrowly isolated native OS bindings. Existing test scripts are transitional verification tools until their replacements pass equivalent checks.

**Spec:** [Rust-native design requirements](../specs/2026-11-20-rust-native-design.md). Read the spec before executing a task.

## Global Constraints

- Everything possible in the maintained application, tests and tooling is Rust.
- No requirement to retain the project's C ABI or C API compatibility.
- Safe portable core: preserve `#![forbid(unsafe_code)]` in `uharc-core`.
- No mutable process-global codec/progress state in the final design.
- Every remaining foreign call or unsafe block has an OS-specific purpose and a safe boundary in `platform/`.
- Preserve exact valid-archive bytes, serialized widths and intentional wrapping. No ratio or format experiments during this redesign.
- Keep full metadata, symlink, directory, encryption, progress and CLI semantics.
- macOS ARM64 runtime acceptance; Windows/Linux runtime testing remains deferred. Preserve other existing target compile checks.
- Meaningful names, context-based folders and English comments. Keep original attribution.
- Ordinary builds/tests use stable Rust and locked Cargo inputs. No production C compiler or external compressor.
- Preserve existing work and historical evidence. Git metadata writes are currently blocked; checkpoint only through ordinary Git once permitted, never via a bypass.
- Each task uses only verification justified by its actual changes, including no executable tests when appropriate. The impact-based verification policy below takes precedence over generic or task-specific test checklists. A temporary Rust-to-Rust adapter may bridge a not-yet-migrated caller; record it with its removal task. It is not part of final completion.

## Review Focus

1. Truncated/malformed input and hostile lengths: reject without panic, out-of-bounds access or unbounded allocation. Covered by Tasks 4–18 and 23–24.
2. Non-UTF-8 paths and symlink traversal/races: preserve valid names without escaping the extraction root. Covered by Tasks 18–21.
3. Failure after partial initialization/output and read-only directory metadata: clean up resources and preserve the documented partial-result behavior. Covered by Tasks 10, 13, 18–21.
4. Sequential, interleaved and concurrent jobs with different options: no model, dictionary, password or progress leakage. Covered by Tasks 3, 8–17 and 22.
5. Broken pipes, redirected progress, encryption/filter combinations and wrong passwords: retain exit/status behavior and ordering without exposing plaintext unintentionally. Covered by Tasks 7, 18–21.

## File and responsibility map

| Location | Final responsibility |
| --- | --- |
| `crates/uharc-core/src/error.rs`, `options.rs`, `progress.rs` | Typed codec errors/options and progress events |
| `crates/uharc-core/src/shared/` | CRC, range coding, filters, crypto, dictionaries and owned codec models |
| `crates/uharc-core/src/encoders/` | Safe codec-specific encoders |
| `crates/uharc-core/src/decoders/` | Safe codec-specific decoders, including `legacy04/` |
| `crates/uharc-engine/src/archive/` | Safe container reading/writing and member representation |
| `crates/uharc-engine/src/metadata/` | Safe portable metadata format |
| `crates/uharc-engine/src/platform/` | Safe OS services; reviewed unsafe/FFI implementations only here |
| `crates/uharc-engine/src/cli/` | Typed selection/create/list/test/extract workflows and rendering |
| `crates/uharc-cli/src/main.rs` | Rust executable entry and exit mapping |
| `crates/*/tests/` | Rust integration and regression tests |
| `tools/uharc-dev/src/` | Rust audit, fixture, parity, benchmark and packaging commands |
| `tests/fixtures/`, `docs/validation/` | Language-independent compatibility inputs and evidence |

Do not retain a giant catch-all `shared/types.rs`: move each owned type next to
the subsystem that owns it. OS structures remain in `platform/`. A directory
move is complete only when callers execute the new implementation; unused new
modules are not completed migrations.

## Shared interface decisions

Task 2 implements the option/error/context/progress definitions below in
`uharc-core`; codec callers and archive/application interfaces still migrate in
their own tasks. Module-internal details may be chosen when implementing a task;
changes to a boundary must update this document and its dependent tasks.

- `CompressionMode`: `Store`, `Rle`, `Lz78`, `Lzp`, `Ppm`, `Alz1`, `Alz2`, `Alz3`.
- `EncoderOptions` and `DecoderOptions`: typed equivalents of all effective
  codec settings identified in Task 1. Preserve default/disabled/explicit
  dictionary settings distinctly; do not silently collapse them to zero.
  `DictionarySetting::{Default, Disabled, Limit(DictionarySize)}` implements
  that distinction. `codec_order(size)` selects algorithm parameters;
  `decoder_options(size)` describes the final 0.6 header, including canonical
  order 0 / family 1 for every empty payload. Decoder options preserve
  `FormatVersion`, validated `CodecOrder` and all `FilterFlags` bits. They have
  no default because the archive supplies those settings. Classifiers and ALZ's
  fixed tuning remain algorithm internals; passwords/paths/metadata belong above
  the portable payload codecs.
- `CodecError`: extend the existing error enum for invalid input, unsupported
  mode, size/length failure and allocation failure. Formatting and CLI status
  mapping happen outside the byte-processing loops.
- `ProgressEvent { stage: Stage, completed: u64, total: Option<u64>, packed: u64 }`;
  `ProgressSink::update(&mut self, event: ProgressEvent)` and `NoProgress`.
  Events are operation-local and emitted at coarse checkpoints, not a virtual
  call on every input byte. `None` total is distinct from a known empty stage.
  Packed bytes retain the last known count when unavailable; Task 3's controller
  adapts legacy unknown-count sentinels without exposing them in the typed API.
- `EncodeContext<'a> { options: &'a EncoderOptions, progress: &'a mut dyn ProgressSink }`;
  `DecodeContext<'a> { options: &'a DecoderOptions, progress: &'a mut dyn ProgressSink }`.
- Stateless codec boundary:
  `encode(input: &[u8], context: &mut EncodeContext<'_>) -> Result<Vec<u8>, CodecError>`;
  `decode(input: &[u8], output: &mut [u8], context: &mut DecodeContext<'_>) -> Result<(), CodecError>`.
  Stateful codecs expose equivalent methods on owned objects. Model reset and
  continuation semantics must come from reference block boundaries.
- `ArchiveMember` owns a name/path representation and attributes; owned data
  uses `Vec<u8>` and borrowed input uses slices. Use `OsString`/`PathBuf` for OS
  paths and explicit encoding at the archive boundary, not lossy conversion.
- `ArchiveError` and `AppError` wrap typed errors; application code maps them to
  the existing exit/status contract only at the executable boundary.

## Verification and execution policy

The user's testing instruction is impact-based: run compressed-output and
existing-functionality checks only when the actual change can affect what they
exercise. A task can require all, some or none of the listed checks. The test
steps under each task identify relevant coverage; they are not an instruction
to execute every named suite automatically. This policy takes precedence over
those steps and any generic test-first or run-everything workflow.

| Actual change | Appropriate verification |
| --- | --- |
| Documentation, inventory, naming in comments or reference bookkeeping | Inspect consistency, paths and relevant hashes. No builds, codec tests, parity runs or benchmarks. |
| Type/interface declarations or mechanical module moves | Compile the affected targets; add/run focused tests only for behavior or contracts actually changed. No automatic archive replay. |
| Encoder, model, dictionary or range-coder behavior | Relevant vectors and byte comparisons for affected modes/options, plus extraction checks where the changed path warrants them. Shared changes can justify broader coverage. |
| Decoder-only behavior | Original-archive decoding, output hashes and relevant malformed-input tests. Do not rerun encoder byte parity unless shared logic also affects encoding. |
| Archive framing, encryption, CRC or serialization | Container/round-trip checks and the affected normalized archive cases; broaden according to the actual shared dependencies. |
| Filesystem, metadata, progress, CLI or process handling | The relevant functionality suites. Compression parity only if member order, options, bytes or other encoding inputs can change. |
| Test, fixture, benchmark or packaging tools | Check the tool's own behavior and equivalent coverage/artifacts. Do not treat a tooling change as an automatic reason to retest every codec. |
| Performance changes | Targeted, sequential measurements of affected operations with output verification. No benchmark for documentation or unrelated cleanup. |
| Completed integrated redesign, or changes with genuinely broad effects | Full compatibility/functionality acceptance and appropriate final benchmarks. |

Reuse passing evidence when the relevant source, binaries, inputs and settings
are unchanged. After the selected checks pass, broaden or repeat them only for
new changes, failures or a concrete unresolved concern. Do not write tests that
merely mirror trivial declarations or run tests solely to tick a task box.
Record a short reason for the selected scope; no additional user approval is
needed to choose that scope. A documentation-only task may correctly report
"No executable tests: documentation only."

Full 731-case release/66-case debug replay belongs at the integrated final gate
or another point justified by broad effects. Do not repeatedly benchmark all
modes while another heavy build or test competes for CPU.

Existing replay supports repeated `--case` glob filters. Until Task 24 replaces
it, the verified command shape is:

```sh
python3 tests/replay_reference.py \
  --baseline ../../build/parity/c-reference-2026-11-19 \
  --index docs/validation/c-reference-2026-11-19.json \
  --binary target/release/uharc \
  --report build/parity/task-NN.json \
  --case 'suite/case-pattern'
```

Select actual IDs from the frozen index; never invent IDs or regenerate
expected compressed bytes from the candidate. Use new output paths. When Rust
source changes warrant them, use format, build, test and Clippy checks at the
appropriate scope. Report what changed, relevant evidence, any measured timing impact and any
remaining transitional code. Once ordinary Git writes are available, create a
checkpoint for that task; blocked Git writes do not justify bypassing protection.

## Task 1: Pin the redesign baseline and inventory

**Files:** `docs/validation/rust-complete-2026-11-20.json`, `docs/validation/c-vs-rust-performance-2026-11-20.json`; create `docs/refactoring/rust-native-inventory.md` and `docs/validation/rust-native-baseline.json`.

**Interfaces:** Produces the exact list of active options, globals, owned/borrowed pointers, C ABI functions, dependencies, tools, fixtures and their numbered migration tasks.

- [x] Verify current source and binaries against the accepted hashes; record any intervening changes without overwriting historical evidence.
- [x] Classify every non-Rust source and every C-runtime/FFI use as active application, active tests/tooling, external research integration, or retired reference.
- [x] Record effective defaults and resets for each codec, all CLI switches/environment settings, allocator ownership and reentrancy constraints.
- [x] Record the reference bundle location, source/binary hashes, corpus hashes, parity case IDs and existing benchmark results in the new baseline record.
- [x] Verify every inventory entry has a task or a concrete host/OS exception. Completion changes documentation/evidence only, not codec behavior.

Completed 2026-11-20: [readable inventory](../../refactoring/rust-native-inventory.md)
and [pinned baseline](../../validation/rust-native-baseline.json). All 164 accepted
source files, both Rust binaries, 175 frozen C source files, 741 bundle files,
12 full corpus inputs and four saved replay reports match. Verification was
inspection/hash consistency only. No builds, runtime tests or benchmarks ran.
This remains the historical pre-redesign baseline.

## Task 2: Introduce typed Rust codec interfaces

**Files:** create `crates/uharc-core/src/options.rs`, `context.rs`, `progress.rs`; modify `lib.rs`, `error.rs`; create `crates/uharc-core/tests/options.rs`.

**Interfaces:** Produces `CompressionMode`, options, contexts, errors and `ProgressEvent`/`ProgressSink` defined above. Existing callers can coexist temporarily.

- [x] Add tests mapping every active mode and default/disabled/explicit dictionary choice from Task 1 to the same wire order and effective behavior.
- [x] Run the new tests to observe the missing interface failures.
- [x] Implement typed interfaces without changing models, limits or defaults. Define ownership and reset contracts in English documentation.
- [x] Pass options tests in debug/release, existing core tests and workspace compilation under the impact-based verification policy.

Completed 2026-11-20. [Task 2 evidence](../../validation/rust-native-task-02.json)
records 20 debug core tests (11 new contracts and nine existing tests), all 11
new release tests, workspace/all-target compilation, scoped Clippy and formatting.
Only `lib.rs`/`error.rs` changed among the 164 accepted files; four new core/test
files define the interfaces and contracts. Existing engine/CLI/codec algorithms
and saved executables remain unchanged. Workspace CLI/engine runtime suites,
archive replay and benchmarks were not rerun: the new options are not yet used
by those paths. Task 3 remains pending.

## Task 3: Make progress and operation configuration instance-owned

**Files:** core `context.rs`, `progress.rs`; engine `shared/progress.rs`, `cli/progress.rs`, `encoders/dispatch.rs`, `decoders/dispatch.rs`; create `crates/uharc-core/tests/progress.rs`.

**Interfaces:** Consumes Task 2 contexts; produces reusable per-operation progress/state routing. Legacy callers are removed progressively in Tasks 8–22.

- [x] Test two interleaved progress sinks and different options; nested pause/resume, unknown totals and completion must stay with the correct operation.
- [x] Implement an owned progress controller and explicit configuration arguments. Register all remaining global call sites in the inventory with their removal task.
- [x] Route the first migrated Rust path through the controller; no new public C interface or global registry.
- [x] Pass `cargo test -p uharc-core --test progress` and existing CLI progress tests. This task does not yet claim whole-engine reentrancy.

## Task 4: Replace manual byte readers and range-coder storage

**Files:** create core `shared/bytes.rs`, `shared/rangecoder.rs`; migrate engine `shared/rangecoder.rs` and associated layouts from `shared/types.rs`; create core `tests/rangecoder.rs`.

**Interfaces:** `ByteReader<'a>` over `&'a [u8]`; owned `RangeEncoder` with `encode(cumulative: u32, frequency: u32, total: u32) -> Result<(), CodecError>` and `finish(self) -> Result<Vec<u8>, CodecError>`; matching checked `RangeDecoder<'a>` operations preserving existing fixed-12-bit behavior.

- [x] Pin range-coder vectors for carry propagation, pending `0xff` bytes, termination and truncated inputs before replacing storage.
- [x] Implement owned buffers and explicit state with the same fixed-width arithmetic. Preserve all currently used coding primitives, including fixed-12-bit coding.
- [x] Switch actual callers incrementally using temporary Rust adapters where necessary; record each adapter's removal task.
- [x] Pass `cargo test -p uharc-core --test rangecoder`, affected archived vectors and growth/overflow error checks. No `realloc/free` inside the new module.

## Task 5: Make the complete RLE encode path Rust-native

**Files:** core `encoders/rle.rs`; engine `shared/codecs.rs`, `encoders/dispatch.rs`, `archive/writer.rs`; create core `tests/rle_encode.rs`.

**Interfaces:** RLE consumes Task 2/3 context and returns its owned `Vec<u8>` to the caller. Legacy archive wrapping may temporarily borrow this buffer; it must not first copy it to a second C allocation.

- [x] Pin literal/escape/run vectors, including 0, 1, 2, 3, 254, 255, 65535 and 65536-byte boundaries and progress completion.
- [x] Replace the production adapter path with direct Rust ownership transfer; remove its extra `malloc` and full-output copy.
- [x] Profile capacity checks and short literal/run processing; change only measured hot work while retaining exact output and allocation-error behavior.
- [x] Pass `cargo test -p uharc-core --test rle_encode`, RLE frozen cases and progress tests; benchmark compression and peak RSS against both starting binaries.

## Task 6: Make RLE decoding and CRC callers Rust-native

**Files:** core `decoders/rle.rs`, `shared/crc32.rs`; engine `shared/codecs.rs`, `decoders/dispatch.rs`; create core `tests/rle_decode.rs`, `tests/crc32.rs`.

**Interfaces:** Safe slice-based CRC/RLE calls with `CodecError`. Transitional raw-pointer callers stay private and are tracked until Tasks 18–22 remove them.

- [x] Pin truncated escape sequences, excessive output counts, zero output, trailing-input behavior and CRC seed/finalization vectors.
- [x] Route migrated decode/CRC callers through slices and typed errors. Remove C-only null-pointer conventions from the new Rust API.
- [x] Profile the decoder separately: the encoder copy from Task 5 cannot explain its slowdown. Optimize verified hot loops without unchecked indexing.
- [x] Pass the two focused tests, archived RLE/CRC cases and corruption suites; compare extraction CPU/wall time and RSS.

## Task 7: Own filters and encryption state

**Files:** migrate engine `shared/filter.rs`, `shared/crypto.rs`, related selectors into core `shared/filter.rs`, `shared/crypto.rs`; create core `tests/transforms.rs`.

**Interfaces:** `forward_filter(bytes: &mut [u8], options: &FilterOptions) -> Result<FilterApplied, CodecError>` and inverse operation; an owned `CryptoState` with format-compatible initialization and in-place transformation. Define format-specific password/seed semantics from fixtures, not a replacement cipher.

- [x] Pin executable/audio/image transformations, unaligned tails, password/header combinations and wrong-password outcomes.
- [x] Implement bounded slice operations and owned transform/crypto state with exact original ordering and byte arithmetic.
- [x] Switch filter and crypto callers as their owning codec/archive tasks migrate; remove their process-global mutable state.
- [x] Pass `cargo test -p uharc-core --test transforms` and matching encrypted/multimedia parity cases; verify the same payload bytes and metadata treatment.

## Task 8: Redesign LZ78 ownership and APIs

**Files:** move engine `encoders/lz78.rs`, `decoders/lz78.rs`, `shared/lz78.rs` into the corresponding core directories; create core `tests/lz78.rs`.

**Interfaces:** Owned `Lz78Encoder`/`Lz78Decoder` following the shared slice/context boundaries, with explicit dictionary reset.

- [x] Port the assertions from `tests/test_lz78_api.c` into Rust: current round trips, malformed streams, width transitions and dictionary limits.
- [x] Replace allocated pointer tables with owned storage and stable indices. Preserve code assignment, pruning and overflow behavior.
- [x] Integrate the codec with production dispatch and remove its old internal ABI/memory adapters.
- [x] Pass `cargo test -p uharc-core --test lz78`, mode `mw` replay and per-instance reset/isolation tests; record performance.

## Task 9: Redesign LZP ownership and APIs

**Files:** move engine `encoders/lzp.rs`, `decoders/lzp.rs`, `shared/lzp.rs`, `shared/lzp_model.rs` to core equivalents; create core `tests/lzp.rs`.

**Interfaces:** Owned LZP state and normal Rust encode/decode methods using Task 4 range coding and Task 7 transforms.

- [x] Pin dictionary wrap, history reset, match boundaries, malformed lengths and solid member continuation.
- [x] Replace pointers/globals with owned contiguous tables, indices and contexts; retain hash arithmetic and model updates exactly.
- [x] Integrate both paths and remove replaced engine modules/adapters.
- [x] Pass `cargo test -p uharc-core --test lzp`, mode `mz` replay, isolation tests and focused benchmarks.

## Task 10: Give ALZ its own typed state and storage

**Files:** migrate engine `shared/alz/state.rs`, `arena2d.rs`, `arena_c4.rs`, `tables.rs` and ALZ layouts from `shared/types.rs` into core `shared/alz/`; create core `tests/alz_state.rs`.

**Interfaces:** An owned `AlzState` with explicit construction/reset; read-only tables are immutable. Arenas use bounded indices/handles, never references invalidated by vector growth.

- [x] Preserve existing ALZ private-state regressions and add reset/reuse, arena growth and failure-cleanup cases.
- [x] Implement owned state and arenas, preserving recency order, table widths and initialization values.
- [x] Thread ownership into ALZ callers without changing parsing/match choices. Record temporary old/new state boundaries explicitly.
- [x] Pass `cargo test -p uharc-core --test alz_state` and ALZ witness cases; verify state instances do not share mutable tables.

Completed 2026-11-20. [Task 10 evidence](../../validation/rust-native-task-10.md)
records 9 core tests in debug/release, 4 focused engine tests, 12,320 model
events and 168 frozen ALZ archive comparisons with extraction checks. State,
arenas and tables execute in safe core code. Borrowed-pointer wrappers and
retained engine caches remain explicitly assigned to Tasks 11–12. Strict Clippy
still reports six pre-existing LZP style warnings; no Task 10 diagnostics remain.

## Task 11: Migrate the ALZ decoder to safe Rust

**Files:** engine `decoders/alz.rs` to core `decoders/alz.rs` or focused `decoders/alz/` modules; ALZ shared model modules; create core `tests/alz_decode.rs`.

**Interfaces:** `AlzDecoder` owns Task 10 state and decodes into a bounded output slice using Task 4's reader.

- [x] Pin all three ALZ levels, overlapping match copies, invalid distances, short streams and block/history resets.
- [x] Implement safe output/history handling and move decoder-specific models beside the decoder.
- [x] Route production extraction through the new decoder; delete its replaced raw-pointer path.
- [x] Pass `cargo test -p uharc-core --test alz_decode`, frozen ALZ extraction, generated malformed cases and extraction benchmarks.

## Task 12: Migrate ALZ encoding and match finding

**Files:** engine `encoders/alz.rs` to core `encoders/alz/{mod.rs,matchfinder.rs,parser.rs,emit.rs}`; remaining `shared/alz/` modules to core; create core `tests/alz_encode.rs`.

**Interfaces:** `AlzEncoder` owns reusable search/model buffers and produces the same byte stream for levels 1–3 through a Rust context.

- [x] Pin match tie-breaking, parser decisions, dictionary sizes, block/solid boundaries and multimedia witnesses before changing data access.
- [x] Migrate search, parsing and emission in that order; keep contiguous storage and fixed-width counters that affect decisions.
- [x] Integrate all ALZ options and remove the engine's old ALZ implementation/adapters. Keep meaningful subsystem names instead of generated identifiers where behavior is established.
- [x] Pass `cargo test -p uharc-core --test alz_encode`, ALZ option replay and mixed/large-input benchmarks including `-md32768 -b32768`.

## Task 13: Give PPM its own owned probability model

**Files:** engine `shared/ppm/model.rs`, `tables.rs`, `fenwick.rs` and PPM layouts into core `shared/ppm/`; create core `tests/ppm_state.rs`.

**Interfaces:** Owned `PpmModel`/workspace buffers with explicit reset/continuation; keep `shared/probability.rs` as the safe exclusion-weight kernel.

- [x] Preserve the release-only exclusion-weight regression, rescaling thresholds, table initialization and dictionary/arena boundary witnesses.
- [x] Replace the allocation/free cascade with owned vectors/boxed slices and indices. Preserve allocation-failure reporting and release partially initialized storage automatically.
- [x] Eliminate model-class globals and all shared mutable initialization state; keep immutable data immutable.
- [x] Pass `cargo test -p uharc-core --test ppm_state` in debug/release, reset/isolation tests and selected PPM witnesses.

## Task 14: Migrate the PPM decoder to safe Rust

**Files:** engine `decoders/ppm.rs` to core `decoders/ppm/`; needed `shared/ppm/` modules to core; create core `tests/ppm_decode.rs`.

**Interfaces:** Owned `PpmDecoder` using Task 13 models and Task 4 range decoder, with no unchecked memory reads.

- [x] Pin exclusion, escape/rescale, predictor order, context reset and truncated-input cases.
- [x] Migrate decoding and context transitions without reordering model updates.
- [x] Replace production PPM extraction and remove its old decoder adapters.
- [x] Pass `cargo test -p uharc-core --test ppm_decode` in both profiles, frozen `mx` extraction and malformed-stream checks; measure decoder time/RSS.

## Task 15: Migrate PPM encoding and predictors

**Files:** engine `encoders/ppm.rs` to core `encoders/ppm/`; remaining engine `shared/ppm/` modules to core; create core `tests/ppm_encode.rs`.

**Interfaces:** Owned `PpmEncoder` with reusable model buffers, typed options and local progress.

- [x] Pin class selection, predictor updates, deterministic costs, solid continuation and option combinations from the frozen matrix.
- [x] Migrate one model responsibility at a time, retaining arithmetic and traversal/update ordering.
- [x] Integrate the new encoder and remove the engine's old PPM implementation/adapters.
- [x] Pass `cargo test -p uharc-core --test ppm_encode`, all PPM option witnesses and byte comparisons; benchmark medium/large input and memory.

## Task 16: Modernize legacy 0.4 container dispatch and simple codecs

**Files:** engine `decoders/legacy04/{codec.rs,dec2.rs,dec3.rs,state.rs}` into core `decoders/legacy04/`; create core `tests/legacy04_basic.rs`.

**Interfaces:** Owned legacy decode context and safe dispatch for the modes implemented by these reference modules; exact mode mapping comes from fixture headers.

- [x] Inventory the 0.4 archive fixtures and map each dispatch branch to at least one valid vector; add malformed version/order cases.
- [x] Separate legacy input/state ownership from the modern decoder and migrate the simpler paths using bounded storage.
- [x] Integrate those paths while retaining the remaining legacy models for Task 17.
- [x] Pass `cargo test -p uharc-core --test legacy04_basic` and all affected legacy fixtures, including two consecutive different legacy modes.

## Task 17: Modernize the remaining legacy 0.4 models

**Files:** remaining engine `decoders/legacy04/dec4_*.rs`, `dec5*.rs` into focused core `decoders/legacy04/` modules; create core `tests/legacy04_models.rs`.

**Interfaces:** Final safe legacy decoder with owned probability/history/range state; no legacy process-global storage.

- [x] Pin every remaining 0.4 codec/multimedia/password fixture, cleanup/reset behavior and malformed length/distance handling.
- [x] Migrate dec4 and dec5 model families separately inside the task, running the corresponding vectors after each change.
- [x] Integrate and delete the replaced engine legacy decoder implementation.
- [x] Pass `cargo test -p uharc-core --test legacy04_models`, the complete legacy fixture set and interleaved-instance tests. Missing reference coverage is an explicit unresolved item, not assumed parity.

## Task 18: Replace archive reading and portable metadata parsing

**Files:** engine `archive/container.rs`, new `archive/member.rs`, `archive/error.rs`, `metadata/format.rs`, `decoders/dispatch.rs`; create engine `tests/archive_read.rs`, `tests/metadata_format.rs`.

**Interfaces:** `ArchiveReader<R: Read + Seek>` with typed header/member inspection and bounded member decoding; `ArchiveError`; safe portable metadata records. Wire readers use explicit endianness/widths rather than memory layouts.

- [x] Port metadata-format C assertions and pin header masking, CRC/name/attribute tables, truncated trailers, encrypted metadata and invalid member sizes.
- [x] Implement owned/borrowed container views with checked offsets and bounded allocations; connect safe codec dispatch.
- [x] Preserve all currently supported format branches and error outcomes; remove raw container-pointer ownership protocols.
- [x] Pass `cargo test -p uharc-engine --test archive_read --test metadata_format`, list/test/extract suites and corruption cases.

## Task 19: Replace archive writing and assembly

**Files:** engine `archive/writer.rs`, `archive/member.rs`, `encoders/dispatch.rs`; create engine `tests/archive_write.rs`.

**Interfaces:** `ArchiveWriter<W: Write + Seek>` consuming typed members/options and owned codec results; explicit header/trailer serialization and finalization errors.

- [x] Pin empty archives/directories, member ordering, names/attributes, solid boundaries, metadata/encryption placement and write failures.
- [x] Assemble archives using borrowed or moved Rust buffers. Remove the remaining C allocation and output-pointer contract in encode dispatch.
- [x] Preserve exact header calculations, filter/crypto sequencing and final progress semantics.
- [x] Pass `cargo test -p uharc-engine --test archive_write`, normalized whole-archive comparisons and all-mode create/test/extract checks.

## Task 20: Isolate necessary OS integration behind safe Rust APIs

**Files:** engine `platform/{mod.rs,macos/,linux/,windows/}`, `metadata/`; retire direct runtime calls in CLI/filesystem/console code; create engine `tests/filesystem.rs`, `tests/metadata_posix.rs`.

**Interfaces:** Safe `ExtractionRoot`, file/directory handles, metadata capture/restore operations and typed platform errors using `Path`/`OsStr`. Unsafe/FFI is limited to OS bindings needed for rooted access, xattrs/ACLs, signals or console behavior.

- [x] Port the POSIX metadata C assertions and retain symlink, hard-link, mode, time, xattr/ACL and directory-finalization cases.
- [x] Add non-UTF-8 names, symlink-parent/root-escape races, partial metadata failure and interrupted cleanup tests.
- [x] Implement safe owned OS resources and Rust std I/O where behavior permits. Preserve descriptor-relative extraction security; do not substitute a weaker path-only check.
- [x] Pass the two new tests plus existing macOS bundle/path/metadata suites and compile checks for other supported targets. Native Windows/Linux execution remains deferred.

## Task 21: Replace the CLI's C-style arguments, strings and startup

**Files:** `crates/uharc-cli/src/main.rs`, `tests/cli.rs`; engine `cli/{entry.rs,options.rs,selection.rs,filesystem.rs,console.rs,output.rs,create.rs,read.rs,progress.rs}` and OS CLI duplicates; create CLI `tests/process.rs`, `tests/options.rs`.

**Interfaces:** Normal Rust `main`, `run(args: impl IntoIterator<Item = OsString>) -> Result<CommandOutcome, AppError>`, typed options and explicit exit mapping. No public `run_cli(argc, argv)` API.

- [x] Port option/selection/process assertions, including wildcard semantics, recursive selection, hidden files, empty directories, non-UTF-8 arguments, Windows Unicode, output redirection, SIGPIPE and exit statuses.
- [x] Replace string buffers and raw arguments with Rust values and structured command dispatch; keep names and accepted switches unchanged.
- [x] Integrate safe archive/platform APIs. Explicitly preserve inherited SIGPIPE semantics through the platform module when switching to Rust startup.
- [x] Pass `cargo test -p uharc-cli --test options --test process`, the CLI integration suite and existing executable-level suites before retiring their old implementations.

## Task 22: Remove all internal compatibility layers and prove isolation

**Files:** engine `lib.rs`, obsolete `shared/codecs.rs`, `shared/types.rs`, `shared/progress.rs` and remaining translated modules; core integration tests; create engine `tests/operation_isolation.rs`.

**Interfaces:** All production callers use the final Rust interfaces. Engine entry points require no global lock or call-once precondition.

- [x] Audit the Task 1 inventory and migrate every remaining global, internal `extern "C"` function, out-pointer/error-code protocol and direct C runtime string/allocation call.
- [x] Move any last owned types beside their responsibility and delete replaced modules; remove legacy exported symbols and unnecessary `repr(C)` outside OS layouts.
- [x] Run two different jobs sequentially, interleaved and concurrently in one process; include different modes/dictionaries/passwords, errors and progress sinks. Assert byte-identical independent outputs and no state leakage.
- [x] Pass `cargo test -p uharc-engine --test operation_isolation` and core/engine lint audit. Concurrency acceptance covers independent jobs, not splitting one solid bitstream.

## Task 23: Finish Rust test coverage and remove C test interfaces

**Files:** `crates/uharc-core/tests/`, `crates/uharc-engine/tests/`, `crates/uharc-cli/tests/`; migrate maintained behavior assertions from `tests/*.py` and `tools/validation/`; remove engine `build.rs`, `tests/oracle.c` and Cargo `links`/`c-oracle`.

**Interfaces:** Cargo-native behavior and integration tests, using fixture files or external reference processes rather than linked C code. Parity orchestration and benchmark scripts remain transitional until Tasks 24–25.

- [x] Reconcile every C API/CLI/metadata/process assertion with the Rust tests created by earlier tasks; port missing coverage before deleting a harness.
- [x] Replace linked CRC/RLE C oracle tests with independently pinned vectors and optional external-reference comparisons; keep boundary and generated-stream coverage.
- [x] Port remaining maintained Python behavior tests into Rust integration tests, preserving input generation seeds, expected outputs and negative cases.
- [x] Remove C oracle compilation, static-library test setup and old test-interface exports. Assert the production library is exercised through Rust APIs.
- [x] Pass `cargo test --workspace --all-features` in debug/release without invoking a C compiler or Python; record the old-to-new suite/assertion mapping.

Completed 2026-11-21. Both host workspace profiles pass 151 tests. See
[coverage mapping](../../validation/rust-native-test-map.md) and
[acceptance evidence](../../validation/rust-native-task-23.json). Historical
harness retirement remains coordinated with Tasks 24–27.

## Task 24: Move fixture generation and parity validation to Rust

**Files:** create `tools/uharc-dev/{Cargo.toml,src/main.rs,src/audit.rs,src/fixtures.rs,src/parity.rs}` and add it to the workspace; migrate `tests/parity_*.py`, `tests/replay_reference.py`, matrix/corpus/reference helpers and original-oracle orchestration.

**Interfaces:** `cargo run -p uharc-dev -- audit|fixtures|parity`, with documented argument parsers and the same versioned result schema or an explicit schema migration. Original Windows/Wibo execution is optional external-reference support, not a default test requirement.

- [x] Test the comparator with deliberately changed header fields, payload, CRC/name/attribute tables and trailing bytes; only creation time and its dependent checksum may normalize away.
- [x] Implement Rust manifest/hash validation, seeded fixture generation, filtered replay, timeouts and optional external oracle execution. Do not update expected outputs from the candidate.
- [x] Compare old/new runners on the same pinned case set, including a known mismatching candidate/fixture; require equivalent pass/fail decisions and evidence.
- [x] Pass developer-tool tests and the selected replay equivalence checks; retire replaced Python parity/corpus scripts only after the comparison passes.

Completed 2026-11-21. Rust/Python decisions and complete comparator records
agree for 32 passing cases and one deliberate payload mismatch. Five original
comparisons pass all 20 decoding directions. See [Task 24 evidence](../../validation/rust-native-task-24.json).
Script retirement is coordinated with Tasks 26–27; the new maintained entry
points are documented in `tools/uharc-dev/README.md`.

## Task 25: Move the benchmark runner to Rust

**Files:** create `tools/uharc-dev/src/benchmark.rs`, tool integration tests and narrow platform measurement modules; migrate `bench/compare_native.py` and other maintained benchmark entry points.

**Interfaces:** `cargo run -p uharc-dev -- benchmark`, supporting sequential alternating order, excluded warm-ups, per-child wall/CPU/RSS data, correctness checks and reproducible JSON output.

- [x] Test run ordering, sample counts, warm-up exclusion, child failure handling, Darwin/Linux RSS unit differences and median calculations.
- [x] Implement the existing native benchmark contract using Rust process control and isolated platform bindings; do not accidentally report cumulative children RSS as a per-process peak.
- [x] Compare measurement accounting on a known workload and run identical binaries as both candidates to check for order/runner bias. An identical-binary timing difference is noise to investigate, not an optimization claim.
- [x] Preserve the historical raw reports and exact binary/input identities; retire active Python/shell benchmark wrappers after reproducibility checks pass.

## Task 26: Move maintained build and packaging orchestration to Rust

**Files:** create `tools/uharc-dev/src/package.rs`; migrate `tools/build/`, `tools/packaging/` and associated Makefile orchestration; audit `tools/migration/` and `tools/ghidra/`.

**Interfaces:** `cargo run -p uharc-dev -- package` for supported artifacts; ordinary application builds stay `cargo build --release --locked -p uharc-cli`.

- [x] Pin package contents, executable permissions, names, target selection and exclusion of scratch/reference binaries before changing orchestration.
- [x] Implement maintained build/package logic in Rust, invoking Cargo or necessary host tools explicitly and preserving actual exit statuses.
- [x] Inventory the remaining research integration scripts. Keep only concrete Ghidra/host-language requirements as research-only exceptions; move replaceable orchestration to Rust.
- [x] Retire unused one-time migration programs rather than maintaining duplicate implementations. Verify package contents without deploying or publishing them.
- [x] Confirm normal build, tests, parity and benchmarks need no C compiler, Python, shell wrapper, Wibo or original executable. OS linker/SDK requirements remain documented.

## Task 27: Retire reference source from the active project and run final acceptance

**Files:** reference-only root `src/`, old Makefiles, retired C/Python harnesses and one-time migration scripts; `README.md`, `docs/rust-migration.md`, `docs/roadmap.md`, `docs/code-map.md`, `THIRD-PARTY-NOTICES.md`; create `docs/validation/rust-native-redesign.json` and `.md`.

**Interfaces:** A Cargo-only maintained project with a documented external reference bundle and an explicit inventory of necessary platform/research exceptions.

- [x] Confirm all retired source is recoverable from an existing Git revision or a verified checkpoint outside the active build. Retain licenses, fixture provenance and historical reports; do not delete uncheckpointed work.
- [x] Remove obsolete build targets/source only after Tasks 23–26 provide equivalent verification and the frozen external reference is verified independently.
- [x] Audit runtime/dev dependencies and build scripts for native C/C++ implementations. Verify no application C ABI exports, mutable codec globals, manual C allocation or portable-core unsafe code remain.
- [x] Run a clean stable release build; workspace debug/release tests; format/Clippy; full 731 release and 66 debug replay; all CLI/metadata/process/legacy/corruption suites; original full-path checks and the established sanitizer coverage.
- [x] Re-run the sequential benchmark matrix against the pinned starting Rust/C executables. Verify identical archive bytes and extraction hashes; record wall/CPU time, RSS and binary sizes. Investigate repeatable regressions; do not claim gains from language/style alone.
- [x] Preserve cross-target compile checks and document deferred native runtime testing. Publish the final source/binary manifests, remaining OS/research exceptions and the new folder/build guide. Only now label the Rust-native redesign complete.

Completed 2026-11-21 within the macOS ARM64 acceptance scope. All 166 tests pass
in debug/release/ASan, release replay 731/731 and debug replay 66/66 pass, and both
nine-workload benchmark matrices preserve exact normalized archives and extracted
content. Performance is mixed; native Windows/Linux/Intel-macOS runs remain
deferred. See [final acceptance](../../validation/rust-native-redesign.md) and
[identities and raw measurements](../../validation/rust-native-redesign.json).

## How to use this plan

Task numbers are stable. Request a task number; complete its implementation and
the verification justified by its actual impact before moving to the next task.
A task is not finished because a
wrapper exists, a file ends in `.rs`, or a test round-trips its own output.
Functional byte parity, real production routing, ownership and the stated
completion checks all apply. Compression-ratio improvements and larger format
limits begin only as later, separately measured changes.
