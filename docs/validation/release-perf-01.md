# Task 1 — native release assets and Homebrew installation

Date: 2026-12-01. **Complete.** Implemented directly on `main`, as requested.
[Structured evidence](release-perf-01.json) records source/asset identities, checks,
remote publication state and log hashes. Tasks 2–9 have not started.

## Delivery

- [Open UHARC 0.1.0](https://github.com/ghaschel/open-uharc/releases/tag/v0.1.0) is a
  stable GitHub Release with a compiled macOS ARM64 archive and checksum file.
- [Homebrew formula](https://github.com/ghaschel/homebrew-tap/blob/46c42ac550a6290118680020bece9d836bffb053/Formula/open-uharc.rb)
  is published in the existing tap at commit `46c42ac550a6290118680020bece9d836bffb053`.
- Installed command: `/opt/homebrew/bin/uharc`, resolving to
  `/opt/homebrew/Cellar/open-uharc/0.1.0/bin/uharc`.
- The user explicitly approved making `ghaschel/open-uharc` public when its
  initial private visibility prevented unauthenticated Homebrew downloads.
- GitHub Actions remains disabled. No workflow changed or ran for this release.
  The supplied `HOMEBREW_TAP_TOKEN` action secret was neither read nor used.

```sh
brew install ghaschel/tap/open-uharc
brew test ghaschel/tap/open-uharc
uharc a -m3 -r archive.uha input-directory
uharc t archive.uha
uharc x -toutput-directory archive.uha
```

Open UHARC is the native Rust successor to `muharc`, keeping the `uharc` command.
Per the user's clarification, no conflict restriction or keg-only requirement
was introduced. Neither product was installed at preflight; other tap formulae
and existing uncommitted work were preserved.

## Release identity

| Item | Value |
| --- | --- |
| Tag/source | `v0.1.0` / `2c1cdeffff72c9bbf296c4242798f035347636a3` |
| Archive | `uharc-v0.1.0-macos-arm64.tar.gz` (709,002 bytes) |
| Archive SHA-256 | `c9d16967f129f90a63911a5900357cce7994ed0846525d4f7b790a509d35a1c0` |
| Executable | 1,435,360 bytes, Mach-O ARM64 |
| Executable SHA-256 | `7f3ec5e83fe833ff2bbbe1900e0aee0d25145505b5db927185e7782347999a42` |
| Toolchain | Rust 1.98.1, LLVM 22.1.8, SDK 27.2 |
| Deployment / tested system | Declared minimum macOS 11.0 / executed on macOS 27.2.1 ARM64 |
| Dynamic dependency | `/usr/lib/libSystem.B.dylib` only |

The executable is byte-identical to the final legacy/NEON acceptance binary.
Production Rust, dependencies, the existing deterministic packager and workflow
files are unchanged. This task establishes distribution and installation;
it does not claim a new performance gain or additional platform validation.

The archive contains `uharc` (0755), `README.md`, `FORMAT.md` and
`THIRD-PARTY-NOTICES.md` (0644). Every member was compared against the selected
binary or tagged source blob before publication. GitHub's downloaded archive,
its checksum file and all installed executable/document bytes match exactly.

## Local validation

| Check | Result |
| --- | --- |
| Ordinary release build | Passed |
| Package container/architecture/output-preservation tests | 3 passed |
| Metadata CLI tests | 9 passed |
| Rooted filesystem tests | 5 passed |
| POSIX metadata tests, including ACL and xattr restoration | 3 passed |
| Packaged executable: all eight modes, metadata on/off | 16 round trips passed |
| Packaged executable: modes, timestamps, xattrs, symlinks, hardlinks and empty directories | Passed |
| Fresh GitHub download: same mode/metadata matrix and metadata tree | 17 round trips passed |
| `brew audit --strict ghaschel/tap/open-uharc` | Passed |
| Ordinary public-URL Homebrew install | Passed |
| `brew test ghaschel/tap/open-uharc` | Create/test/extract and byte comparison passed |
| Installed executable: identity, docs, command resolution and metadata tree | Passed |

Each full artifact smoke matrix records 51 successful child commands. The
installed metadata-tree check records three more. Existing 731-case parity and
legacy acceptance are linked by the identical executable hash; those lengthy
benchmarks/parity runs were not repeated for unchanged production code.

## Review and corrected attempts

An independent reviewer found missing `-r` in new directory examples and
redundant Homebrew version/OS declarations. The example's omission of a nested
file was reproduced, then the corrected command restored both files. The strict
formula audit first reported the two metadata offenses and passed after their
removal. Package provenance was tightened to select a clean source commit before
packaging and compare every archived document against its tagged blob.

The system Python 3.9 helper lacked the newer tar extraction filter and macOS
`os.setxattr` support. The validation driver uses allowlisted regular-file
extraction and the system `xattr` tool; no Rust/package change was needed.
Completed mode checks were reused after verifying the same binary identity.

The first Homebrew installation returned 404 because the source repository was
private. Visibility was changed only after the user's explicit approval. The
subsequent standard Homebrew download/install passed; no authenticated cache
bootstrap or private download strategy was used. Unrelated Homebrew tap
warnings were left untouched. There are no deferred release-review findings.

## Checkpoints and resumption

`build/release-perf-01/RESUME.md` retains implementation/validation checkpoints,
commands, driver, summaries, logs, failed attempts, package identities and
remote-state records. The final package is in `dist/release-perf-01-0.1.0-final/`;
the earlier unpublished attempt is preserved separately. Source implementation
commits are `fff5d68` and `2c1cdef`; PR #3 had already been merged at `983b403`
before this task. The plan was brought onto main as `d51b307`.

Do not rebuild or replace published version 0.1.0 during resumption. Verify its
existing tag/assets and installed identity, then begin task 2 only when requested.
