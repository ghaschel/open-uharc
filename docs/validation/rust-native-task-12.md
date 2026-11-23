# Task 12: owned ALZ encoding

ALZ levels 1–3 now use safe, instance-owned search trees, parser state, literal/multimedia scoring, and range output in `uharc-core`. The engine ALZ implementation and its mutable scratch globals have been removed. A private archive allocation bridge remains until Tasks 18–19.

All 168 selected frozen option/archive cases pass byte comparison and test/extract. The initial replay found four level-1/2 mismatches; the pending-literal drain needed the reference lazy-decision guard. The four cases pass after that correction, and solid fixtures for both levels now cover it directly.

21 frozen payload fixtures and two encoder tests cover exact bytes, instance isolation, reset and recovery after invalid member boundaries. Encoder, decoder and range tests pass in debug/release; the all-mode engine progress/payload test passes. Its failure also exposed a renderer bridge that ignored metadata pause; the bridge now preserves that pause and names ALZ/PPM stages. Only six pre-existing LZP Clippy style warnings remain.

Compression measurements, four alternating samples after excluded warmups, same pinned input and normalized comparison against the frozen C archive after every run:

| Workload | Starting Rust | Owned encoder |
| --- | ---: | ---: |
| m1 | 1.8238 s | 1.7176 s |
| m2 | 2.1471 s | 2.1326 s |
| m3 | 2.4511 s | 2.4496 s |
| m3-32m-mozilla | 19.0909 s | 19.0710 s |

These local timings are broadly comparable. Some samples overlapped unrelated compilation/testing, so small differences are treated as noise; final acceptance repeats the full matrix in isolation. Raw CPU/RSS samples, binary identities and replay evidence are preserved in [the machine-readable record](rust-native-task-12.json). No commit attempted; protected Git metadata and prior work are preserved.
