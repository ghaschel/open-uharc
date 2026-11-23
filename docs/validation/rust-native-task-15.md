# Rust-native Task 15 — PPM encoder

The safe core now owns PPM encoding, text classification/transformation, match prediction, block detection and class-cost selection. Production archive creation uses it; the old engine encoder, shared PPM modules and raw PPM layouts are removed. Private archive allocation adapters remain until Tasks 18–19.

Sixteen frozen payloads match exactly. All 79 selected PPM archives match after established creation-time normalization and pass integrity testing and extraction. Eight independent C witness sets pin all five class costs, class selection, three block scans and text-transform fingerprints. Debug/release tests cover malformed input, reset, reuse, independent concurrent instances and dictionary/order changes; the progress regression passes. No new PPM Clippy diagnostics remain (six earlier LZP warnings are separate).

| Compression workload | Starting Rust median | Owned PPM median | Starting / owned RSS |
| --- | ---: | ---: | ---: |
| Mixed corpus, 12 MiB | 5.0697 s | 3.0014 s | 106.1 / 85.7 MB |
| Mozilla prefix, 630 kB | 0.4038 s | 0.2335 s | 30.9 / 30.8 MB |

One excluded warm-up and four alternating sequential samples per executable; every archive checked against frozen C bytes outside timing. The old production encoder also decoded its own result; removing that duplicate work contributes to the measured reduction. These are local observations, not a language-level speed claim. Light source/file inspection overlapped the large run; the final isolated matrix repeats these measurements. The initial medium warm-up exposed a benchmark input timestamp mismatch; its corrected run uses the pinned timestamp and a separate report. The Task 14 decoder slowdown remains open for final profiling.

Raw evidence, identities, limitations and samples: [rust-native-task-15.json](rust-native-task-15.json). Protected Git metadata was not modified.
