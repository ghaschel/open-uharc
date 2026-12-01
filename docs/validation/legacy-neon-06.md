# Legacy/NEON task 6 — Safe NEON experiment path

Date: 2026-11-27. Decision: **safe auto-vectorization is viable**. Task 6 only;
tasks 7–28 remain pending. No production codec algorithm or dependency changes.

The ordinary Rust compiler already emits NEON for several existing hot kernels.
Both new bounded probe paths also emit NEON using safe Rust on the pinned
compiler. Keep auto-vectorization as the first path; no nightly toolchain,
external SIMD abstraction, core safety exception or shared SIMD framework is
needed. The chunked form is not uniformly faster, and no archive speedup is
claimed by this infrastructure task.

Task 5 was committed as `edc6a58e68bc1d27de64faa7dabbbef39736b603` before starting
this task, following the user's new instruction to commit between tasks. The
plan/spec now preserve that instruction. Work remains on
`codex/legacy-neon-experiments`; GitHub Actions remain disabled.

## Production preservation and boundaries

All files under `crates/`, Cargo manifests and the lockfile match the task-5
source manifest. Rebuilding ordinary release reproduces the exact CLI:
`ac2089d46add10f6aac36e198cb013038fe6495d09306c6f8057a403c094b402`
(1,418,576 bytes). No user-facing CLI option was added. The probe lives only
under `tools/uharc-dev/examples/codec_timing/`, and the new mode is an argument
to that developer example. Both functions have `forbid(unsafe_code)` at module
scope; the core rule is unchanged.

