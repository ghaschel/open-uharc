# Encoder performance bench

Upstream tools for evaluating encoder speed. Several helpers assume Linux/GNU
tools (`taskset`, `nproc`, GNU `touch`, or Valgrind); they are retained for future
benchmark work and are not part of the default macOS build or test command.

For speed-only changes, exact output comparisons help prevent unintended
compression changes. Compression-ratio experiments intentionally change output
and instead require lossless extraction and the intended decoder compatibility.
A speedup is only retained when the timing harness shows a real gain, not noise.

## Workflow

```sh
# 0. One-time: build the extended corpus (downloads the Silesia corpus once,
#    ~68 MB, cached in bench/.cache) and set reference mtimes.
bench/make_corpus.sh
touch -d '2026-09-23 00:35:44 UTC' corpus/input/*   # GNU touch; reproducible metadata

# 1. Build the reference (unmodified) encoder and the candidate.
bench/build.sh /tmp/uh_base          # from a clean checkout of the reference
bench/build.sh /tmp/uh_cand          # from the working tree

# 2. Bit-exactness gate (hard requirement).
bench/verify.py /tmp/uh_base/linux/uharc /tmp/uh_cand/linux/uharc

# 3. Timing (A = reference, B = candidate).
bench/bench.py /tmp/uh_base/linux/uharc /tmp/uh_cand/linux/uharc \
    --modes m1,m2,m3,mx,mz,mw,mr --files all --reps 7

# Optional: deterministic instruction counts (valgrind), useful as a hint
# for micro-optimizations; timing remains the acceptance criterion.
bench/ircount.sh /tmp/uh_base/linux/uharc /tmp/uh_cand/linux/uharc m2 dickens.1m
```

## Tools

| Tool | Purpose |
| :--- | :--- |
| `make_corpus.sh` | Builds `bench/corpus/`: `corpus/input/*`, 1 MiB slices of the 12 Silesia files (text, XML, executables, databases, medical images, ...), a 6 MiB slice of `mozilla` (larger than the default 4 MiB dictionary) and synthetic 16-bit WAV / 24-bit BMP samples (`gen_media.py`). |
| `build.sh OUT [CFLAGS]` | Builds a variant with the production flags into `OUT/linux/uharc` (extra flags allowed, e.g. `-DUHA_CHECK_C08_CACHE`). |
| `verify.py BASE CAND` | Compares `arc[39..]` of every archive produced by the candidate with the baseline: every corpus file x every mode (`m0 mz mx m1 m2 m3 mr mw`), switch variants (`-md16/256/1024/64`, `-mm-`, `-pw`, `-ph-`), the large file, and one solid archive of the whole corpus per mode. Then runs `tests/test_parity.py` against the legacy reference archives. Baseline outputs are cached per baseline binary hash. |
| `bench.py A B` | A/B timing on CPU-pinned lanes, ABBA-interleaved repetitions, child CPU time from `wait4`. Per mode: `sum(median A) / sum(median B)` with a 95% bootstrap confidence interval. Verdict `GAIN` only when the CI lower bound exceeds `1 + --min-gain` (default 1%). `--solid`, `--solid-only` and `--large` add the whole-corpus solid archive and the large files. |
| `ircount.sh A B MODE FILES` | Callgrind instruction counts (exact, reproducible). |

## Notes

- Timing noise on virtual machines is large (about +/-10% per run). Use at
  least 7 repetitions for small effects; the bootstrap CI accounts for it.
- The archive trailer stores DOS timestamps. Keep input mtimes consistent for
  the benchmark's whole-trailer comparisons (`make_corpus.sh` sets them on its
  corpus). `tests/test_parity.py` excludes timestamp attributes, so its current
  checks no longer depend on checkout mtimes.
- See `bench/OPTIMIZATIONS.md` for the log of accepted and rejected changes.
