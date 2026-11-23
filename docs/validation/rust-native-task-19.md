# Task 19: Owned archive writer and assembly

The safe implementation is routed into production. Final removal of temporary `compat_*` storage adapters depends on the CLI replacement in Task 21; this is not a claim that all pointer protocols are gone.

The writer consumes typed member slices and explicit encoder/path/password/directory options, serializes wire fields explicitly, and propagates finalization errors. Twenty independent C writer fixtures match exactly, including all path modes, source directory provenance and empty payloads. Four writer tests pass debug/release; full731 replay and CLI progress/empty/timestamp checks pass. Old codec allocation bridges and the duplicate Windows writer are deleted.

No codec performance claim is made for these changes. The Task14 PPM decode regression remains tracked for final acceptance. Evidence paths and SHA256 identities are in the companion JSON.

Boundary cleanup completed with Tasks 21–22: the owned CLI is now the production entry point; all private C allocation, pointer and global adapters are removed. See `build/parity/rust-native-22/source-audit.json` and the Task 21 full731-case replay.
