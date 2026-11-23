# Rust-native Task 17

Owned Rust models now decode all supported legacy 0.4 families. The old engine legacy decoder directory has been removed; core forbids unsafe code. The temporary archive allocation adapter remains until archive and CLI migration.

All 63 independently pinned raw payloads (45 ALZ, 18 PPM) pass. All 103 original archives pass CLI testing and extraction, with extracted tree hashes compared against the independently built C reference. This includes the 14 PPM failures present in the starting Rust implementation. The final report is `build/parity/rust-native-16-17/archives-owned-complete.json`.

Independent C witnesses cover model initialization, adaptation/rescaling, exclusion coding, deferred prices, record collisions/replacement, text transforms, length decoding, indexed orders, multimedia prediction, and history. Debug and release checks pass, including malformed/truncated streams, reset/reuse and concurrent instances. There are no legacy Clippy diagnostics. Fixture provenance and report hashes are recorded in [the machine-readable report](rust-native-task-17.json).

The modern PPM decoding performance regression recorded in Task 14 still needs final acceptance investigation. This checkpoint does not claim whole-engine reentrancy or completion of the redesign.
