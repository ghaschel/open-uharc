# Decoder optimization log

Golden rule: the decoded output must stay bit-exact. Every change below was
checked with `bench/dec_verify.py`: the optimized decoder reproduces the
reference decoder byte for byte (return code, sizes, member CRC status, FNV-1a
and CRC-32 of the whole payload) on all 324 archives (235 archives of the
decoder corpus + the 89 legacy UHARC.EXE 0.6b reference archives), the
legacy reference suite `tests/test_all.py` passes 89/89, and CLI extraction
of the decoder corpus gives 199/228 files identical to their originals with
0 new mismatches (the 29 others fail identically with the reference build,
see "Pre-existing issues").

Reference: commit 87a1e7f. Machine: 16 vCPU x86-64 VM (AVX-512 capable,
gVisor sandbox), GCC 15.3, production flags (`-O3 -flto`, no
`-march=native`). SIMD code uses SSE2 only (x86-64 base ISA, no runtime
dispatch needed); every SIMD kernel has a portable C fallback with identical
integer results.

## Tooling

| Tool | Purpose |
| :--- | :--- |
| `bench/make_dec_corpus.sh ENC [OUT] [JOBS]` | builds `bench/dec_corpus` with the C encoder: every bench corpus file x every mode (m0 mr mw mz mx m1 m2 m3), solid archive of the whole corpus per mode, dictionary-size / `-mm-` / password variants |
| `bench/build_dec.sh OUT [SRC_ROOT] [CFLAGS..]` | builds the CLI and the in-process harness of a source tree with production flags (`PGO=1`: profile-guided variant, evaluation only) |
| `bench/dec_harness.c` | decodes archives in-process (no file I/O in the timed region); prints rc, size, members, CRC status, FNV-1a, min/median time, CRC-32 |
| `bench/dec_verify.py BASE CAND [--cli UHARC]` | bit-exactness gate (see above) |
| `bench/dec_bench.py A B` | A/B timing: ABBA interleaving, per-group speedup with 95% bootstrap CI, GAIN / LOSS / noise verdicts |
| `bench/dec_ircount.sh A B ARCHIVES..` | deterministic instruction counts (callgrind) for small changes |

Measurement caveat: on this VM a single decode varies by up to +-15%
(A/A comparisons show per-file ratios between 0.80 and 1.20), CPU pinning is
not effective, and parallel lanes interfere. Results below therefore use few
lanes, several rounds, the minimum of the inner repeats, and are always
judged on the confidence interval of a whole group. Small changes are
additionally judged by exact instruction counts.

## Result (reference 87a1e7f vs optimized)

Quick set (13 inputs per mode: Silesia 1 MiB slices, 6 MiB mozilla, WAV,
BMP, records, source code, solid archive of the whole corpus), 5 rounds x 2
decodes, 2 lanes. Raw output: `bench/results/dec_quick_ref87a1e7f_vs_final.txt`.

| Mode | Reference (s) | Optimized (s) | Speedup | 95% CI | Verdict |
| :--- | ---: | ---: | ---: | :--- | :--- |
| `-m0` store | 0.003 | 0.003 | - | [0.95, 1.63] | noise (memcpy-bound, untouched) |
| `-mr` RLE | 0.039 | 0.034 | - | [0.96, 1.37] | noise (untouched) |
| `-mw` LZ78 | 2.69 | 0.46 | 5.9x | [5.04, 6.66] | GAIN |
| `-mz` LZP | 5.50 | 2.53 | 2.2x | [2.03, 2.41] | GAIN |
| `-mx` PPM | 14.73 | 11.89 | 1.24x | [1.13, 1.34] | GAIN |
| `-m1` ALZ | 3.86 | 2.16 | 1.79x | [1.59, 1.96] | GAIN |
| `-m2` ALZ | 3.95 | 2.32 | 1.70x | [1.59, 1.86] | GAIN |
| `-m3` ALZ | 4.11 | 2.46 | 1.67x | [1.58, 1.84] | GAIN |
| total | 34.87 | 21.86 | 1.60x | [1.53, 1.68] | GAIN |

Notable per-file results: `sao.1m` (star catalogue) ALZ 3.2x-4.0x, LZ78
5x-7x on every input, LZP solid archive 2.25x, PPM `image24.bmp` 1.5x.

