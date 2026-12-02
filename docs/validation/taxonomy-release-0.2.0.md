# Modern CLI release 0.2.0

Published 2026-12-02 from annotated tag `v0.2.0`, exact source
`3a4360aae243eab0d90502e601595e691e79d95c`. Main contains the implementation and subsequent
validation checkpoint; the release tag retains the tested source.

- [Release](https://github.com/ghaschel/open-uharc/releases/tag/v0.2.0)
- [Windows x64 ZIP](https://github.com/ghaschel/open-uharc/releases/download/v0.2.0/uharc-v0.2.0-windows-x86_64.zip)
- [Native Actions validation](https://github.com/ghaschel/open-uharc/actions/runs/46945452610)
- [First/current-taxonomy release](https://github.com/ghaschel/open-uharc/releases/tag/v0.1.1)

## Behavior

Primary commands create/extract/list/verify normalize into the existing operation
settings. Legacy a/m/x/e/l/t and their switches remain supported. Contextual help,
self-test, version and README examples use readable names. Verify checks the whole
archive; modern selection arguments are rejected rather than silently ignored.
Source removal requires an explicit positive selection after list-file expansion.
No archive format, codec or performance experiment changed in this release.

## Validation

- **300 local workspace tests passed**, two existing child-process fixtures ignored,
  56 suites. Command: cargo test --workspace --all-features --locked --no-fail-fast.
  The existing acl_init unit-fixture declaration warning remains unrelated.
- **13 modern tests passed**, covering all eight methods versus normalized legacy
  archive bytes, Unicode/leading-dash paths, native Unix byte parsing, environment
  precedence, command scopes, overwrite/flatten, list files/exclusions, source
  removal and no-match exit statuses. Existing command/process suites also pass.
- **Seven Python release-helper tests passed**, including immutable publication
  behavior on an already-public release retry. Format/diff checks pass.
- **173 packaged CLI calls per native target passed** on Windows Server 2025 x64/MSVC
  static CRT and macos15 ARM64 with deployment target11, Rust1.98.1. Both interfaces,
  all eight modes, metadata on/off, repeated extraction, filters, flattening and
  explicit source removal are exercised. Package document bytes match Git source,
  checksums/provenance/architecture are checked, and no redistributable CRT import
  is present. This is hosted-runner evidence, not validation on the friend's PC.
- Public downloads match those native Actions artifacts and the annotated remote
  tag. Byte parity uses metadata off and normalizes only creation time and its
  dependent header checksum. Metadata-on archives capture live access times;
  their native round trips verify contents, not cross-run timestamp equality.

Independent review found and resolved disabled-prefix reinterpretation through
named filters and public-release retries resetting Latest. A disposable fixture
reproduced incorrect source selection before the typed-selection fix. Follow-up
review found no-match guards still inspecting legacy operands; a shared predicate
now covers both interfaces, with metadata-on/off list/extract regressions. Final
review reported no remaining code findings.

| Asset | SHA-256 |
| --- | --- |
| uharc-v0.2.0-windows-x86_64.zip | `cec4e5cb3c90105a45adabaa8450b94a2ceb6ef890e09bf93244e2be9d90cea0` |
| uharc-v0.2.0-macos-arm64.tar.gz | `c60c34de16886e426a0f40bae6361c10a34734ca759419059c1bddf95039e499` |

## Delivery and Homebrew

GitHub reported an Actions/webhook incident during delivery; the tag event had not
started a workflow when these assets were published. The standard guarded release
helper promoted the already-verified Actions artifacts from the exact tagged
commit, then independently downloaded and verified public assets. No tag moved
and no differing asset was replaced. The pipeline remains configured for future
tag-triggered releases; a delayed duplicate build must match existing assets or
refuse publication. It cannot replace bytes or reset Latest on a public retry.
The redundant v0.1.1 retry was cancelled once GitHub allowed cancellation.

Homebrew formula commit `2dad7991fadedb7bef1faafaf74a285a6fcdf5e8` was pushed to ghaschel/homebrew-tap.
Only Formula/open-uharc.rb changed. Strict audit, local upgrade from 0.1.0 to 0.2.0, brew test,
version output and installed executable SHA-256 verification passed before push;
remote formula contents match the tested file. Installed binary hash:
`989f5fc7ece883b459a0c4c7ad29d2c2dfb1a224e99f1688587f74e1ea4d1ea1`.
The tap advanced directly to 0.2.0 while both 0.1.1 and 0.2.0 release assets remain
available. Latest is 0.2.0.

General rust.yml remains disabled_manually, has no push/PR triggers and its job is
false. Only release automation is enabled. The tap contains no workflows.
Raw successful/failed logs, native artifacts, source identities, download proofs,
review notes and RESUME.md remain under build/windows-taxonomy-releases/.
