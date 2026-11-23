# Task 20: Owned POSIX and Windows filesystem integration

The safe implementation is routed into production. Final removal of temporary `compat_*` storage adapters depends on the CLI replacement in Task 21; this is not a claim that all pointer protocols are gone.

POSIX uses owned file descriptors, component-relative no-follow traversal, inode alias tracking and temporary fresh-inode publication. Capture/apply/verify preserve binary xattrs, ACLs, hardlinks, timestamps, flags and per-field diagnostics. Five filesystem and three metadata tests pass debug/release. CLI metadata14, directory14 and extraction-path suites pass. The host volume rejects non-UTF-8 names with EPERM; the test verifies that same failure rather than silently rewriting names.

Windows uses owned file handles, parent handles that deny replacement, Unicode paths, ordinal alias checks, junction rejection, atomic publication, named streams, bounded security descriptors and timestamp readback. Two portable Windows rule tests execute on macOS; two native Windows integration tests compile but await Windows execution. Windows MSVC, Linux x86_64/ARM64 and Intel macOS compile checks pass using locally built standard libraries because installed cross targets were unavailable. This is compilation evidence, not runtime coverage.

No codec performance claim is made for these changes. The Task14 PPM decode regression remains tracked for final acceptance. Evidence paths and SHA256 identities are in the companion JSON.

Boundary cleanup completed with Tasks 21–22: the owned CLI is now the production entry point; all private C allocation, pointer and global adapters are removed. See `build/parity/rust-native-22/source-audit.json` and the Task 21 full731-case replay.
