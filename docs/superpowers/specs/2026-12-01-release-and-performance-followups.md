# Homebrew releases and remaining performance gaps

Date: 2026-12-01. Status: tasks 1–4 complete; task 2 slowdown remains unconfirmed; task 4 candidate rejected; tasks 5–9 pending.

## Intent

First make the native Rust UHARC installable on the user's Mac through Homebrew,
with compiled binaries downloadable from this repository's GitHub Releases.
Then investigate the specific remaining gaps against newer C and resolve the
unconfirmed Dickens regression. The [implementation plan](../plans/2026-12-01-release-and-performance-followups.md)
defines nine ordered tasks. Creating these documents does not publish a release,
change a formula, or start a performance experiment.

## Release delivery

Task 1 includes the release assets, Homebrew formula and an actual local install
test. Its reference is the user's `muharc/.github/workflows/release.yml`, inspected
on 2026-12-01. That file is an example of packaging and publication, not an
instruction to enable Actions or copy its Wibo/Rosetta runtime.

Use the existing deterministic `uharc-dev package` command. The first verified
target is `aarch64-apple-darwin`, producing
`uharc-vVERSION-macos-arm64.tar.gz` containing the compiled `uharc` executable,
README, format documentation and third-party notices. Upload that archive and
`sha256sums.txt` as assets of a versioned release in `ghaschel/open-uharc`.
GitHub's automatically generated source archives alone do not satisfy this task.
Keep the detailed `package.json` as local validation evidence.

Reuse `ghaschel/homebrew-tap`. The proposed formula is `Formula/open-uharc.rb`,
installed as `ghaschel/tap/open-uharc`, pointing directly at the versioned binary
release asset with its SHA-256. It installs the native binary, without requiring
Rust, Wibo or Rosetta on the user's machine. Check existing tap contents before
editing; preserve unrelated formulae. The user clarified during task 1 that
Open UHARC is the successor to `muharc`: install the `uharc` command normally,
without a conflict restriction or a required keg-only installation.

Build, validate and upload locally. GitHub Actions remains disabled for
`ghaschel/open-uharc`; do not add, enable or dispatch workflows for these tasks,
including tap test/bottle workflows. Leave unrelated repositories' workflows
and settings untouched. No CI-built bottles are required. Additional platform
assets require their own build and execution validation; the initial delivery
does not claim Intel macOS, Linux or Windows support was tested.

Use the workspace package version explicitly rather than the packager's
historical default `0.6b.1`. Pin the tag to the tested source commit; never replace
a conflicting published tag or different existing asset. Do not merge PR #3 as
part of packaging. If the selected source is not on main, label the release as
a prerelease. Verify downloads and the installed executable before calling the
delivery complete. Document the tested macOS version, deployment requirement,
source commit, build toolchain and asset identity.

## Performance targets

The immutable starting report is [final legacy/NEON acceptance](../../validation/legacy-neon-29-final.md),
published by commit `970cc6a2c60a8cfcfb65afaa45455ca4eb8dbed3`.

| Follow-up | Observed result | Required investigation |
| --- | --- | --- |
| Dickens regression | PPM extraction +2.2% versus campaign-start Rust, unconfirmed | Repeat independently; isolate the responsible change if reproducible |
| STORE creation, 1,024 files | +340.1% elapsed versus newer C | Optional metadata capture, repeated opens and source checks |
| STORE extraction, 1,024 files | +94.4% elapsed versus newer C | Directory traversal, destination checks and atomic publication cost |
| Escape-heavy RLE | Compression +13.2%, extraction +28.4% versus newer C | Escape dispatch, bounded token processing and short-run work |
| Dickens PPM | Compression +14.7%, extraction +17.7% versus newer C | Complete context/model and entropy-coding path |
| Medical PPM | Extraction +8.2% versus newer C | Medical-specific model/decoder costs; compression as a control |
| Mixed LZP | Extraction +3.0% versus newer C | General-data model/decoder costs without losing copy improvements |

These observations establish priorities, not proven root causes or promised gains.
At the historical baseline, creation captured xattrs/ACLs even with `--metadata=off`.
Task 3 measured and removed that optional work while retaining source validation
([evidence](../../validation/release-perf-03.md)). Task 4 tested a legacy-extraction
metadata finalizer, then rejected it because a repeated large-file adverse result
against campaign start remained unresolved; production was restored
([evidence](../../validation/release-perf-04.md)). Metadata is on by default;
both modes need separate results. Task 25's faster PPM lookup kernels did not
produce convincing archive gains; do not repeat that experiment without new evidence.

## Constraints and acceptance

- Preserve all existing uncommitted work and historical reports. Commit every
  completed task before starting another; a documented rejection is a valid result.
- Execute only the requested numbered task unless the user explicitly authorizes
  a sequence. Do not automatically delegate, merge, push or publish outside the
  requested task. Task 1's delivery includes release/tap publication when executed.
- Keep GitHub Actions disabled. Validation is local throughout this plan.
- Preserve core `#![forbid(unsafe_code)]`, exact normalized archive bytes, checksums,
  model ordering, bounds/error behavior, progress, operation isolation and resets.
- Preserve metadata-on behavior, source-change checks, rooted path handling,
  symlink protections, overwrite semantics and atomic output publication.
- No new compression format, compression-ratio tradeoff, global mutable state,
  runtime SIMD dispatch or additional architecture campaign is included.
- Freeze this campaign's starting executable before task 2. Compare every
  candidate with both that start and the preceding accepted Rust; retain the
  original campaign-start executable for the Dickens diagnosis.
- Keep the same frozen C and newer C revision
  `dde87c26501855069580ea44359b00519f9e4eaf`. Preserve the 19 modern direction
  exclusions and 12 UHA02 path failures unless separately resolved and documented.
- Each performance series uses one excluded warmup and eight alternating measured
  pairs per direction, followed by an independent confirmation of targets and
  adverse controls. No timing overlaps builds, tests, profiling or other timings.
- Retain only repeatable whole-archive gains. A repeatable regression on a control
  must be removed or explicitly accepted by the user; do not average it away.
  Unresolved adverse results cannot be labeled noise or passed acceptance.
- Report elapsed time, CPU, RSS, output bytes and reference compatibility separately.
  Use identical frozen archives for extraction; newer-C compression may produce
  different bytes/sizes and is not automatically an equal-ratio comparison.
- Save source/executable hashes, commands, logs and a resumable checkpoint before
  lengthy validation and after every measured child. Reuse verified completed work.
- Final acceptance retains all 731 modern parity cases, 219 original legacy
  archives and six derived controls. Missing original UHA03 method-78/79 coverage
  remains explicitly deferred.

## Approaches and references

Chosen planning approach: use locally validated binary release assets and a tap
formula consuming them. This supersedes the earlier source-build-only proposal
because the user explicitly requested compiled downloads in GitHub Releases.
CI automation can be considered separately after the user lifts the Actions restriction.

The performance tasks are separate decisions; each may retain a measured change
or restore production code and preserve its negative evidence.

- [Homebrew tap documentation](https://docs.brew.sh/How-to-Create-and-Maintain-a-Tap)
- [Homebrew formula cookbook](https://docs.brew.sh/Formula-Cookbook)
- [GitHub CLI release creation](https://cli.github.com/manual/gh_release_create)
- [GitHub CLI asset upload](https://cli.github.com/manual/gh_release_upload)
