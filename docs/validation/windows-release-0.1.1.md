# Native Windows release 0.1.1

Published 2026-12-02 from annotated tag `v0.1.1`, source
`42b01268ae78476bf76d7cd2ba88f7e68e1011f1`. Existing command syntax is unchanged.

- [Release](https://github.com/ghaschel/open-uharc/releases/tag/v0.1.1)
- [Windows x64 ZIP](https://github.com/ghaschel/open-uharc/releases/download/v0.1.1/uharc-v0.1.1-windows-x86_64.zip)
- [Native validation run](https://github.com/ghaschel/open-uharc/actions/runs/46937411866)
- [Tagged workflow](https://github.com/ghaschel/open-uharc/actions/runs/46938510386)

Windows uses Rust 1.98.1, x86_64-pc-windows-msvc and static CRT on windows-2025.
Its imports are ADVAPI32.dll, KERNEL32.dll, api-ms-win-core-synch-l1-2-0.dll,
bcryptprimitives.dll and ntdll.dll; no MSVC redistributable is required. The unsigned
executable is native Windows code. macOS ARM64 is built on macos-15 with deployment
target 11. Neither result claims validation on the friend's own PC or every OS version.

Each native package passed 81 CLI invocations: help, then all eight methods with
metadata on/off, create/list/test and two extracts into a shared destination.
Independent input bytes and nested Unicode/spaced paths must match after extraction.
The verifier checks the exact archive member allowlist, architecture, permissions
on tar members, document bytes against Git, checksums and clean source provenance.
Local validation passed 287 workspace tests (two existing child fixtures ignored),
five release-helper tests, formatting and the packaged macOS smoke. The existing
acl_init unit-fixture declaration warning remains unrelated to these changes.

| Asset | SHA-256 |
| --- | --- |
| uharc-v0.1.1-windows-x86_64.zip | `39f48ae65a883f396b11f75bc4d55a36295c293ebed0b6d787d5bb80c4ac27cf` |
| uharc-v0.1.1-macos-arm64.tar.gz | `f4abbb469ab63a6e53cef402d93ba123697ba4248d9482103e075278f915ef0f` |

The first native run built working executables, but cross-host verification caught
Windows CRLF conversion of the three bundled documents. A real Git checkout with
core.autocrlf=true reproduced it; narrow .gitattributes rules fixed it. Both the
original run46936214634 and corrected run46937411866 artifacts/logs are preserved.

The redundant tag-run macOS job waited for a hosted runner. To deliver the requested
Windows build, the same guarded release helper promoted the already validated
Actions artifacts from the exact tag commit. Public downloads, archive/binary
hashes and remote tag identity were then verified. No asset or tag was replaced.
The tag-run macOS job was cancelled by GitHub after waiting for provisioning.
Its failed-job retry was delayed by the Actions incident and was explicitly
cancelled once GitHub allowed cancellation. The rebuilt Windows archive differs
from the already-published artifact, so the immutable publication check would
refuse it. The tap advanced directly to the subsequently tested 0.2.0 release;
this 0.1.1 release and its downloaded asset identities remain unchanged.

Repository Actions is now enabled specifically for release delivery as requested.
The general rust.yml workflow remains disabled_manually, has no push/PR triggers,
and its job is disabled in source. The tap has no workflows. This supersedes the
older global Actions restriction for releases only.

Raw logs, original/corrected artifacts, smoke manifests, source identities and
resumable verification scripts are in build/windows-taxonomy-releases/. The
native-0.1.1-lf-release-verified.json checkpoint proves the public assets above.
The second release will have a distinct source/tag and preserve this release.
