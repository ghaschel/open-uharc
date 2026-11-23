# Task 11: owned ALZ decoding

Implemented safe ALZ extraction for levels 1–3 with owned token, literal, match and multimedia state, bounded input/output and reusable dictionary storage. Removed the engine decoder implementation; a private archive allocation bridge remains until Task 18.

19 frozen payload witnesses cover all levels, overlap, dictionary wrap, multimedia, and solid member rebuilds. Four ALZ tests cover those fixtures, malformed/truncated streams, invalid distances, escape limits, failure recovery and concurrent independent instances. They pass in debug and release. The shared range decoder retains its checked threshold to avoid redundant division; its five tests and existing LZ78/LZP tests pass in both profiles.

All 168 selected frozen ALZ archives passed test/extract through the owned decoder. After performance changes, the focused payload tests and four measured extraction workloads passed again. The encoder is unchanged; compressed-output replay belongs to Task 12.

The first safe implementation was slower. Separating literal exclusion into the existing vectorizable kernel and retaining the checked range threshold resolved that regression. Cache-warm native macOS ARM64 CLI extraction, four alternating samples after excluded warm-ups, same C-generated archive for both binaries:

| Workload | Starting Rust | Owned decoder | Time change |
| --- | ---: | ---: | ---: |
| m1 | 0.3439 s | 0.3287 s | -4.4% |
| m2 | 0.3443 s | 0.3296 s | -4.3% |
| m3 | 0.3472 s | 0.3257 s | -6.2% |
| m3-32m-mozilla | 1.1699 s | 1.0910 s | -6.7% |

Every benchmark extraction was checked against input SHA-256 hashes. Timings are local measurements, not a cross-platform guarantee. Raw timing/RSS samples and immutable fixture provenance are in [the machine-readable record](rust-native-task-11.json). Normal production code remains `#![forbid(unsafe_code)]` in core. Existing archive/platform ownership and ALZ encoding remain assigned to later tasks. No commit attempted; existing changes preserved.
