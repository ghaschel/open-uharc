# Upstream review — 2026-11-26

Compared the original upstream reference with current upstream `main`, then
checked the changes against the current Rust performance worktree. This is a
source review: no implementation changes, new benchmarks or codec test runs.

**Result:** the major compatibility additions are already incorporated. There
are useful remaining optimization candidates in UHA02 and UHA04 decoding.
There are no new modern ALZ/LZP/PPM encoder changes in this upstream interval.

## Revisions and comparison method

| Reference | Commit |
| --- | --- |
| Our original upstream starting point | `9aa314bb53cb986f2ff4ae32d76199cf55920f4a` |
| Upstream `main`, checked on 2026-11-26 | `dde87c26501855069580ea44359b00519f9e4eaf` |
| Upstream latest commit date | 2026-11-22, packaging version 0.6b.3 |
| Upstream revision already used for our UHA02/UHA03 implementation | `dde87c26501855069580ea44359b00519f9e4eaf` |

The histories diverge: GitHub's comparison reports 20 commits ahead and 13
behind, with merge base `adb19100a3a413afd38247c61292740267410642`.
Older commits also appear under different hashes with matching subjects.
A merge-base comparison consequently includes changes already present in our
starting snapshot. This review compares the complete endpoint trees and Git
blob hashes instead of interpreting that commit count as new work.

The actual endpoint difference is **187 added, 20 modified and 2 removed files**.
Of those, **16 added and 10 modified files are under `src/`**. All 16 additions
are UHA02/UHA03 modules. The modified source files are the container, crypto,
dispatch, public header and CLI integration plus five UHA04 files. The two
removed files are historical benchmark write-ups.

The modern ALZ, LZP, PPM, LZ78, RLE, range-coder, CRC, filter and encoder source
blobs are unchanged between these two upstream snapshots. Earlier upstream
claims about prefetching, SIMD, lookup tables and release-mode PPM checks are
therefore not newly added improvements since our starting revision.

For the detailed review, 134 cached upstream source files were verified against
the current remote Git blob hashes; none differed. All ten modified pre-existing
source files were also fetched at the original revision and directly diffed.
[The audit data](upstream-review-2026-11-26.json) records changed paths, identities,
local implementation hashes and fixture matches.

## What upstream added and what we already have

