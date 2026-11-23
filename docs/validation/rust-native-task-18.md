# Task 18: Owned archive reader and portable metadata

The safe implementation is routed into production. Final removal of temporary `compat_*` storage adapters depends on the CLI replacement in Task 21; this is not a claim that all pointer protocols are gone.

Checked owned archive sections, byte-preserving names, passwords, SFX, modern/legacy codecs, CRCs, bounded metadata parsing and coverage validation replace the translated implementations. Four reader and five metadata tests pass debug/release. Twenty-six independently generated fixtures preserve the frozen C assertions. All 103 original 0.4 archives and the full 731-case frozen replay pass.

No codec performance claim is made for these changes. The Task14 PPM decode regression remains tracked for final acceptance. Evidence paths and SHA256 identities are in the companion JSON.

Boundary cleanup completed with Tasks 21–22: the owned CLI is now the production entry point; all private C allocation, pointer and global adapters are removed. See `build/parity/rust-native-22/source-audit.json` and the Task 21 full731-case replay.