## Accepted

### 1. Range decoder inlined, division-free binary decisions (all codecs)
The decoder primitives moved from `rangecoder.c` to `static inline`
definitions in `rangecoder.h`, so they are inlined into every codec loop.
Binary decisions use `floor(code / r) < p  <=>  code < r * p` (all products
fit in 32 bits) instead of a second division; corrupt-stream and edge cases
take the reference path, so the coder state is identical.

### 2. LZP (`-mz`): Fenwick prefix search and block-skipping escape search
The direct-context literal search replaced a linear walk over up to 256
symbols by an 8-step prefix search on the Fenwick tree the model already
maintains (top-down cumulative bounds are rewritten as a prefix search; the
excluded symbol is removed on the fly). The escape-context search gathers
the eligible weights once with 16-symbol block sums (SSE2) and skips whole
blocks. Fenwick rebuilds are linear. Build with `-DUHA_CHECK_LZP_FENWICK` to
cross-check every decision against the legacy walk.
Callgrind: `mozilla.1m` 1214M -> 418M Ir, `xml.1m` 309M -> 172M Ir.

### 3. LZ78 (`-mw`): hashed trie children
The decoder looked up a child node by walking the sibling list (the
dominant cost). A child hash table plus a per-node tail pointer, rebuilt on
dictionary reset, gives the same node and the same "last child" link.
`-DUHA_CHECK_LZ78_TRIE` cross-checks against the sibling walk. ~6x.

### 4. ALZ (`-m1..-m3`): SIMD literal model, fast plain match copy
Known/unknown context sums and the escape selection of the byte model use
SSE2 kernels with 16-symbol block skipping; Fenwick rebuilds are linear.
When the multimedia side model is off, matches are copied in a tight loop
(memcpy when there is no wrap and no overlap) and the byte history is set
from the last bytes, which is the exact final state of the per-byte loop.

### 5. PPM (`-mx`), second batch: 1.20x on the mx group, CI [1.13, 1.31]
Raw output: `bench/results/dec_ppm_batch2.txt` (commit 293e0d6 vs this batch).
* `novel_workctx_contribution`: the 256-symbol masked sum is one SSE2 pass
  (16-bit lanes, the legacy arithmetic is modulo 2^16) plus the distinct
  excluded symbols absent from the context.
* Record copies (20 and 32 bytes) use `memcpy`: the byte loops were not
  vectorized because every `uint8_t` store may alias the model pointers.
* `ppm_fenwick_mixsearch`: the "alive" flags are equivalent to
  `excl[i] >= base_node`, so each step is one branch-free masked sum.
* Match finder: the backward 64-byte match length is computed 8 bytes at a
  time (XOR + count leading zeros), reading only bytes the legacy loop reads.
Instruction counts vs 293e0d6: `mozilla.1m` -18%, `image24.bmp` -18%,
`osdb.1m` -11%, `xml.1m` -10%.

## Rejected

| Change | Result | Reason |
| :--- | :--- | :--- |
| Profile-guided build (`make pgo`, GCC `-fprofile-use`, trained on the reference archives) | mx 1.01x [0.94, 1.10], RLE 0.76x (LOSS) | no confirmed gain; `bench/results/dec_pgo_eval.txt` |
| SSE2 multimedia predictor accumulators (ALZ `mm_slot_update`) | -3.5% Ir on audio, timing 1.047x [1.004, 1.092] | below the 1% minimum-gain threshold |
| Alternative flag sets (`-O2`, `-fno-tree-vectorize`, function/loop alignment, branch alignment) | +-50% swings on single PPM files in both directions | code-layout effects, not reproducible across code versions |

PPM is sensitive to code layout on this machine: an unrelated change can
move single-file `-mx` timings by up to ~1.4x. Group verdicts with CIs and
instruction counts are used to avoid keeping layout accidents.

## Pre-existing issues found (not caused by the optimizations)

The decoder corpus is produced by the C encoder. 34 of its archives do not
round-trip with the reference decoder either (identical output from both
builds): most `-mw` archives of large inputs, `ooffice.1m` (Win32
executable: same wrong CRC for m1/m2/m3/mz, which points at the EXE filter
path) and a few multimedia `-mz`/`-mx` cases. The list is in
`bench/results/dec_verify_final.txt`. The legacy reference archives
(UHARC.EXE output) all decode correctly.

