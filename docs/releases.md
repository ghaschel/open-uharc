# Native binary releases and Homebrew

Releases in [ghaschel/open-uharc](https://github.com/ghaschel/open-uharc/releases)
contain compiled executables. The initial version is `0.1.0`, matching the
workspace version, and targets `aarch64-apple-darwin` (Apple Silicon).

The binary archive is `uharc-v0.1.0-macos-arm64.tar.gz`. Its flat layout contains
`uharc` with mode 0755, plus `README.md`, `FORMAT.md` and
`THIRD-PARTY-NOTICES.md` with mode 0644. The companion `sha256sums.txt` checksums
the archive. The native runtime requires only the macOS libraries identified
by `otool -L`; it does not use the historical Windows executable or a wrapper.

The formula in [ghaschel/homebrew-tap](https://github.com/ghaschel/homebrew-tap)
installs those exact release bytes. Its source template is
[open-uharc.rb.tmpl](../templates/open-uharc.rb.tmpl). The formula uses
`:cannot_represent` because this repository documents reconstruction origins and
component licenses but does not declare one uniform project-wide SPDX expression;
it installs the existing third-party notices without replacing them.

## Install and test

```sh
brew install ghaschel/tap/open-uharc
brew test ghaschel/tap/open-uharc
uharc a -m3 -r archive.uha input-directory
uharc t archive.uha
uharc x -toutput-directory archive.uha
```

The formula requires macOS ARM64; the executable declares macOS 11 as its
deployment minimum. Native execution is validated on macOS 27.2.1; no older-system or Intel
execution claim is made. Open UHARC is the native Rust successor to `muharc`
and keeps the `uharc` command. To inspect the Rust executable unambiguously,
use the path printed by `brew --prefix ghaschel/tap/open-uharc`, followed by
`/bin/uharc`.

## Local release procedure

All validation and publication currently run locally. Keep repository Actions
disabled, do not dispatch the test workflow, and do not add tap or bottle CI.
The release procedure is based on the user's `muharc` release pipeline, adapted
to the native Rust package command.

1. Start from clean, current `main`. Check remote tags/releases, repository
   visibility and the workspace version. An unauthenticated Homebrew download
   requires a public asset; if the repository is private, settle the download
   approach with its owner before publishing. Do not change visibility silently. Use an unused tag `vVERSION`; never move an existing tag to different
   source. Finish and commit the release README, notices and template before
   packaging. Save that source SHA, Rust/SDK versions and an implementation
   checkpoint before building or running lengthy tests. Preserve unrelated work.
2. Build using the ordinary release profile and an explicit deployment target.
   Supply a new output directory for each release attempt:

   ```sh
   MACOSX_DEPLOYMENT_TARGET=11.0 cargo build --release --locked -p uharc-cli -p uharc-dev
   cargo test --locked -p uharc-dev --test package
   target/release/uharc-dev package --binary target/release/uharc \
     --target aarch64-apple-darwin --version 0.1.0 \
     --output dist/release-0.1.0
   ```

   Always pass `--version`: the packager's historical default is `0.6b.1`.
   Keep `package.json`, build/test logs and binary hashes in local evidence.
3. Extract the package into a fresh directory. Verify its checksum, executable
   mode, architecture (`file`), deployment target (`otool -l`) and dynamic
   dependencies (`otool -L`). Run create/test/extract with all eight compression
   modes, compare extracted bytes, and separately verify metadata on/off,
   executable modes, symlinks, hardlinks, empty directories and extended attributes.
   Run the existing local metadata tests for ACL and failure-path coverage.
4. Verify the packaged binary and each archived document against the selected
   clean source commit, then create an annotated tag for that commit. Push `main` and the explicit tag
   without force. Create a draft with the verified assets:

   ```sh
   gh release create v0.1.0 --repo ghaschel/open-uharc --verify-tag --draft \
     --title 'Open UHARC 0.1.0' --notes-file build/release-notes.md \
     dist/release-0.1.0/uharc-v0.1.0-macos-arm64.tar.gz \
     dist/release-0.1.0/sha256sums.txt
   ```

   Download into a fresh directory with `gh release download`, verify the
   checksums and exercise the downloaded executable. Upload only public archive
   assets/checksums; retain machine-specific logs/paths locally. For resumption,
   verify existing tag and asset hashes. Do not use `--clobber` to replace
   different released bytes.
5. Publish the verified draft so Homebrew can download its asset. A source commit
   outside main must remain a prerelease. Record the release URL and asset hashes.
6. Render `templates/open-uharc.rb.tmpl` with the exact version and archive SHA-256
   into `Formula/open-uharc.rb` in the existing tap checkout. Preserve all other
   formulae and any uncommitted work. Test the formula before pushing:

   ```sh
   HOMEBREW_NO_AUTO_UPDATE=1 brew audit --strict ghaschel/tap/open-uharc
   HOMEBREW_NO_AUTO_UPDATE=1 brew install ghaschel/tap/open-uharc
   HOMEBREW_NO_AUTO_UPDATE=1 brew test ghaschel/tap/open-uharc
   ```

   Recheck the installed executable's hash and a metadata-on round trip. Commit
   and push only the tested formula/README changes. Record its commit in the
   release validation report and verify the remote formula matches.
7. Save the completed validation report, mark task 1 complete and commit the
   checkpoint on main. Verify GitHub Actions is still disabled. A later binary
   change requires a new version and asset identity, not replacement of this
   release's executable.

The initial release evidence is [release-perf-01.md](validation/release-perf-01.md).
Additional architectures need their own executable validation before publication.
This procedure does not enable release automation.

## Native release automation (from 0.1.1)

The 2026-12-02 request supersedes the local-only Actions restriction above for
release delivery. `release.yml` builds Windows x64 (`x86_64-pc-windows-msvc`, static
CRT) and macOS ARM64 (`aarch64-apple-darwin`, deployment target 11). `rust.yml`
remains explicitly disabled, has no push/PR triggers, and has a disabled job.
Manual release dispatch validates/builds/packages/smoke-checks without publishing.
A new `vVERSION` tag matching Cargo.toml and reachable from main publishes both
native archives and combined `sha256sums.txt`, then verifies the Homebrew formula
installation before pushing the tap update. Never replace existing tags/assets.

Use the manual build as the pre-tag validation gate. The workflow checks exact
package members, source documents, binary architecture, Windows CRT imports,
checksums and native round trips from the extracted binary. Keep failed runs and
local checkpoints. The downloaded release assets are rechecked before publication.
For a tag retry, existing bytes must match; different assets are never clobbered.
`HOMEBREW_TAP_TOKEN` authorizes only the existing formula update job and is not
printed or included in assets. The initial 0.1.0 procedure remains historical.


## Modern CLI release (0.2.0)

`v0.2.0` keeps the two native release targets above and adds `create`, `extract`,
`list`, `verify`, contextual help, `self-test` and `--version`. Legacy commands and
archive codecs remain supported. Packaged-executable smoke checks exercise both
interfaces, all eight modes, metadata on/off, selection filters, flattening,
overwrite behavior and explicit source removal. The general Rust test workflow
remains disabled; full workspace tests run locally before release.

For a fresh release, update Cargo.toml, its workspace entries in Cargo.lock,
README links and docs/release-notes/vVERSION.md together. Push the committed
source, dispatch release.yml on main, and verify both native artifacts before
creating the new annotated tag. Keep build identities/checkpoints under build/.
