# macOS application bundles

The native CLI now preserves bundle metadata directly, including executable
permissions, symlinks, empty directories, extended attributes/resource forks,
ACLs and timestamps. A versioned extension stores that information inside `.uha`.
See [cross-platform support and limits](filesystem-metadata.md).

From `local-inputs/`, use the intact original bundle and a fresh output. The
Rust executable, built with `cargo build --release --locked -p uharc-cli`
from the checkout root, is `../target/release/uharc`:

```sh
../target/release/uharc a -m3 -md32768 -mm+ -r+ ROSilicon-preserved.uha ROSilicon-original.app
../target/release/uharc t ROSilicon-preserved.uha
../target/release/uharc x -trestored-native ROSilicon-preserved.uha
/usr/bin/codesign --verify --deep --strict restored-native/ROSilicon-original.app
```

The output directory is created by extraction. This needs a new archive: metadata
that was omitted from an older archive cannot be reconstructed from its file
bytes. Avoid `*.*` for complete bundles because extensionless files remain excluded.

## Historical C verification on 2026-11-19

A fresh direct archive/extraction of the intact ROSilicon bundle restored all
1,825 regular files, 13 symlinks, and 31 directories including the bundle root.
Every regular-file SHA-256, link target, mode, UID/GID, modification time, birth
time, and native flag matched. All original extended-attribute values matched,
including quarantine. `codesign --verify --deep --strict` passed. The app was not
launched, re-signed, or stripped of quarantine.

The validated ALZ `-m3 -md32768 -mm+` archive is 61,328,467 bytes for
404,050,514 regular-file bytes, including the metadata extension. Compression
took 104.577 seconds. This is a direct-file archive, so it is not a controlled
compression-ratio comparison with the earlier tar workflow.

macOS added `com.apple.provenance` to 1,868 child entries. That prevents an exact
clone of the complete xattr set, despite preserving every original value.
Extraction verifies the completed tree and reports metadata differences with
status 2. The [report](validation/native-metadata-roundtrip.json) was retained
when generated archives and restored test copies were removed. Its paths describe
the original validation run; the user bundles/archives now live in `local-inputs/`.
Access time is not compared after hashing because reading contents can update it.
Neither original bundle nor existing user archive was overwritten.

## ROSilicon diagnosis

The compared original bundle contains 1,825 regular files and 13 symbolic
links. The extracted bundle contains 1,814 regular files and no symbolic links.
Every surviving regular file has the same SHA-256 hash as its original.

The 11 missing regular files have no dot in their basenames. They include
`Contents/MacOS/ROSilicon`, `_CodeSignature/CodeResources`, `PkgInfo`, and
several Wine helpers. Their combined size is 3,986,794 bytes. The missing link
targets account for another 80 bytes of logical size, exactly explaining the
3,986,874-byte difference shown by Finder. Thirty-one surviving files also
changed from mode `0755` to `0644`.

The native wildcard matcher treats `*.*` as requiring a literal dot. This
behavior is retained by request. Use a directory with `-r+`, or quoted
`"ROSilicon.app/*"`, to include extensionless files. The Wibo patch instead
implements Windows' all-names interpretation of `*.*`. Six CLI regression cases
exercise literal-dot selection, all-name inputs, extension filters, exclusions,
Unicode paths and extraction masks. File selection and metadata preservation
are separate concerns.

## Legacy-compatible tar alternative

For a workflow that must use the original Windows extractor, package an
uncompressed PAX tar and compress that single file with `--metadata=off`.
The original extractor then recovers the tar; macOS tar restores its contents.
This changes input layout and compression behavior compared with direct files.

```sh
/usr/bin/tar --format=pax --mac-metadata -cf ROSilicon.tar ROSilicon-original.app
../target/release/uharc a --metadata=off -m3 -md32768 ROSilicon-bundle.uha ROSilicon.tar
../target/release/uharc x -trestored ROSilicon-bundle.uha
/usr/bin/tar --mac-metadata -xpf restored/ROSilicon.tar -C restored
```

The earlier tar round trip preserved all file hashes, links and modes, but tar
changed quarantine values on 1,869 entries and macOS added provenance on 1,868
children. Direct native metadata restoration preserves the original quarantine
values; OS-added provenance is still reported as a difference.