## Remaining profile (where time goes now)

* PPM: flat profile, no function above ~8% (binary-class contexts, d390
  mixing, record updates); branch/latency bound rather than instruction bound.
* ALZ multimedia (WAV/BMP/x-ray): multimedia predictor and byte-model
  Fenwick updates, ~1000 instructions per byte with a long dependency chain.
* LZP: escape-context descent and model updates.

## Round 2 (reference a3be4d0): UHARC 0.4 decoders, PPM memory latency

### Verification scope

`bench/dec_verify.py` now checks 428 archives: the 235 archives of the
decoder corpus, the 89 legacy UHARC.EXE 0.6b reference archives and 104
native archives from other encoders (`bench/ext_corpus`, fetched by
`bench/fetch_ext_corpus.sh`: 103 UHARC 0.4 BETA archives covering every 0.4
method, the EXE/media filters, multimedia modes, dictionary sizes and
passwords, plus `D3X.UHA`, a native 0.6 multi-file archive). Every change of
this round reproduces the reference decoder byte for byte on all 428
archives (all of them also round-trip against their own CRCs), the legacy
suite `tests/test_all.py` passes 89/89, and the C encoder output (which shares
the PPM model code) is byte-identical to the reference encoder on the
`corpus/input` files for `-mx`, `-m3` and `-mz`.

### Tooling added

| Tool | Purpose |
| :--- | :--- |
| `bench/fetch_ext_corpus.sh [OUT]` | fetches the native UHARC 0.4 / 0.6 archives into `bench/ext_corpus` |
| `bench/dec_common.py` | shared archive sets, passwords, version/codec groups (`v4:ppm`, `v6:alz2`, ...) and the quick set |
| `bench/dec_harness -I ARCHIVE..` | header-only mode: version, order, codec family and size of each archive |
| `bench/dec_bench.py --sets dec,ext,legacy --groups v4:lzp,...` | group timing now split by format version and codec |
| `bench/dec_abpair.py A B ARCHIVES.. [--reps N]` | paired, interleaved single-lane timing: median per-archive ratio, bootstrap CI over the pairs, GAIN / LOSS / noise verdict |

`dec_abpair.py` was added because group timings with parallel lanes still
swing by up to +-10% on this VM. An A/A run gives per-archive medians within
about +-4% and an overall CI about +-5% wide; a change is kept only when the
whole CI is above 1.

### Result (reference a3be4d0 vs round 2)

Quick set of every version/codec group, 3 rounds x 2 decodes, 3 lanes
(`bench/results/dec_quick_round2_refa3be4d0_vs_final.txt`):

| Group | Reference (s) | Optimized (s) | Speedup | 95% CI | Verdict |
| :--- | ---: | ---: | ---: | :--- | :--- |
| 0.4 LZP | 1.288 | 0.482 | 2.67x | [2.10, 2.96] | GAIN |
| 0.4 ALZ m1 | 0.336 | 0.110 | 3.05x | [2.39, 3.18] | GAIN |
| 0.4 ALZ m2 | 0.208 | 0.143 | 1.46x | [1.06, 1.99] | GAIN |
| 0.4 ALZ m3 | 0.555 | 0.378 | 1.47x | [1.41, 1.59] | GAIN |
| 0.4 PPM | 4.574 | 4.005 | 1.14x | [1.08, 1.25] | GAIN |
| 0.6 PPM (`-mx`) | 12.06 | 10.02 | 1.20x | [1.08, 1.23] | GAIN |
| 0.6 ALZ / LZP / LZ78 / RLE / store | | | 0.89x-1.05x | | unchanged code |

The 0.6 ALZ, LZP, LZ78, RLE and store decoders were not modified in this
round: their instruction counts are identical to the reference (for example
`x-ray.1m -mz` 503,639,369 vs 503,639,370 instructions), and the paired
timing of the LZP group is 0.98x [0.93, 1.01], i.e. noise. The 0.89x group
value of `v6:lzp` in the table run is code-layout/VM noise.