The [profiling guide](../../bench/profiling.md#safe-neon-experiment-path) defines
separate kernel, payload and CLI boundaries. Kernel paths receive identical
immutable u16 slices and preallocated output bounds. Payload preparation and C
oracles remain unchanged and are covered by the existing eight harness tests.
Future codec integrations need identical source/target state and independent
fixture verification, followed by ordinary alternating process comparisons with
CPU/RSS and archive/tree hashes. A kernel ratio does not establish an archive gain.
This task does not rerun archive benchmarks against a byte-identical executable;
task 5's 219 original trees and pre-merge task 29's broader acceptance retain their
original scope. No renewed claim of complete legacy-format coverage is made.

## Current ordinary release assembly

Apple M3 Max, native aarch64-apple-darwin, Rust 1.98.1 (`48a229cea`, LLVM 22.1.8),
ordinary thin-LTO/one-codegen-unit release, no native flags or PGO. Instructions
are from the accepted task-5 CLI, not a compiler-disabled scalar variant.
Full selected function excerpts and binary/source/tool hashes are in the
[structured evidence](legacy-neon-06.json); raw full disassembly remains under
`build/legacy-neon-06/`.

| Kernel / path | Observed code | Interpretation |
| --- | --- | --- |
| UHA04 LZP count rescale and group rebuild | `add.8h`, `ushr.8h`, `addv.8h` | Existing rescale/reduction already uses NEON |
| UHA04 LZP cumulative update | `add.8h` | Some contiguous totals already update in vectors |
| UHA02/03 cumulative update | `add.8h`, `add.4h` plus scalar tail | Existing variable-length suffix update vectorizes |
| UHA02 repeated-model maintenance | `ushr.8h`, `sub.8h`, `addv.8h` | Rounding and row reductions already vectorize |
| Shared novel weights | `cmeq.8h`, `and.16b`, widening reductions | Masked rows and totals already vectorize |
| UHA04 LZP symbol selection | Scalar `ldrh`, `cmp`, `csel` and branches in group/within-group search; vector reduction elsewhere | Whole-function SIMD presence does not prove search SIMD; task 7 remains a separate experiment |
| Modern PPM rescale | Wrapper calls `PpmModel::halve`; callee includes `uhadd.8h`, `uaddw.4s`/`uaddw2.4s`, `addv.4s` | Follow calls before labeling a kernel scalar |
| Modern ALZ multimedia update | Packed add/subtract, compare, mask/select | Existing predictor arithmetic partly vectorizes |
| Legacy ALZ plain copy | Calls memcpy/memmove/memset plus scalar history/predictor path | Direct function has no packed arithmetic; libc implementation is outside this inventory |

Mach-O call stubs were resolved using the indirect-symbol table: addresses
`0x1000d0688`, `0x1000d0694`, `0x1000d06a0` are memcpy, memmove and memset.
Counts of instructions in a function are not timing attribution, and q-register
moves alone are not evidence of vector arithmetic.

## Bounded safe proof and tests

The proof computes `out[i] = input[i].wrapping_add(1) >> 1` on u16 values.
Length mismatch is rejected before any write. `portable` uses a plain slice loop;
`chunks` maps safe eight-element arrays and handles the remainder. Both paths
compile and run independently on ARM, with no architecture-based selection.
The report's `target_neon_enabled` field is metadata only. The portable path is
also the fallback source for other architectures, but its machine code is **not
scalar on this ARM build**.

Both inspectable non-inlined functions contain `add.8h` followed by `ushr.8h`.
The plain loop processes a larger unrolled body and also has a four-lane tail;
the chunk path uses one eight-lane body and scalar remainder. Their separate
symbols survive the ordinary release build. No flag disables vectorization and
no source uses architecture intrinsics.

Six new tests cover literal wrapping expectations (65535 maps to zero), all
65,536 u16 values via independent widened arithmetic, 656 offset/length
combinations per path with repeated calls and canaries, mismatch atomicity,
report input/output hashes, path ordering, excluded warmups, invalid arguments
and refusal to overwrite existing reports. Four new behavior tests failed against
not-implemented stubs before implementation; the two rejection checks passed.
Clippy identified constant chunks_exact calls; typed as_chunks APIs replaced
those calls and removed conversion unwraps. The first trial/logs remain preserved.

**32 developer debug tests** (`--all-targets`) and **14 release example tests**
pass. Workspace all-target/all-feature Clippy with warnings denied and formatting
pass. The final test-only report assertions additionally guard against a vacuous
empty report. The implementation, changed-tool suite and production binary identity
are verified independently; no unchanged codec test suite was replayed solely
for this tooling task.

## Compiler and platform decision

The safe slice APIs provide typed blocks and a tail; they are available on the
pinned stable compiler. Typed chunks require Rust 1.88+ (confirmed in the pinned
compiler library source); this developer probe was validated on 1.98.1.
[Rust slice documentation](https://doc.rust-lang.org/stable/std/primitive.slice.html#method.as_chunks)
describes those bounds. A local stable-compiler probe of std::simd returns E0658,
consistent with its [experimental API status](https://doc.rust-lang.org/stable/std/simd/index.html).
No dependency is selected: ordinary safe code already proves the required NEON
path, so an external abstraction's maintenance/license/backend review is not
needed for this task. Later proposals still require that review. Rust's
[architecture APIs](https://doc.rust-lang.org/stable/core/arch/) are target-specific;
this proof does not rely on them or weaken the core no-unsafe rule.

Only the aarch64-apple-darwin standard library exists in the actual pinned
Homebrew compiler sysroot. An x86_64-apple-darwin metadata compile fails with
E0463 (missing std). **Non-ARM compilation and native execution are untested**;
no Rosetta result is substituted, no target/toolchain was silently installed,
and no nightly/global CPU requirement was introduced. This availability failure
is recorded separately from successful native tests.

## Diagnostic batches

Thirty cases cover lengths 0/1/7/8/9/16/17/256/257/4096 at offsets 0/1/7. Each
has one excluded warmup batch per path and eight alternating pairs, with 8,192
calls per batch: **480 measured batches and 60 excluded warmup batches**.
Input/output hashes, observed alignment, exact counts and every time are retained.
All batch outputs and canaries verify. Builds, tests and disassembly finished
before timing. Dispatch, bounds checks and writes are timed; allocation, input
preparation, hashes and final verification are outside each batch. No CPU/RSS
measurement is inferred from these kernel timers.

Illustrative offset-zero medians below are per-call values derived from the
batches, not independent nanosecond samples or archive-throughput claims.
Both variants already use NEON, so these are not scalar-versus-NEON comparisons.

| u16 values | Portable ns/call | Chunks ns/call |
| ---: | ---: | ---: |
| 0 | 1.13 | 1.41 |
| 1 | 1.43 | 1.79 |
| 7 | 4.16 | 2.62 |
| 8 | 1.96 | 1.40 |
| 9 | 1.94 | 1.38 |
| 16 | 3.04 | 1.38 |
| 17 | 3.07 | 1.67 |
| 256 | 9.21 | 13.07 |
| 257 | 8.06 | 11.75 |
| 4096 | 102.64 | 162.76 |

The larger chunks cases are slower than the plain compiler-vectorized loop in
this carrier. Keep both only as independently tested diagnostic paths; select no
production optimization from these numbers. Task 7 must establish its own search
semantics, assembly, parity and archive-level result.

## Reproduction and checkpoints

Use the cached Cargo home recorded in `baseline.json` and offline dependencies.
The raw directory retains initial/full implementation snapshots, the typed-chunk
revision, source-bound command statuses, red/green/lint logs, both binaries,
assembly and pre-timing validation checkpoint. Source manifests include untracked
files. The JSON report embeds all selected assembly and runner scripts.

```sh
cargo test --locked -p uharc-dev --all-targets
cargo test --release --locked -p uharc-dev --example codec_timing
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --all-features --locked -- -D warnings
cargo build --release --locked -p uharc-cli
cargo build --release --locked -p uharc-dev --example codec_timing
target/release/examples/codec_timing --neon-probe build/new-neon-probe.json 8 8192
```

The profiling guide contains disassembly commands and future process-comparison
boundaries. Compiler defaults are recorded with rustc -Vv and --print cfg;
[codegen option documentation](https://doc.rust-lang.org/rustc/codegen-options/index.html)
is supporting context, while local commands and generated instructions are the
pinned-compiler evidence.

Author self-review checked no core/CLI changes, u16 overflow/tail semantics,
selection of both probe paths, mismatched bounds before writes, report reservation,
measurement boundaries, real caller assembly and platform limitations. No
unresolved finding; this is not an independent review. The user's commit-between-
tasks instruction is recorded in both plan and spec; no push or workflow change
is part of this task.
