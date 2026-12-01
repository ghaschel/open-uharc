# Homebrew Release and Performance Follow-ups Implementation Plan

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task. Execute only the numbered task requested by the user; do not automatically advance or delegate. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Deliver a tested native Mac install through GitHub Release binaries and Homebrew, then reduce the remaining measured performance gaps.

**Architecture:** Reuse the Rust packager and the existing personal Homebrew tap. Run release validation and publication locally while Actions stays disabled. Investigate each performance mechanism independently and retain only archive-level improvements that satisfy the regression policy.

**Tech Stack:** Existing Rust/Cargo workspace and benchmark tooling, native macOS ARM64, Homebrew Ruby formula, GitHub Releases and authenticated GitHub CLI/API.

**Spec:** [Release delivery and remaining performance scope](../specs/2026-12-01-release-and-performance-followups.md).

Date: 2026-12-01. Status: tasks 1–4 complete; task 4 candidate rejected; tasks 5–9 pending. This is a new sequence;
task numbers do not reopen or renumber the completed 30-task campaign.

## Global constraints

- Keep GitHub Actions disabled. Validation is local throughout this plan.
- Preserve all existing uncommitted work and historical reports. Commit every completed task before starting another; a documented rejection is a valid result.
- Execute only the requested numbered task unless the user explicitly authorizes a sequence. Do not automatically delegate, merge, push or publish outside the requested task. Task 1's delivery includes release/tap publication when executed.
- Preserve core `#![forbid(unsafe_code)]`, exact normalized archive bytes, checksums, model ordering, bounds/error behavior, progress, operation isolation and resets.
- Preserve metadata-on behavior, source-change checks, rooted path handling, symlink protections, overwrite semantics and atomic output publication.
- Retain only repeatable whole-archive gains. A repeatable regression on a control must be removed or explicitly accepted by the user; do not average it away. Unresolved adverse results cannot be labeled noise or passed acceptance.
- Save source/executable hashes, commands, logs and a resumable checkpoint before lengthy validation and after every measured child. Reuse verified completed work.
- Apply all remaining reference, measurement and coverage requirements in the linked spec to every task.

## Review focus

1. A release archive must contain the correct executable architecture, executable permissions and all required notices; task 1 checks the downloaded artifact.
2. The successor formula must install the native `uharc` command from the verified release bytes; task 1 checks the keg and command resolution.
3. Metadata-off creation must retain source-change detection and exact legacy-format bytes; task 3 checks both metadata settings and source replacement.
4. Many-file extraction must preserve the old destination after write failure and must not follow replaced/symlink parents outside the root; task 4 owns those controls.
5. Faster shared codec paths must preserve malformed-input rejection, dictionary/reset boundaries and unaffected workload performance; tasks 5–8 exercise these and task 9 repeats full acceptance.

## Task list

| Task | Deliverable | Dependency |
| --- | --- | --- |
| 1 | Homebrew formula, compiled GitHub Release assets and Mac install test | None |
| 2 | Resolve the unconfirmed Dickens extraction regression | 1; before codec experiments |
| 3 | Reduce many-file STORE creation overhead | 2 baseline |
| 4 | Reduce many-file STORE extraction overhead | 3 accepted state |
| 5 | Improve escape-heavy RLE compression and extraction | 4 accepted state |
| 6 | Improve Dickens/text PPM compression and extraction | 2 diagnosis; 5 accepted state |
| 7 | Improve medical-data PPM extraction | 6 accepted state |
| 8 | Improve mixed-data LZP extraction | 7 accepted state |
| 9 | Final comparison, acceptance and README update | 1–8 decisions complete |

## Shared execution and evidence

For task `NN`, create `docs/validation/release-perf-NN.md` and, for measurements,
`docs/validation/release-perf-NN.json`. Keep raw artifacts in
`build/release-perf-NN/` with a `RESUME.md` recording the active step, source and
binary hashes, completed checks, logs, live process IDs and exact next command.
Write an implementation checkpoint before long tests; save validation checkpoints
as each command/comparison finishes. Do not reuse samples after binary/input drift.

