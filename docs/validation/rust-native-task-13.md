# Task 13: owned PPM probability model

The core owns PPM frequency tables, record arrays, dictionary/history, predictor state and per-instance byte-class workspace. Allocation uses fallible reusable vectors; partial initialization is released by Rust ownership. Reference-generated tables are immutable, with source hashes verified against the frozen C index.

240 independent C context/rescaling signatures pass in debug and release. An 8,192-symbol reference stream also matches encoded bytes, decoded symbols and every recorded cost/SSE result in both profiles. The safe exclusion-weight regression remains covered. Isolation/reset/error recovery tests include 1 KiB and 32 MiB dictionaries.

16 frozen archive payloads are pinned for Tasks 14–15. Production PPM entry points still use the old implementation until those tasks integrate the core; this checkpoint makes no whole-engine isolation claim. Unused core helpers are being wired in the following tasks. Evidence and exact fixture provenance: [JSON record](rust-native-task-13.json). No commit attempted.
