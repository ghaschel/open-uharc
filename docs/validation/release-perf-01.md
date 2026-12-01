# Task 1 — native release assets and Homebrew installation

Date: 2026-12-01. Status: implementation checkpoint; validation/publication pending.

Implementation is directly on `main`, per the user's instruction. PR #3 was
already merged at `983b40361ee0df101f349488a61bf0eba0424ea0`; no PR was merged by
this task. The plan was brought onto main as `d51b307`.

Release version: `0.1.0`. Target: `aarch64-apple-darwin`. Toolchain: Rust 1.98.1,
LLVM 22.1.8, macOS SDK 27.2, native macOS 27.2.1 on Apple Silicon. The local build
sets `MACOSX_DEPLOYMENT_TARGET=11.0`; binary inspection and runtime tests follow.
GitHub Actions was verified disabled before work. No workflow is changed.

The formula template consumes the compiled GitHub Release archive and checksums.
The existing `uharc-dev package` implementation is reused without changes.
`muharc` was not installed and `uharc` was not on PATH at preflight. The user
clarified that this is the successor to `muharc`; the formula therefore installs
`uharc` without an artificial conflict restriction.

Local evidence and resume instructions: `build/release-perf-01/RESUME.md`.
Build outputs and package tests use an isolated Cargo target directory.
Do not claim the release or installation complete until the remaining checks,
remote asset verification and tap publication are recorded here.

## Local checks before packaging

Release build passed. Binary inspection reports Mach-O ARM64, minimum macOS
11.0, SDK 27.2 and only `/usr/lib/libSystem.B.dylib` as a dynamic dependency.
Three package tests, nine metadata CLI tests, five rooted filesystem tests and
three POSIX metadata tests passed. Formula template Ruby syntax is valid.
Production Rust sources and workflow files are unchanged.