Use the serial drivers embedded in `docs/validation/legacy-neon-29-final.json`
and retained under `build/legacy-neon-29-final/` as references. Copy/adapt them to
new directories rather than overwriting their reports or hardcoding guessed
workload selectors. Reuse `tools/uharc-dev/src/benchmark.rs`, `process.rs` and
`tools/uharc-dev/examples/codec_timing.rs` for measurement/diagnostics. Any tool
change must retain its existing verification and resumption behavior.

For tasks 3–8: profile first; choose one mechanism; record it before editing;
add an independent behavior/state test when changing behavior-sensitive code;
implement only that mechanism; run focused tests and independent parity; run
the specified eight-pair screen and confirmation; then accept or restore code.
Kernel improvements alone are insufficient. Commit the report, relevant tests
and only accepted production changes. Never force an optimization to complete a task.

### Task 1: Homebrew tap formula and compiled GitHub Release assets

**Files:**
- Reuse: `tools/uharc-dev/src/package.rs`, `tools/uharc-dev/tests/package.rs`.
- Create: `templates/open-uharc.rb.tmpl`, `docs/releases.md`, `docs/validation/release-perf-01.md`.
- Modify: `README.md` installation section; packaging code/tests only if validation exposes a packaging gap.
- External repository: `ghaschel/homebrew-tap`, `Formula/open-uharc.rb` and its README.
- Do not modify: `.github/workflows/rust.yml` or add release/tap workflows.

**Interfaces:** Consume a clean, explicitly selected source commit and workspace
version. Produce a tagged release with `uharc-vVERSION-macos-arm64.tar.gz` and
`sha256sums.txt`, plus a formula whose URL/checksum selects those exact bytes.
The existing package command takes `--binary`, `--target`, `--version`, `--output`;
its archive contains `uharc` at the archive root, not `bin/uharc`.

- [x] Inspect remote tags/releases, PR #3 state, existing tap formulae and local Homebrew installations. Record source commit, version, toolchain and Mac deployment target. Keep Actions disabled; do not merge PR #3. Do not use the historical package-version default.
- [x] Prepare the formula/template to fetch `https://github.com/ghaschel/open-uharc/releases/download/vVERSION/uharc-vVERSION-macos-arm64.tar.gz`, verify SHA-256 and install `uharc` plus its documentation/notices. Restrict initial supported execution to macOS ARM64. Use existing verified license information, without inventing a project-wide license from a component notice.
- [x] Add a functional formula `test do`: create a small input, compress with `a -m3 --metadata=off`, run `t`, extract with `x -toutput`, and compare every restored byte. Use `bin/"uharc"`; do not assume this CLI implements the wrapper's `--version` flag. Validate metadata-on separately on the Mac.
- [x] Build locally with `cargo build --release --locked -p uharc-cli -p uharc-dev`. Run `cargo test --locked -p uharc-dev --test package`. Package the selected executable with explicit `--target aarch64-apple-darwin --version VERSION --output dist/release-perf-01-VERSION` into a new output directory. Save an implementation checkpoint before extended validation.
- [x] Extract the package into a fresh temporary directory. Verify architecture, permissions, linked-library/deployment requirements, checksums and notices. Run installed-binary create/test/extract round trips for all eight modes, plus metadata-on/off checks. Capture source/build/package hashes and commands in the report.
- [x] Create a versioned draft release for the tested tag, using `gh release create --verify-tag --draft` and explicit asset paths. Download its assets and verify checksums/round trips before publication. Resume only when existing tag/asset hashes match; never use `--clobber` to replace different published bytes.
- [x] Make the verified asset publicly downloadable so Homebrew can fetch it. Use a prerelease for source not on main; do not promote it to a stable release on that branch. Validate the local tap formula against that published URL with `brew audit --strict ghaschel/tap/open-uharc`, `brew install ghaschel/tap/open-uharc`, and `brew test ghaschel/tap/open-uharc`. Install the `uharc` successor command normally; the user explicitly removed the conflict/keg-only requirement.
- [x] Verify the binary under the formula's actual Homebrew prefix, then commit and publish only the tested tap update. Verify its remote formula URL/hash and the GitHub Release asset list. Record exact installation and smoke-test commands in both READMEs; leave the working installation available for the user's testing.
- [x] Commit the source-repository packaging/docs/report checkpoint separately. Record the tap commit and release URL. Completion requires downloadable compiled assets and a successful local Homebrew install, not merely a formula file or CI artifact.

