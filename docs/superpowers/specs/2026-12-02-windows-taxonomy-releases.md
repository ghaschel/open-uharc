# Windows binaries followed by the modern CLI

User-requested sequence, 2026-12-02: publish a Windows x64 release with the existing
CLI first, then implement the previously proposed taxonomy and publish a second
release. Work directly on main, preserve prior work/evidence, commit between tasks.
The performance plan remains paused at completed task 4; no codec experiment here.

## Release contract

Use unused versions v0.1.1 (current CLI) and v0.2.0 (modern CLI plus legacy support).
Keep the existing deterministic Rust packager. Deliver Windows x64 MSVC ZIP with
uharc.exe and macOS ARM64 tar.gz with uharc, plus README, format documentation,
notices and a combined SHA-256 file on each GitHub Release. Build Windows with a
static CRT and check its PE/import identity. Native runners validate packaged
executables with all eight methods, metadata on/off, nested/Unicode/spaced paths,
archive verification, content hashes, and overwrite behavior. These release smoke
checks are distinct from the full CI test workflow, which remains disabled.

The new request authorizes enabling repository Actions for release automation.
Disable the existing rust.yml workflow explicitly before enabling repository
Actions, remove its push/PR triggers, and keep its job disabled as defense in depth.
Release workflow runs on v* tags; manual dispatch builds/checks artifacts without
publishing. Pin external actions. Validate version/tag/main ancestry. Publication
uses verified native artifacts, verifies existing asset hashes on resume, never
moves tags or clobbers differing assets, and does not ship local paths/logs.
Update the existing Homebrew formula using HOMEBREW_TAP_TOKEN after public assets
are available; preserve other formulae and test the installed binary before push.
Keep source/build/checkpoint identities, failures and release URLs locally.

## CLI contract for v0.2.0

Primary verbs: create, extract, list, verify. Preserve a/m/x/e/l/t, their flags,
UHARC_OPT precedence, defaults, archive bytes, path protections and exit statuses.
Both interfaces use the existing typed Invocation/Options and operation handlers;
no codec changes or duplicate implementation. Legacy syntax keeps its parser.

Modern create: --method store|rle|lz78|lzp|ppm|alz; --level fast|normal|best for
ALZ only; --recursive; --remove-sources. Keep existing default ALZ mode and recursion
behavior. Modern extract: --directory PATH; --flatten; --overwrite ask|always|never.
Shared options: --metadata on|off, --quiet, --verbose, --log PATH, --exclude PATTERN,
--files-from FILE, --yes. List adds --names-only. Values accept separate or equals
forms; -- terminates option parsing and preserves OS-native filenames. Modern
options are command-scoped and reject unknown options, missing/invalid values,
inapplicable switches and ambiguous destructive operand syntax. Preserve old flags
through the legacy entry points; modern interface need not accept old short flags.
Verify checks the entire archive, matching legacy t; modern verify rejects file
selections rather than silently ignoring them. Named selection options apply to
create/extract/list. Selection retains existing pattern/list semantics; explicit modern filters must
remain correct even when legacy prefix overrides exist in UHARC_OPT.

Add command-specific help: help create and create --help; retain legacy help
accessibility. Clarify archive verification versus diagnostics; expose self-test
as the readable diagnostic alias. Add --version for artifact identification in
v0.2.0. Explain extended metadata versus legacy DOS attributes. Update primary
README examples and release smoke coverage. Do not add archive-update functionality,
new compression levels, password semantics, or change extraction safety/defaults.

## Acceptance

Local meaningful parser/CLI tests, existing workspace tests, packaging checks,
format checks and native release smoke validation. Never claim a friend's Windows
configuration was tested; report hosted Windows runner evidence. First release
must be published and verified before taxonomy code changes begin. Verify remote
tags/assets and downloaded checksums for both releases. Keep each release immutable.
