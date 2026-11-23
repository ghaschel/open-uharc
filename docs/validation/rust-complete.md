# Complete Rust implementation — acceptance record

The full Rust implementation and its macOS ARM64 acceptance gate are complete.
The [machine-readable record](rust-complete-2026-11-20.json) pins the source,
binaries, exact case results, checks and platform scope.

The production executable is `target/release/uharc` in the Rust worktree.
All compression/decompression, archive, CLI, progress, metadata and platform
implementation is Rust. The C runtime and OS APIs are still used. The frozen C
source remains unchanged and is not compiled into the production engine.

| Check | Result |
| --- | --- |
| Release expanded/options replay | 374 + 224 cases passed |
| Release real-world corpus replay | 133 cases passed; 731 total normalized release matches |
| Debug replay | 66 cases passed |
| Workspace tests | 20 passed in debug; 20 passed in release |
| CLI behavior | 16 suites passed |
| C API harnesses linked to Rust | 4 suites passed |
| Original UHARC full-path interoperability | 16 cases, 64 cross-decoding checks passed |
| AddressSanitizer CLI run | 16 suites passed |
| Format and Clippy | Passed |
| Clean release rebuild | Identical binary SHA-256 |
| Frozen C source identity | All 175 files unchanged |

The release binary SHA-256 is
`5da55083b03b56182c83cb1a539771654dd5189a477f115ae728e455ce87195e`.
The debug binary SHA-256 is
`1676bc8d516f1fc64351e00eb3436b84f800480be9444a9212329b233dba666e`.

Archive replay normalizes only creation time and its dependent header checksum.
It compares complete remaining archive bytes, and tests/extracts both the saved
original archive and newly created archive using the candidate. Full-path cases
have a separate contract because original Windows drive/name tables differ from
native POSIX paths; those 16 cases are not reported as normalized archive matches.

The API harnesses verify intermediate progress in all eight modes, metadata
framing, 257 POSIX metadata/rooted-extraction checks, and LZ78 vectors, 288 round
trips and 2,000 malformed streams. Existing CLI suites cover reference archives,
round trips, byte parity, options, metadata, path handling, progress, corruption
and inherited process signals. PPM/ALZ private-state regressions now execute the
Rust functions directly as unit tests.

## Review and platform scope

A fresh whole-change review found three target binding issues, all corrected:

- Intel macOS stat/directory functions now use the SDK's `$INODE64` symbols.
- Linux uses target-specific libc open flags and stat/termios layouts, including
  ARM64's narrower native link-count field.
- Windows uses UCRT timestamp symbols and explicit native import libraries;
  supported Rust builds currently require MSVC/UCRT. GNU/MinGW integration is
  explicitly rejected until its CRT contract is validated.

Cross-target `cargo check` passed for Intel macOS, Linux x86_64/ARM64 and Windows
x86_64 MSVC. These are compilation checks only. Native execution on those targets
remains deferred; Apple Silicon is the runtime-validated platform.

The initial PPM translation failed release-mode decoding on several original
archives. Traces narrowed the mismatch to exclusion weights. An owned safe
probability kernel restored exact output; the underlying compiler/raw-pointer
cause was not established. The first complete Rust candidate then passed all
731 frozen cases before the final organization and platform review fixes.

## Limits and reproducibility

The engine retains unsafe pointers, C allocation and process-global models.
It is single-threaded and non-reentrant. Safe CRC/RLE and probability weights live
in `uharc-core`. This port is not a memory-safety proof, an idiomatic ownership
rewrite, or evidence of better compression/performance. Legacy serialized widths
and input/allocation limits are unchanged.

ASan instruments the Rust application using LLVM's runtime; system libraries
and Rust std were not rebuilt with instrumentation. Its success is scoped to the
listed suites and does not establish freedom from undefined behavior.

Build/test commands and folder responsibilities are in [the Rust guide](../rust-migration.md).
The acceptance JSON retains source hashes, candidate hashes and per-case
normalized archive/payload hashes for the completed replay. Local Git
checkpoint creation is blocked by this session's read-only access to `.git`;
source changes remain in the existing `rust/migration` worktree. Nothing was
pushed or merged.