[Task 1 delivery and validation](../../validation/release-perf-01.md).

### Task 2: Confirm and isolate the Dickens extraction regression

**Files:** Read `docs/validation/legacy-neon-29-final.{md,json}` and historical
PPM task reports. Create `docs/validation/release-perf-02.{md,json}` and raw drivers
under `build/release-perf-02/`. Change production files only after causal isolation.

**Interfaces:** Consume the final campaign executable, original campaign-start
executable and exact Dickens frozen archive. Produce this new campaign's pinned
baseline manifest and a confirmed regression/fix or an explicit inconclusive result.

- [x] Freeze the current accepted Rust executable and source manifest; verify all reference and archive hashes. Keep this new baseline distinct from original campaign-start Rust.
- [x] Repeat Dickens extraction against original campaign-start Rust in an eight-pair series and independent confirmation. Add current/current control pairs and Mozilla, mixed and medical PPM controls; record elapsed and CPU separately.
- [x] If the slowdown repeats, profile and bisect relevant commits in isolated checkouts, validating intermediate outputs. Do not run builds during timings or alter the active worktree's history.
- [x] If a cause is isolated, add a focused independent regression test and measure a narrow fix/reversion against the same controls. Preserve established gains elsewhere. If unresolved, record the remaining uncertainty; do not claim noise or a successful fix.
- [x] Save all evidence, decision and exact resumption instructions; commit this task before proceeding.

Task 2 outcome: the historical Dickens slowdown was not reproduced in either
fresh series. The conditional profiling/bisection/fix steps were not triggered;
no production code changed and the original observation remains unexplained.
[Task 2 measurements and decision](../../validation/release-perf-02.md).

### Task 3: Reduce many-file STORE creation overhead

**Files:** `crates/uharc-engine/src/app/create.rs`,
`crates/uharc-engine/src/platform/posix/metadata.rs`, `attributes.rs`,
`crates/uharc-engine/tests/metadata_posix.rs`,
`crates/uharc-cli/tests/metadata_cli.rs`, `docs/validation/release-perf-03.{md,json}`.

**Interfaces:** Preserve the archive writer and public CLI contracts. Separate
required source identity/type/size/time checks from optional preserved metadata
within the engine; record any new private interface in the implementation checkpoint.

- [x] Measure capture/open/stat/xattr/ACL/source-read work for 1,024 files, with metadata on and off. Compare the same operation in pinned newer C; distinguish additional guarantees from redundant work.
- [x] Add controls proving metadata-off legacy bytes remain exact, metadata-on attributes/ACLs remain restored, source replacement is rejected and the output archive cannot become its own input.
- [x] Evaluate skipping optional metadata collection when disabled as the first candidate. Evaluate shared-handle/source-read reuse only as a separate measured candidate if profiling justifies it; preserve source-change checks.
- [x] Run `cargo test --locked -p uharc-engine --test metadata_posix` and `cargo test --locked -p uharc-cli --test metadata_cli`, then the relevant independent STORE parity cases.
- [x] Screen/confirm 1,024 files, mixed STORE, a large single file, empty/tiny input and metadata-on controls. Check other compression modes using the same source-reading path. Record accept/reject decisions and commit.

Task 3 outcome: retained the optional POSIX metadata skip when disabled.
Many-file STORE creation repeats 28.8% less elapsed time and 29.7% less CPU;
metadata-on and safety contracts remain preserved. Adverse control observations
and the fixed tiny-file follow-up are retained in the evidence.
[Task 3 measurements and decision](../../validation/release-perf-03.md).

### Task 4: Reduce many-file STORE extraction overhead

