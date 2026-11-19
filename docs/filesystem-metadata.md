# Filesystem metadata

Metadata preservation is enabled by default in the native CLI. It uses a
versioned extension inside the archive; no sidecar files or tar step are needed.
The codecs and ordinary compressed file payload remain unchanged. The complete
archive grows by the compressed metadata block and has an updated header flag.
See [the format specification](metadata-format.md).

```sh
uharc a -m3 -r+ archive.uha input-directory
uharc t archive.uha
uharc x -tnew-output-directory archive.uha
```

Use `--metadata=off` (alias `--legacy`) when creating an archive for a legacy
workflow. On extraction it skips attribute restoration, while still validating
the extension and reconstructing its directories and links. Source links cannot
be silently flattened into legacy files. Creation of symbolic links requires
preserved paths (`-pr`, `-pf`, `-pe`, or the default selected by `-r+`). Flattening
or lowercasing selected links during extraction is rejected because it can
change what they reference.

Empty directories are included by default; `-ed-` omits empty branches. A quoted
`*.*` retains the native literal-dot interpretation. Use a directory or `*` for
all names, including extensionless executables. The input directory `.` and a
prefix stripped with `-pe` do not assign metadata to the extraction root itself.

## Platform support

| Information | macOS | Linux | Windows |
| --- | --- | --- | --- |
| Regular contents and explicit directories | Supported | Supported | Supported |
| POSIX modes, executable bits, numeric UID/GID | Native | Native | Stored as foreign metadata; no invented ACL mapping |
| Access/modification times | Nanoseconds where filesystem supports them | Nanoseconds where filesystem supports them | Native 100 ns precision |
| Creation/birth time | Captured/restored | Captured when available; restoration reported unsupported | Captured/restored |
| Symbolic links | Literal targets, including dangling links | Literal targets, including dangling links | Native file/directory links, subject to privileges and target restrictions |
| Hardlinks | Identity preserved among extracted names | Identity preserved among extracted names | Identity preserved on supported volumes |
| Extended attributes | Native xattrs, including resource forks | Native xattrs, including POSIX ACL xattrs | Foreign xattrs retained in archive, reported unsupported |
| ACL/security | Native extended ACL | Access/default ACL via xattrs | Owner, group and DACL security descriptor |
| Named streams | Foreign streams retained, reported unsupported | Foreign streams retained, reported unsupported | Stream names and bytes captured/restored |
| Native flags/attributes | Supported semantic flags | Supported semantic flags | Read-only, hidden, system, archive, not-content-indexed |

These are implementation capabilities, not claims that every filesystem or
privilege configuration supports every operation. macOS ARM64 is exercised
locally. Linux and Windows have CI jobs and dedicated tests; their runtime
results must be checked on those systems before declaring those ports verified.
The [Windows backend notes](windows-metadata.md) describe its native API scope
and the configurations that still need execution on Windows.

Foreign native metadata stays in the `.uha` archive. Extracting to another OS
does not invent equivalent ACLs or convert arbitrary named streams to xattrs.
Recompressing that extracted tree cannot recover foreign fields that its
filesystem did not represent; retain the original archive for a return trip.

## Results and limits

Exit status 0 means the requested operation completed without reported metadata
loss. Status 2 means the archive was saved or contents were extracted, with
explicit metadata limitations. Other nonzero statuses indicate errors, invalid
archives, unsafe destinations, failed links, or cancellation. `-d0` suppresses
routine progress, not errors and metadata warnings. Repeated metadata warnings
are capped on screen; the final counts remain visible.

Extraction reads metadata back after the whole tree is restored. This catches
protected attributes that an OS silently changes, attributes it adds, timestamp
rounding, and permission differences. macOS may add `com.apple.provenance` and
can restrict `com.apple.macl`; no attempt is made to remove OS-managed attributes
to conceal differences. Quarantine values are preserved directly rather than
discarded or rewritten deliberately.

Numeric ownership may need elevated privileges or may identify different users
on another machine. ACL principals may likewise be unavailable. Unix `ctime`,
inode numbers, allocation layout, and filesystem-internal representation are not
restorable file metadata. Linux birthtime is recorded when available but cannot
generally be set; extraction reports that limitation. Reading source contents
or traversing directories may update source access times.

Windows junctions and unknown reparse types are rejected rather than traversed.
SACL/audit policy, EFS raw backup, arbitrary reparse blobs, cloud placeholders,
NT extended attributes and storage-specific compression/sparse layout are not
implemented. macOS `com.apple.decmpfs`/compressed-file representation and Linux
policy flags requiring special creation-time handling are not replayed onto
ordinary decompressed contents. Unsupported requests remain visible.

The existing UHA payload limit is still 4 GiB. The extension is bounded to 256 MiB
both stored and decoded, including resource forks and named streams. Passwords
protect the metadata even with `-ph-`, using a separate stream derived from the
legacy password mechanism. CRCs detect corruption; this is not authenticated
encryption or a modern password-security upgrade.

## Compatibility and extraction safety

Original UHARC 0.6b ignores the extension and can extract ordinary core files;
it cannot restore the extra metadata, symlinks or empty directories. Archives
containing only directories/links have zero core files and require the native
reader. Do not rely on an old self-extractor to restore the extension.

The native reader validates version, bounds, checksums, member coverage, paths
and link references before writing anything. Archive-controlled parent paths
cannot traverse existing symlinks/reparse points. Files are written to fresh
inodes and published by rename, so overwriting a hardlink does not truncate
another name's data. Backend checks reject destination name aliases instead of
merging distinct archived names silently. Symbolic links are created after file
contents. Directories receive final metadata after their children.

The move command keeps sources when capture or archive writing is incomplete.
It rejects selecting its output as an input and checks source identity and
modification time before deletion. This is not a filesystem snapshot; avoid
concurrent writers when archiving a changing tree.
