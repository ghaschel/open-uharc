# Task 14 — safe PPM decoder

Production PPM extraction uses the owned core decoder. The translated engine decoder was removed. Dictionary matching, the literal cascade, multimedia prediction, byte-class state, text transforms and block promotion use checked slices and per-instance storage. Core still forbids unsafe code. The temporary archive allocation boundary remains private until Tasks 18–19; the old encoder remains for Task 15.

Validation: all 16 pinned independent payloads pass; the three decoder tests and two state tests pass in debug and release. Cases cover text-to-byte promotion, solid boundaries, multimedia, Mozilla's exclusion regression, truncated input, malformed streams, reset/reuse and concurrent independent instances. All 79 selected frozen PPM archives test and extract to their original hashes. The existing all-mode progress/payload regression also passes.

Performance was measured in isolated sequential processes, one excluded warm-up and four alternating samples, with extracted hashes checked outside timing. The initial 12 MiB corpus result was about 8% slower. After removing unnecessary model writer state and inlining the small entropy adapter, final results were:

| Extraction | Starting seconds | Owned seconds | Change | Owned peak MiB |
|---|---:|---:|---:|---:|
| mx | 2.0533 | 2.1632 | +5.4% | 54.6 |
| mozilla-medium | 0.1812 | 0.1880 | +3.8% | 25.6 |

This remains a measured regression, not a speedup. The implementation preserves checked model transitions and replaces the legacy prefetch/raw-access path with safe accesses; these changes are candidates for profiling, not a demonstrated attribution. Task 27 must revisit the complete benchmark matrix after integration. Both rounds remain saved under `build/parity/rust-native-11-15/ppm-decode-bench*`.

The 79-case extraction report precedes style cleanup; final core release witnesses and the all-mode integration regression cover the cleanup. The final benchmark records the later executable hash. No Git metadata was changed. Runtime evidence is macOS ARM64 only.