**Files:** `crates/uharc-engine/src/platform/posix/root.rs`,
`crates/uharc-engine/src/app/read.rs`, `restore.rs`,
`crates/uharc-engine/tests/filesystem.rs`,
`crates/uharc-cli/tests/metadata_cli.rs`, `docs/validation/release-perf-04.{md,json}`.

**Interfaces:** Preserve `ExtractionRoot` write/publish and rooted-path contracts.
Any handle reuse must maintain identity/race checks; no direct overwrite fast path.

- [x] Profile directory traversal, destination inspection, temporary-file creation, writes, publication and final metadata/identity bookkeeping separately on the 1,024-file workload.
- [x] Choose one measured redundancy to remove. Keep atomic publication and collision detection; establish controls for nested/shared parents, existing files and metadata-on extraction.
- [x] Preserve and extend `failed_source_cleans_temporary_and_keeps_previous_destination`, `parent_symlink_race_and_replaced_root_do_not_redirect_operations`, and name-collision tests for the selected mechanism.
- [x] Run `cargo test --locked -p uharc-engine --test filesystem` and `cargo test --locked -p uharc-cli --test metadata_cli`; validate restored trees and failure cleanup before timing.
- [x] Screen/confirm many-file, mixed, large-file and tiny STORE plus compressed-mode filesystem controls. Report syscall reduction separately from elapsed improvement. Accept/reject and commit.

Result: **rejected**. The candidate reduced redundant legacy metadata opens and
improved many-file extraction, but repeated large-file results versus campaign
start remain adverse after a fixed follow-up. Production was restored exactly;
stronger integration tests and [all evidence](../../validation/release-perf-04.md)
are retained. Task 5 starts from task 3’s accepted production/binary, not this candidate.

### Task 5: Improve escape-heavy RLE compression and extraction

**Files:** `crates/uharc-core/src/encoders/rle.rs`, `decoders/rle.rs`,
`crates/uharc-core/tests/rle_encode.rs`, `rle_decode.rs`, `progress.rs`,
`docs/validation/release-perf-05.{md,json}`.

**Interfaces:** Keep existing encoder/decoder signatures and exact escape rotation,
token selection, run splitting, output bounds and progress behavior.

- [ ] Profile both directions on the frozen escape-heavy input; separate token-loop, allocation, checksum and I/O costs. Inspect generated code against newer C. Direct short-escape stores already exist; do not reimplement them as a new gain.
- [ ] Add independent cases for selectors 0–3/255, escape rotations, truncated tokens, exact/short output buffers, run lengths around 65,535 and progress boundaries.
- [ ] Evaluate branch ordering or safely bounded token batches one at a time. Measure encoder and decoder integrations separately; keep literal and long-run paths as controls.
- [ ] Run `cargo test --locked -p uharc-core --test rle_encode --test rle_decode --test progress` and relevant RLE parity before timings.
- [ ] Screen/confirm escape-heavy, four-byte runs, long runs, literal-heavy, mixed and tiny inputs in both directions. Retain only qualifying changes; restore rejected production candidates, retain evidence and commit.

### Task 6: Improve Dickens/text PPM compression and extraction

**Files:** `crates/uharc-core/src/encoders/ppm.rs`, `decoders/ppm.rs`,
`shared/ppm/{model,records,record_table,kernel,coding,selection,maint}.rs`,
`shared/rangecoder.rs` only if the profile identifies it,
`crates/uharc-core/tests/ppm_{encode,decode,state}.rs`,
`docs/validation/release-perf-06.{md,json}`.

**Interfaces:** Preserve PPM state and stream behavior. Consume task 2's diagnosis
and compare against its accepted state; do not hide an unresolved starting regression.

- [ ] Profile Dickens compression/extraction end to end. Read `legacy-neon-25.md` before proposing another lookup rewrite. Measure context traversal, updates, exclusions/frequency scans and entropy coding; do not add overlapping instrumented spans into CPU shares.
- [ ] Select the dominant avoidable mechanism and add an independent state/stream test covering its transitions, exclusions, rescaling and reset behavior.
- [ ] Implement one candidate, retaining current field/model ordering unless the measured mechanism specifically requires a compatible layout change.
- [ ] Run `cargo test --locked -p uharc-core --test ppm_encode --test ppm_decode --test ppm_state` and selected PPM parity. A shared range-coder change requires all dependent modes' checks.
- [ ] Screen/confirm Dickens, mixed, Mozilla, medical, incompressible, repetitive and wrap controls in both directions, including original legacy callers if shared code changes. Record output sizes against newer C. Accept/reject and commit.

