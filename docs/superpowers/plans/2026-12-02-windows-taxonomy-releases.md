# Windows and CLI Taxonomy Releases Implementation Plan

> **For agentic workers:** Use superpowers:executing-plans inline. Execute the user-authorized sequence; commit between tasks. Checkpoints must survive handoff.

**Goal:** Deliver v0.1.1 with native Windows x64/current CLI, then v0.2.0 with readable commands.
**Architecture:** Reuse native backends and deterministic packager; native release jobs feed immutable GitHub assets and the existing tap. Modern parsing maps to current handlers.
**Tech Stack:** Rust workspace, Python standard-library release helpers, GitHub Actions, Homebrew.
**Spec:** [Windows and taxonomy releases](../specs/2026-12-02-windows-taxonomy-releases.md).

## Global constraints

Direct main; preserve unrelated work and all evidence. Commit between tasks.
Full test workflow remains disabled; only release build/smoke/publication is enabled.
Never move published tags or overwrite differing assets. No codec changes.
Retain legacy CLI behavior, source/path checks, atomic publication and metadata semantics.
First release must finish before taxonomy implementation. Use v0.1.1 then v0.2.0.

## Review focus

- Windows PE/CRT identity and packaged rather than build-tree execution: task 1 smoke.
- Archive member allowlist, exact notices and checksums: task 1 packaging checks.
- Existing releases/tags or partial retries: task 1 hash/identity validation.
- Modern flags consuming archive names, non-UTF names, leading dashes and prefixes: task 3 parser/CLI tests.
- Source removal and flatten collisions retaining existing guarantees: task 3 comparisons/tests.

### Task 1: Native release infrastructure and Windows build

**Files:** .github/workflows/release.yml, .github/workflows/rust.yml,
.github/scripts/release.py, .github/scripts/test_release.py,
Cargo.toml/Cargo.lock, docs/releases.md, README.md, Windows backend only if native failures demand fixes.
**Interfaces:** Existing uharc-dev package --binary/--target/--version/--output;
release helper validate/smoke/publish/tap operations, packaged artifacts per target.

- [x] Add independently exercised package/smoke validation tests; observe relevant missing helper behavior.
- [x] Implement pinned native macOS/Windows build/package/smoke workflow and guarded publication/tap update; manual dispatch never publishes.
- [x] Disable rust.yml triggers/job and remote workflow before enabling repository release Actions.
- [x] Bump workspace to 0.1.1; update release instructions; local package/helper/workspace tests and formatting.
- [x] Commit/push infrastructure, dispatch native build, preserve/fix any compile/runtime failure, validate native artifacts. Expected: both packaged binaries pass smoke; no full-test workflow runs.

### Task 2: Publish the current-taxonomy Windows release

**Files:** docs/validation/windows-release-0.1.1.md, build/windows-taxonomy-releases/ checkpoints.
**Interfaces:** Validated task-1 source commit and native build artifacts.

- [x] Tag exact clean main v0.1.1 and push. Public delivery uses verified same-SHA native Actions artifacts while redundant tag-run Mac provisioning waits; that redundant run was ultimately cancelled during the GitHub incident.
- [x] Download ZIP/tar/checksums and verify public assets/tag/source identities. The tap later advanced directly to tested 0.2.0.
- [x] Save verified release URL/Windows download link and commit checkpoint before taxonomy changes.

### Task 3: Modern commands with legacy compatibility

**Files:** crates/uharc-engine/src/app/{options.rs,modern.rs,mod.rs,output.rs,usage.txt},
command help resources, crates/uharc-cli/tests/{options.rs,commands.rs,modern_cli.rs}, README.md,
docs/releases.md, .github/scripts/release.py, Cargo.toml/Cargo.lock.
**Interfaces:** Existing Invocation, Options, Command and operation handlers.

- [x] Write failing parser tests for all verbs/options/help/version, command scope, values, order, --, native filenames and environment precedence.
- [x] Add modern parser routing to typed settings; keep legacy parser intact; expose contextual help/version.
- [x] Add actual CLI comparisons with legacy invocations: all methods/normalized bytes, verify/list/extract, filters/listfiles, flatten, overwrite, explicit source removal and error cases.
- [x] Update examples and modern release smoke; bump 0.2.0. Run focused + workspace tests, format checks, save checkpoint and commit.

### Task 4: Publish modern-taxonomy release

**Files:** docs/validation/taxonomy-release-0.2.0.md and resumable evidence.
**Interfaces:** Same native workflow/package contracts, v0.2.0 source.

- [x] Push current main, dispatch native smoke; resolve failures before tagging.
- [x] Tag and publish v0.2.0; verify downloads/checksums, source tag and Homebrew update.
- [x] Save validation checkpoint, commit/push, perform one independent final review and preserve records. Report both Windows download links, tested scope and disabled-test workflow state.

Delivery ruling: both versions used native Actions artifacts from their exact
tested tag commits, promoted through the standard guarded helper during the GitHub
Actions/webhook incident. The 0.2.0 tag trigger was delayed; the Homebrew formula
was audited, installed and tested locally before push. Native preflight
46945452610 passed; public downloads, source identity and tap commit 2dad799 were
verified. The general test workflow remains disabled. See the validation reports.
