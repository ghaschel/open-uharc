# Windows metadata backend

The Windows backend is implemented in
[`crates/uharc-engine/src/platform/windows/`](../crates/uharc-engine/src/platform/windows/).
Its native runtime tests require Windows. The recorded development runs are on
macOS and do not establish a Windows preservation guarantee.
[Rust CI](../.github/workflows/rust.yml) is configured to build and test with
stable Rust on native Windows, Linux and macOS runners; configuration alone is
not evidence of a passing Windows run. GitHub Actions is currently disabled for
all branches; see the [hosted automation policy](development.md#hosted-automation).

## Implemented scope

The backend uses strict UTF-8/UTF-16 conversion and wide Windows APIs for paths,
directory enumeration, archive I/O and command-line arguments. Extended absolute
paths avoid the Win32 `MAX_PATH` limit, within the separate legacy UHA member-name
and payload-size limits.

It captures and restores regular files, directories, supported relative symbolic
links, hardlink relationships, creation/access/modification timestamps, read-only,
hidden, system, archive and not-content-indexed attributes. Named `$DATA` streams,
including empty/binary streams, `Zone.Identifier`, and directory streams, have
separate metadata records. Streams are never interpreted as ordinary member paths.

The security record named `win32.owner-group-dacl.v1` contains a self-relative
security descriptor scoped to owner, primary group and discretionary ACL. It
preserves the protected/unprotected DACL distinction. SACL auditing and mandatory
integrity-label restoration are outside this initial record's scope; they are not
silently represented as a complete Windows security backup. Ordinary archives do
not request `SeSecurityPrivilege` merely to capture their DACLs. Native execute
access is part of the DACL; Windows has no POSIX executable attribute.

Owner/group changes are requested only when the current SID differs. A denied
owner, ACL, attribute, stream or timestamp operation is reported individually.
After the complete tree has been restored, a separate verification pass reads
back timestamps, supported attributes, owner/group/DACL and named-stream bytes.
Verification stream reads suppress access-time updates on their handles. Loss,
denial or a readback mismatch causes an incomplete-metadata result, not a success
claim.

## Extraction and replacement

Extraction rejects unsafe path components, DOS device names, colon injection,
trailing-dot/space aliases, case aliases and existing short-name aliases. Parent
directories are opened without following reparse points and their handles remain
open during each rooted operation. New file contents and new links are prepared
under a temporary name in the destination directory and published by handle only
after successful creation/writing. A failure retains the old destination, and
replacing an existing hardlink does not truncate or change its external inode.
Read-only existing destinations may reject replacement; their read-only bit is
not cleared on a shared inode.

Symbolic links are created after regular data. Targets that are absolute or escape
the extraction root are retained in the archive but refused on restoration.
Symlink creation can require Developer Mode or the appropriate privilege. The
backend rejects junctions, mounted-volume links, cloud placeholders and unknown
reparse tags rather than traversing them. It does not replay arbitrary reparse
data. Source reading also rechecks file identity, size and modification time so
replacement or same-size edits between capture and reading fail explicitly.

Security-descriptor offsets, SID lengths, ACL sizes and ACE boundaries are checked
before passing archive data to Windows security APIs. Directory security is
applied through a handle opened with `MAXIMUM_ALLOWED`, for which Microsoft
documents that `SetSecurityInfo` does not propagate ACEs into children. The final
readback pass checks each entry after all parent changes.

## Explicit limitations

POSIX ownership/modes, POSIX ACLs and foreign extended attributes have no exact
mapping in this backend and are reported as unsupported. Storage allocation,
sparse layout, NTFS compression, EFS ciphertext, change time, object IDs, native
NT extended attributes and filesystem-filter state are not reproduced. The
backend reports storage-specific attribute flags it cannot restore. Other target
filesystems can lack streams or timestamp precision; operation failures and
readback differences remain visible.

## Windows checks

[`crates/uharc-cli/tests/windows_metadata.rs`](../crates/uharc-cli/tests/windows_metadata.rs)
covers Unicode names, timestamp precision,
supported attribute bits, protected DACLs, file/directory named streams, hardlink
identity, external-hardlink replacement safety, relative/dangling/cyclic
symlinks, existing junction parents, rejected source junctions, and failed
replacements retaining the prior destination. Only tests whose fixture requires
symlink privilege skip when that privilege is unavailable. Running the suite on
a non-Windows host compiles out the tests and is not Windows validation.

On a native Windows host:

```sh
cargo test --locked -p uharc-cli --test windows_metadata
```

The workflow also runs the common metadata CLI tests, format bounds tests and
codec round trips. Its Linux and macOS jobs include the standalone POSIX backend
regressions.

References: [file rename information](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-file_rename_info),
[security restoration](https://learn.microsoft.com/en-us/windows/win32/api/aclapi/nf-aclapi-setsecurityinfo),
[symbolic-link creation](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-createsymboliclinkw),
[stream enumeration](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-findfirststreamw),
and [timestamp restoration](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-setfiletime).
