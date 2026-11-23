# Rust-native Task 16 — legacy basic codecs

Version 0.4 store, RLE, LZ78 and LZP now use safe owned core state. The old engine dec2/dec3 modules are removed, including their callback I/O and raw model allocations. Version, order, cumulative member lengths and input bounds are checked. A private archive bridge remains until Task 18.

All 40 original archives using these codecs pass integrity/extraction checks and match the independent C reference. Fifteen raw payload fixtures cover dictionary sizes, overlaps, run encoding, filter-transformed data, model rescaling and solid boundaries. Three tests pass in debug/release, with malformed/truncated input, independent concurrent instances, reset and consecutive mode changes. Core Clippy reports no new legacy diagnostics; the release CLI builds.

The full 103-archive run passes 89 cases. The other 14 are legacy PPM failures also reproduced in the pinned starting Rust executable; the C reference passes them. Task 17 must resolve these existing translation failures. They are not counted as successful parity. The first replay harness also retained a failed case's temporary directory; its corrected version reran every case and retains both reports.

[Detailed evidence and original archive identities](rust-native-task-16.json). Core payload provenance includes the independent C generator and verified source manifest. Git metadata remains untouched.