Paired timings of the whole round on single archives (`dec_abpair.py`, 7
pairs each): `sao.1m -mx` 1.34x, `audio16.wav -mx` 1.14x, `mozilla.1m -mx`
1.10x, UHARC 0.4 `full -mx` 1.13x, `full -mz` 2.61x, `full -m3` 2.59x,
`full -m1 -mm+` 1.40x, `filt_exe -mz` 2.46x; overall 1.35x [1.31, 1.39].

### Accepted

#### 6. Shared SIMD kernels for 256-symbol escape models (`src/simd_kernels.h`)

Masked 256-entry sums (sum of the weights of the symbols not yet seen,
optionally writing the masked weight vector) and descending escape searches
that skip whole 8-symbol blocks with one comparison of the block sum. SSE2
with portable C fallbacks giving identical integer results. Used by the
three changes below.

#### 7. UHARC 0.4 LZP and ALZ escape decoding (`uha04_dec3.c`, `uha04_dec5.c`)

The 0.4 core-3 (LZP) symbol decoder and the core-5 (ALZ) `d5v_cost` /
`d5v_sym` paths summed and searched the 256 escape weights one symbol at a
time. They now use the masked SIMD sum and the block-skipping descending
search; the search reads the same weights in the same order of significance,
so the selected symbol and the range-coder bounds are unchanged.
Instruction counts: `v04_full_m3_mmoff` 776.8M -> 503.2M,
`v04_full_mz_mmoff` 857.1M -> 508.0M, `v04_full_m1_mmon` 633.4M -> 564.2M.

#### 8. UHARC 0.4 PPM escape decoding (`uha04_dec4_ppm.c`)

Escape decoding uses a masked weight vector with the block search; two
per-symbol clears of scratch tables whose entries are always written before
being read were removed. -5.8% instructions on the two profiled archives.

#### 9. UHARC 0.6 PPM `novel()` (`ppm_kernel.c`)

Same masked-vector / block-search rewrite of the novel-symbol path:
-10.4% instructions on `sao.1m`, -0.5% on `mozilla.1m`.

#### 10. UHARC 0.6 PPM next-symbol prefetch (`ppm_post.c`): 1.11x [1.06, 1.15]

The cache-miss profile of `-mx` is dominated by a few random table reads
(bc1 level records, rec1/rec2 records, match-finder hash tables, the
last-symbol ring): together more than half of the L1 data misses.
Their addresses depend only on the rolling context, which is final
at the end of `ppm_post_symbol_maintenance`. `ppm_prefetch_next()` issues
prefetches for all of them there, so the misses overlap with the model
updates of the current symbol instead of stalling the next one. Prefetches
have no architectural effect, so the output is unchanged by construction.
Paired timing (9 pairs, 6 archives): 1.11x [1.06, 1.15]; up to 1.22x on
`osdb.1m`.

### Rejected in round 2

| Change | Result | Reason |
| :--- | :--- | :--- |
| Branch-free 8-bit Fenwick update in the 0.6 PPM model (8 unconditional read-modify-writes instead of the data-dependent loop) | 0.96x (min of 5, 6 archives) | the extra stores cost more than the removed mispredictions |
| Branch-free 0.6 PPM bc1 predecode (exact reciprocal table instead of the division) and branch-free bc1 record update | 0.96x | same; the reciprocal table was exhaustively checked but the version was slower |
| Next-symbol prefetch in the 0.4 PPM decoder + hoisted bounds check of the exclusion loops | 1.00x [0.96, 1.06] | no confirmed gain: the 0.4 PPM decoder is instruction bound (about 1,700 instructions per byte) |
| SSE2 candidate scan in the 0.6 ALZ multimedia model (`alz_side.c`) | not confirmed | no gain beyond noise |

### Remaining profile

* 0.6 PPM: still flat; the largest single items are branch mispredictions in
  the bc1 level selection and the Fenwick update loops (data dependent,
  branch-free versions were slower), then the per-symbol record updates.
* 0.4 PPM: instruction bound; most time is in the emulated-address table
  accessors of the reconstructed legacy code.
* 0.6 LZP: the hash/pair tables are read immediately after their address is
  known, so prefetching has no lead time without speculative decoding.