### Task 7: Improve medical-data PPM extraction

**Files:** Same PPM owners/tests as task 6, selected by the new profile;
`docs/validation/release-perf-07.{md,json}`.

**Interfaces:** Consume task 6's accepted implementation; preserve its text gains
and all shared model contracts. No format-specific heuristic without evidence.

- [ ] Profile the pinned `mr` medical workload and x-ray control independently of Dickens; determine which model/decoder work remains expensive.
- [ ] Add independent transition/rescale/reset tests for the chosen mechanism, then implement only that candidate. Do not assume a text optimization applies to medical input.
- [ ] Run the same focused PPM tests and relevant independent parity as task 6.
- [ ] Screen/confirm medical/x-ray extraction with their compression controls, Dickens, mixed, incompressible and wrap cases. Check any legacy callers of changed helpers. Accept/reject and commit with the remaining C gap explicit.

### Task 8: Improve mixed-data LZP extraction

**Files:** `crates/uharc-core/src/decoders/lzp.rs`, `shared/lzp/model.rs`,
`shared/rangecoder.rs` only if profiling justifies it,
`crates/uharc-core/tests/lzp.rs`, `docs/validation/release-perf-08.{md,json}`.

**Interfaces:** Preserve history/model state and the task-27 long/overlapping/wrap
copy improvements. Compression is a control; existing stream semantics stay exact.

- [ ] Repeat the small mixed-data gap before optimization and profile model/context/range decoding versus copy work. Read `legacy-neon-27.md` to avoid undoing its proven behavior.
- [ ] Add independent cases for the selected mechanism, covering short/repeated matches, initialized history, overlap, dictionary/block wrap and truncated input.
- [ ] Implement one profile-supported candidate and run `cargo test --locked -p uharc-core --test lzp` plus selected independent LZP parity.
- [ ] Screen/confirm mixed, skewed, incompressible, repetitive, long-source, period-31 and wrap extraction with compression controls. Reject noise-only or regressing candidates; document and commit.

### Task 9: Final acceptance, benchmark comparison and README update

**Files:** `docs/validation/release-perf-09.{md,json}`, `README.md`, this plan's status.
Reuse the frozen manifests and previous final drivers; do not regenerate references.

**Interfaces:** Consume all task decisions and the exact final executable. Produce
fresh comparisons against this campaign's start, frozen C and pinned newer C;
retain links to original campaign-start results for continuity.

- [ ] Save the final source/build manifest and implementation checkpoint. Run `cargo test --workspace --all-features --locked`, `cargo test --workspace --all-features --release --locked`, `cargo fmt --all -- --check`, and `cargo clippy --workspace --all-targets --all-features --locked -- -D warnings`; all must exit 0. Run the developer probes if their relevant code changed.
- [ ] Audit the frozen reference bundle; replay 731 modern parity cases, all 219 original legacy archives and six derived controls, resuming verified completed cases. Preserve known newer-C exclusions and deferred original methods.
- [ ] Run the complete 71-workload modern matrix and legacy controls against the pinned final executable, then independent confirmations for gains and adverse results. Keep metadata-on measurements separate from original-format comparisons.
- [ ] Investigate any new repeatable regression before claiming acceptance. Publish every rejected candidate/tradeoff and unresolved result; no aggregate average may hide a failing workload.
- [ ] Update the README from the final JSON, independently recompute tables, verify links and retain exact benchmark/build provenance. Verify task 1's install/release links; do not silently repoint an existing release to a different binary.
- [ ] Mark task decisions complete, save the final resume/handoff record and commit. Push, merge and publish a subsequent version only when requested; GitHub Actions stays disabled.