| Upstream change | Current Rust status | Action |
| --- | --- | --- |
| [UHA02 support](https://github.com/seb3773/uharc/commit/e7740025c1f888b82e70e4f66a7c2d4f57bcfa7f): header/tables, combined model, executable restoration | Implemented and independently validated on 48 originals | Retain our implementation; inspect the remaining performance mechanisms below |
| [UHA03 support](https://github.com/seb3773/uharc/commit/f48e159c0a83aa386a4f1d72ed9e588fe29b3b8b): codecs, password handling, dispatch and corpus | Implemented, including PPM; 68 original archives validated | No second port needed |
| Early-format SFX discovery, version-aware listing, filters and UHA03 encrypted tables | Present in Rust's archive reader, dispatch and tests | No missing general feature identified in these integration changes |
| Direct memory decoding and fixed-width state | Rust already decodes from/to slices and uses owned, fixed-width model state | Do not bring back C callback adapters or emulate C `long` arithmetic |
| New original legacy archives | All 32 UHA02, 68 UHA03 and 68 UHA04 upstream archive blobs match local files | All 168 additions are already available locally; our full legacy acceptance corpus has 219 originals |
| Benchmark scripts, documentation and packaging bumps | Our workflow is Cargo/Rust and preserves independent timing/validation evidence | Keep version-specific references; no need to import Python/shell packaging or enable CI |

The Rust acceptance counts above are recorded results from
[final campaign acceptance](codec-performance-15.md), not tests rerun for this
review. Matching archive blobs establishes that the upstream fixtures are
present, not additional execution coverage.

The UHA03 method 78/79 fixture gap remains deferred. Current upstream does not
add new valid original fixtures beyond the set we already have. Method 80 and
SFX still have the derived checks described in our acceptance report.

Keep our independently validated UHA02 directory interpretation: the earlier
[legacy audit](codec-performance-13.md#independent-sources-and-one-c-correction)
found that the C facade misinterprets interleaved directory indices in 12
archives. An upstream implementation is a useful reference, not an instruction
to replace behavior already established by original input trees.

## Candidates worth implementing experimentally

### 1. UHA04 PPM: calculate cost totals without building a temporary row

Upstream's [PPM/ALZ optimization commit](https://github.com/seb3773/uharc/commit/61bf5f8132cf77d5eda420c46981720a7c7dadac)
adds a direct frequency-price path that subtracts excluded mass, rather than
walking a generic address-based representation. It also adds model prefetching.

Our [legacy PPM cost path](../../crates/uharc-core/src/decoders/legacy04/ppm/coding.rs)
already uses owned frequency planes, so most C address simplification is
irrelevant. However, `symbol_price` still calls `novel_weights`, constructing a
256-element masked row even though it only needs a total.

We already have a safe Rust
[`novel_excluded_mass` helper](../../crates/uharc-core/src/shared/probability.rs),
used by [modern PPM costs](../../crates/uharc-core/src/shared/ppm/cost.rs).
Applying that mechanism to the legacy cost-only query is a narrow first
experiment. Preserve duplicate exclusions and 16-bit wrapping, and retain the
row-producing helper for actual symbol decoding.

**Potential benefit:** less temporary stack work and fewer scans during legacy
PPM decoding. Final UHA04 PPM testing took 6.3% more time than the frozen C
reference, so this is a relevant gap. No speed improvement for this proposed
change has been measured. The earlier modern PPM gain does not predict the
legacy gain.

### 2. UHA02: buffered arithmetic input and batched run updates

The [UHA02/UHA04 LZP optimization commit](https://github.com/seb3773/uharc/commit/5f4c1999affd26e570be45d095e1269c7257667e)
contains portable mechanisms in addition to SSE2:

- A 64-bit input reservoir and bulk range normalization, with a scalar tail
  path that preserves the original end-of-input behavior.
- Cached exact reciprocal division for hot model totals.
- Batched repeated-symbol model updates when the literal context remains
  stable, stopping at every rescale boundary.
- Contiguous dictionary fills for suitable byte runs.

Our [UHA02 decoder](../../crates/uharc-core/src/decoders/legacy02/model.rs)
still reads and normalizes one bit at a time, performs ordinary interval
divisions, and loops over the remaining run's model updates. The 16-group
probability layout is already present in
[`legacy_probability.rs`](../../crates/uharc-core/src/decoders/legacy_probability.rs),
so adopting that layout again would add nothing.

**Potential benefit:** reduce work in the existing UHA02 bottleneck. The final
three combined-model controls take 26.4–28.0% more time than our separately
built current-upstream C reference on macOS ARM64. SSE2 is inactive on that
host, so the gap cannot be attributed to SSE2 alone. This makes the portable
reader/update mechanisms worth testing, but does not establish which one
causes the gap.

Try the buffered reader first, run batching separately, and reciprocal caching
last. The C reciprocal table has 32,768 eight-byte entries (256 KiB per decoder):
measure its memory/cache cost, rather than assuming multiplication is always
better than division. Keep explicit zero-total/span rejection and bounded tails.

### 3. UHA04 LZP: replace the large cumulative tree with 16 group totals

The same upstream commit replaces each context's 256-word Fenwick table with
16 suffix totals, retaining the 256 raw symbol frequencies. Our
[UHA04 LZP](../../crates/uharc-core/src/decoders/legacy04/lzp.rs) still stores both
256-word arrays for each of its 330 contexts.

The calculated reduction in cumulative-table storage is
`330 × (256 − 16) × 2 = 158,400 bytes`, or **154.7 KiB**. That is a 93.75%
reduction in this table, not in the whole decoder or process RSS. A compact
layout could improve cache behavior and offers a basis for later vector work.

Upstream uses SSE2 for group search/update and provides a scalar fallback. A
safe scalar Rust version should be measured first on Apple Silicon. It may
trade a tree walk for more linear work and is not guaranteed to improve speed.
Preserve exclusion handling, zero-frequency plateaus, rescaling and member
boundaries. Our existing UHA02/03 group representation is useful groundwork,
but its always-positive counts and exclusion rules differ from UHA04 LZP.

### 4. UHA04 ALZ: specialize plain match copying

Upstream's PPM/ALZ commit avoids updating the four-byte history after every
copied byte in its eligible plain match path. It derives the final history from
the last four copied bytes. It also simplifies 32-bit arithmetic and buffered
output; Rust already has the latter benefits through wrapping integer
operations and direct output slices.

Our [legacy ALZ token path](../../crates/uharc-core/src/decoders/legacy04/alz/mod.rs)
still sends every copied byte through `emit` and `history`. A dedicated plain
group path could copy overlap-safe spans and update final history/window state
once. Multimedia groups require their predictor updates and must retain those
per-byte semantics.

**Potential benefit:** fewer branches and repeated history updates during
legacy ALZ extraction. This is unrelated to modern `-m1/-m2/-m3` encoding.
Validate short distances, overlapping repetitions, dictionary wrap, short
matches, output-end behavior and transitions between plain and multimedia
groups before accepting a timing result.

### 5. SIMD scans and model prefetching: a later, separate experiment

The new upstream code includes SSE2 frequency operations, an E8/E9 byte scan
for UHA02 executable restoration, and prefetch hints for UHA04 PPM/LZP contexts.
Our UHA02 executable scan is scalar and these explicit prefetch paths are absent.

SSE2 targets x86; the current acceptance host is ARM64. Start with safe,
vectorizable Rust loops and the portable algorithm changes above. Explicit
ARM SIMD/prefetch would need a suitable safe abstraction and its own platform
measurements while preserving the core's `forbid(unsafe_code)` policy. C's
reported x86 gains are not estimates for the M3 Max.

## Benchmark implication and suggested order

The current README correctly compares against a **frozen C reference**. Its
UHA04 timings do not measure these later upstream UHA04 optimizations. UHA02/03
already use the separate current-upstream reference because the frozen C does
not support those versions.

Before judging the candidates, retain the existing frozen baseline and add an
explicit current-upstream comparison for UHA04. The pinned legacy reference
binary built during task 13 already contains that code and can be reused after
checking its recorded identity. Do not replace the frozen binary or rewrite
historical benchmark results.

Suggested implementation order:

1. Add the current-upstream UHA04 comparison to the local benchmark evidence.
2. Test the narrow UHA04 PPM cost-only change using our existing safe helper.
3. Test UHA02 bulk input/normalization, then stable-context run batching.
4. Test UHA04 LZP group tables for speed and memory.
5. Test UHA04 ALZ plain match copying.
6. Consider reciprocal caching, SIMD and prefetch only with updated profiles.

Use the affected independent originals, focused arithmetic/overlap/truncation
checks, and serial alternating release timings with CPU, RSS and correctness
verification. No new performance percentage is claimed by this review. Broader
modern ALZ encoding work will require our own profiling and design; the inspected
upstream interval supplies no new encoder implementation to import.

GitHub Actions remain disabled. This review does not change production sources,
dependencies, build flags, existing reference binaries or repository automation.
