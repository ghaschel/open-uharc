# Encoder optimization log

Golden rule: output must stay bit-exact with the legacy encoder. Every entry
below was checked with `bench/verify.py` (241 cases bit-identical to the
reference build, legacy parity 72/72) and timed with `bench/bench.py`. Only
changes with a 95% confidence interval clearly above 1.0 were kept.

Machine: 16 vCPU x86-64 VM (AVX-512 capable), GCC 15.3, production flags
(`-O3`, no `-march=native`). CPU time, median of repetitions, ABBA pairing.

## Final result (reference HEAD 7090a6f vs optimized)

Per file (25 files: legacy corpus, 1 MiB Silesia slices, WAV, BMP, 6 MiB
mozilla), 5 repetitions:

| Mode | Reference (s) | Optimized (s) | Speedup | 95% CI |
| :--- | ---: | ---: | ---: | :--- |
| `-m1` | 9.76 | 8.54 | 1.14x | [1.09, 1.21] |
| `-m2` | 11.49 | 9.92 | 1.16x | [1.12, 1.23] |
| `-m3` | 12.12 | 10.52 | 1.15x | [1.12, 1.19] |
| `-mx` | 37.28 | 28.05 | 1.33x | [1.30, 1.36] |
| `-mz` | 6.74 | 2.54 | 2.65x | [2.60, 2.74] |
| `-mw` | 1.41 | 1.41 | 1.00x | noise (untouched) |
| `-mr` | 0.45 | 0.52 | - | noise (runs of ~20 ms, untouched) |

Solid archive of the whole bench corpus + 6 MiB file, 3 repetitions:

| Mode | Reference (s) | Optimized (s) | Speedup | 95% CI |
| :--- | ---: | ---: | ---: | :--- |
| `-m1` | 17.30 | 15.09 | 1.15x | [1.09, 1.19] |
| `-m2` | 18.60 | 16.06 | 1.16x | [1.10, 1.23] |
| `-m3` | 20.13 | 17.17 | 1.17x | [1.11, 1.24] |
| `-mx` | 185.05 | 39.46 | 4.69x | [4.40, 5.14] |
| `-mz` | 7.70 | 2.81 | 2.74x | [2.66, 2.79] |

The `-mx` gain grows with the input size: the removed cost was quadratic.

## Accepted

### 1. PPM (`-mx`): incremental cache for the c08 LIVE replay
`src/ppm_legacy_cost.c`, `src/ppm_encode.c`, `src/ppm_legacy_cost.h`

Before each class-0 block cost evaluation, the c08 MRU machine was replayed
over the whole prefix `[0, st)` of the stream: O(n) per block, O(n^2) per
stream. The LIVE law only reads bytes below `st`, so the machine state at
`st` is a pure function of the prefix. The state reached at the last `st` is
cached and only `[cached_st, st)` is replayed. The cache is active only while
an encode pass has bound its input buffer; any other base pointer or a
backward move falls back to the full replay. `-DUHA_CHECK_C08_CACHE` builds
cross-check every cached state against a full replay (used on solid inputs).
Gain: 3.1x on `-mx` over 11 large targets, 4.7x on the solid corpus.

### 2. LZP (`-mz`): precomputed rank paths
`src/lzp.c`, `src/lzp_rank_paths.inc`

Emitting a match length runs an exhaustive DFS (`rank_find_path`) to find the
bit path leading to the target symbol, and the encoder ran it for every
candidate length down from the longest match. The search outcome depends only
on the target (start state, start result and depth are constants; `seen` is
ignored), so the 256 paths are a constant table generated from that very
function. `-DUHA_CHECK_RANK_PATHS` re-derives and compares the table.
Gain: Callgrind on `x-ray` -mz 7.3 G -> 1.1 G instructions; ~2.2x on -mz.

### 3. LZP (`-mz`): vectorizable literal cumulative sums
`src/lzp.c`

The cumulative-frequency walks for literals (direct context, exclusion
context, escape totals) were symbol-by-symbol loops with early exits. They are
rewritten as plain prefix/suffix sums with the excluded `prev` symbol
subtracted afterwards (identical integer results), which GCC vectorizes.
Gain: 1.20x on `-mz` (CI [1.15, 1.29]) on top of item 2.

### 4. ALZ (`-m1..-m3`): persistent length->distance table, partial clear
`src/alz.c`, `src/alz_priv.h`

`a3v_scan` cleared a 256-entry table on every call (once per scanned
position). It is now persistent in the encoder state and only the prefix that
could have been written (`[0, high-water]`) is cleared on exit, restoring the
all-zero invariant. Gain (leave-one-out): 1.14x total (m1 1.15, m2 1.11,
m3 1.17).

### 5. ALZ: inline 64-bit first-word compare in `uha_lcp`
`src/simd.h`

Most match-finder comparisons end within the first 8 bytes. One 64-bit word
is compared inline (little-endian GCC/Clang only); the dispatched SIMD routine
(AVX-512 / AVX2 / SSE2 / scalar, runtime-selected) is only called when that
word matches. Reads stay within `[0, max_len)`. Small but kept with item 4
(clear gain on m3, combined ALZ gain ~1.15x).

### 6. PPM: exclusion-aware prefix sum
`src/ppm_kernel.c` (`mix_prefix`)

Prefix sum below `sym` skipping excluded symbols was O(sym x nexcl). Now a
plain 16-bit prefix sum minus the frequencies of the distinct excluded symbols
below `sym` (mod 2^16, identical). Gain: 1.035x on `-mx` (CI [1.011, 1.064]).

## Bug fix (no output change)

`src/alz_live.c`: `a3_live_ws.out_costs` had 0x3200 entries while the tail
block evaluated by `a3_live_block_eval` can be up to 0x4AFF bytes long. The
overflow wrote into `kbuf/khist` and past the end of the heap allocation
(reported by AddressSanitizer in `-m1..-m3`, also present in the reference).
The array now has 0x4B00 entries. The overwritten buffers were always rebuilt
before use, so the output is unchanged (verified), but the heap corruption is
gone. All modes now run clean under ASan/UBSan on the test inputs.

## Rejected (measured as noise)

| Change | Area | Result |
| :--- | :--- | :--- |
| Direct `dist_to_bucket` computation instead of table walk | ALZ | noise |
| Software prefetch of BST child nodes | ALZ | noise |
| Persistent scratch buffers in `a3_live_*` | ALZ | ~1-2%, CI overlaps 1; also changed out-of-memory behavior |
| Branch-free (cmov) BST descent | ALZ | 1.004x, noise |
| Vectorized exclusion sum in `bm_known_map` | ALZ | 0.99x, noise |

## Profile notes / remaining opportunities

- ALZ: `a3v_scan` (binary-tree match finder, ~55-60% of time) dominates; the
  tree must evolve exactly as in the legacy encoder, which rules out cheaper
  match finders. `a3_live_eval_cm` (~12%) is next.
- PPM: the profile is flat after item 1 (top function ~8%). About 20-25% of
  `-mx` time is the decode-back self-verification in `encode.c`, which checks
  that every PPM stream round-trips. It does not affect the output; removing
  or making it optional is a policy decision, not done here.
- `perf` was not usable in the VM; profiles come from Callgrind and gprof.
