# Codec performance task 2: ALZ match search

Date: 2026-11-24. **Complete.** Retain a bounded eight-byte comparison in ALZ's binary-tree match search. Keep the existing table layout; the separate node-pair representation was slower in screening and was removed.

The retained production change is confined to `crates/uharc-core/src/shared/alz/search.rs`. It compares in-bounds immutable slices using little-endian `u64` words, identifies the first differing byte with XOR/trailing zeros, and finishes with a scalar remainder. The existing padded end-of-input comparison remains intact. There are no added allocations, dependencies, unsafe operations or build-profile changes. Search depth, dictionary size, traversal, match choices, recent-distance comparisons and tie breaking are preserved.

## Paired release measurements

Both final comparisons use eight alternating measured pairs plus one excluded warmup per executable and operation. Each comparison has four workloads and 144 child runs including warmups; the two comparisons ran sequentially, after builds, profiles and correctness tests stopped. These are ordinary release CLI binaries, without instrumentation.

The first three inputs are twelve one-MiB Silesia prefixes. The last is all 51,220,480 Mozilla bytes with a 32-MiB dictionary. A negative percentage means less elapsed time, not the same percentage increase in throughput. Results describe this host and these inputs.

### Against the immediately preceding Rust build

| Workload | Previous creation s | Candidate creation s | Wall-time change | CPU-time change | Extraction wall-time change |
| --- | ---: | ---: | ---: | ---: | ---: |
| ALZ fast | 1.96486 | 1.81799 | -7.5% | -7.5% | +1.2% |
| ALZ normal | 2.41825 | 2.28882 | -5.4% | -5.4% | -0.2% |
| ALZ best | 3.18868 | 2.79796 | -12.3% | -12.3% | +0.0% |
| ALZ best, full Mozilla / 32 MiB | 19.90496 | 18.32891 | -7.9% | -7.8% | +1.2% |

The retained change reduces creation time by 7.5%, 5.4% and 12.3% on the mixed fast/normal/best workloads, and 7.9% on full Mozilla. CPU-time changes closely track wall time. Fast, best and full Mozilla improve in all eight pairs; normal improves in six, with the other two below 1% slower. The initial two-pair full-Mozilla screen was nearly flat, so it was insufficient to establish the large-input gain; all raw screening and final samples are retained.

The decoder is unchanged. Extraction is a control: its small differences do not establish a decoding optimization. The large-dictionary result is kept separate from the mixed-input gains; this change does not establish a universal ALZ speedup.

| Workload | Previous creation range s | Candidate creation range s | Pairs with lower candidate creation time |
| --- | ---: | ---: | ---: |
| ALZ fast | 1.90502–2.18597 | 1.75077–1.90035 | 8/8 |
| ALZ normal | 2.30630–2.74296 | 2.13359–2.43344 | 6/8 |
| ALZ best | 2.81729–3.44821 | 2.50523–3.03887 | 8/8 |
| ALZ best, full Mozilla / 32 MiB | 17.37136–20.61634 | 16.63220–19.46793 | 8/8 |

### Against the frozen C executable

These are fresh C/candidate pairs, not percentages derived from an older run. Candidate medians differ between the Rust and C comparisons because they were measured separately.

| Workload | C creation s | Rust creation s | Creation time change | C extraction s | Rust extraction s | Extraction time change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| ALZ fast | 2.02463 | 1.73634 | -14.2% | 0.38401 | 0.35255 | -8.2% |
| ALZ normal | 2.33847 | 2.13388 | -8.7% | 0.38987 | 0.35178 | -9.8% |
| ALZ best | 2.66709 | 2.42886 | -8.9% | 0.39117 | 0.35136 | -10.2% |
| ALZ best, full Mozilla / 32 MiB | 16.94434 | 16.23126 | -4.2% | 1.30269 | 1.15916 | -11.0% |

The C comparison describes the accumulated Rust implementation. Only the comparison against the preceding Rust executable attributes a change to this task. Other compression families were not rebenchmarked by this ALZ-only change; their latest complete matrix remains [task 1](codec-performance-01.md).

### Memory and compressed size

| Workload | Creation RSS MiB, previous Rust → candidate | Creation RSS MiB, C → candidate | Extraction RSS MiB, previous Rust → candidate | Archive bytes, all builds |
| --- | ---: | ---: | ---: | ---: |
| ALZ fast | 133.57 → 132.91 | 139.74 → 132.91 | 26.14 → 26.16 | 4,164,105 |
| ALZ normal | 134.34 → 136.25 | 140.43 → 132.89 | 26.09 → 26.11 | 4,114,519 |
| ALZ best | 122.15 → 122.27 | 128.31 → 120.80 | 26.08 → 26.08 | 4,089,113 |
| ALZ best, full Mozilla / 32 MiB | 605.16 → 603.64 | 622.58 → 607.03 | 100.80 → 100.81 | 14,467,287 |

RSS is measured per child. The retained change does not alter heap allocation sizes or lifetimes; observed RSS variation is reported, without claiming a memory optimization. All benchmark archive sizes, normalized hashes and extracted-input hashes match. Raw CPU/wall/RSS samples, ranges, warmups and child commands are retained in the [JSON evidence](codec-performance-02.json).

## Why this experiment

[Task 1's baseline profile](codec-performance-01.md) ranked ALZ search first: coarse inclusive sampled search spans were about 63–85% of the instrumented encoder, with tree insertion nested inside search. These are ranking estimates, not disjoint CPU shares. Its initialization/reset spans averaged approximately 1.72 ms, 0.74 ms, 0.60 ms and 9.10 ms for the four workloads. That evidence did not justify changing allocations or reset behavior.

A new isolated baseline histogram measured comparison lengths separately from the stage timers. Counts below are per encode; the saved counters contain one warmup and one measured encode. Tree extension is the number of equal bytes beyond the prefix already known by the tree traversal, not the total match length.

| Workload | Tree comparisons per encode | Mean additional equal bytes | Zero extension | Extension below 8 bytes |
| --- | ---: | ---: | ---: | ---: |
| ALZ fast | 52,599,060 | 3.55 | 41.8% | 92.8% |
| ALZ normal | 83,515,018 | 4.05 | 40.9% | 91.4% |
| ALZ best | 141,537,422 | 4.50 | 36.1% | 90.3% |
| ALZ best, full Mozilla / 32 MiB | 692,163,840 | 3.62 | 52.0% | 91.3% |

Recent-distance comparisons that passed the cheap filters numbered 2.43, 2.56, 2.91 and 10.19 million per encode, much fewer than tree comparisons; their mean lengths were 2.83, 2.74, 2.62 and 5.49 bytes. That loop remains unchanged. The actual-input and padded-node counters are separate; only a tiny fraction of visited nodes use the padded path, which remains scalar.

Most extensions are short. The word experiment therefore tests removing repeated byte-comparison branches as well as processing long equal runs; histogram counts alone do not prove which generated instruction or branch effect causes a gain. Exact counts and independently checked profile outputs are preserved. Instrumented elapsed times are not used as speedup evidence.

## Experiments retained and rejected

The bounded-word candidate was first screened against the scalar Rust binary with two pairs. The second experiment changed the existing flat `Vec<u32>` tree to `Vec<[u32; 2]>` while keeping the same total table size and update order, on top of the word candidate. This isolated the representation change from the comparison change.

| Workload | Word comparison vs scalar, screening time change | Node pairs vs word comparison, screening time change |
| --- | ---: | ---: |
| ALZ fast | -6.5% | +7.7% |
| ALZ normal | -13.3% | +5.6% |
| ALZ best | -11.0% | +1.9% |
| ALZ best, full Mozilla / 32 MiB | -0.6% | +1.9% |

Two pairs are screening evidence, not the retained gain estimate. The node representation worsened all four creation medians and offered no allocation-size benefit, so it was discarded. Its source, hashes, raw measurements and successful decision-equivalence checks remain in the evidence. The final source and rebuilt executable exactly match the screened word-only candidate.

## Correctness and scope

- **290/290 selected frozen ALZ cases pass**: 143 expanded, 104 gate and 43 corpus cases, selected from actual `-m1`/`-m2`/`-m3` options. This covers all levels, dictionaries, disabled matching, multimedia, encryption, tail and member boundaries, and large/solid inputs.
- **580 Rust decoder checks pass** across frozen C archives and candidate archives, each tested and extracted against independent expected trees. This is not a claim that the C decoder was separately run. Normalized archive equality permits only creation date/time and the dependent header checksum to differ; codec payloads match exactly.
- A standalone Rust differential harness compared **1,260 traces, 5,069,716 scan decisions and 3,474 complete search-state snapshots** against the original scalar search. It covers five input patterns, three levels, three dictionary sizes, lookahead, repeated scans, skipped positions, recent-distance changes, ties, wrap and tails. Every match tuple and state snapshot agrees. The rejected node representation independently passed the same checks.
- **17 focused tests pass in debug and 17 in release**: two new comparison tests plus fifteen existing ALZ encoder/decoder/state tests. New tests cover lengths 0–255, eight alignments, every first-difference position with rotating differing bits and known prefixes, overlapping windows, short tails, unequal slice lengths and repeated periods.
- Workspace Clippy with warnings denied, workspace formatting and whitespace checks pass. The core remains safe Rust. The retained source and executable hashes are checked against the measured artifacts.
- The other 441 frozen cases were not replayed: this edit affects only ALZ encoder comparison. A full replay remains part of final campaign acceptance. No Windows/Linux or big-endian runtime result is implied by these macOS ARM64 checks.

## Identity and reproduction

Starting revision is `9a9606fff37aab08201fc015e123b4d64e3e2734`, on local `perf/codec-throughput`. Host: macOS 27.2.1 ARM64, Rust 1.98.1 / LLVM 22.1.8, thin LTO and one codegen unit. CPU model was not freshly queried because the sandbox disallowed it. The frozen C binary was not rebuilt or replaced.

| Executable | SHA-256 |
| --- | --- |
| previous_rust | `34c33cdedf484984044413954e496caca5653760069c9195e9066940fb97e6eb` |
| retained | `55551ae6964814c59cd5657aa2255d7728a90277cc083237b1b64b81916a502a` |
| frozen_c | `12e9b2421ab5a7e0ee4371ac73e9978dc574e5c12c377fda9263b083c6579000` |
| rejected_node_pairs | `51c6d08423b6f6ae005790e780a88d10fadcf390a9523d1f431f92c7425f6869` |

Use `cargo build --release --locked -p uharc-cli -p uharc-dev`. Preserve the previous Rust executable before rebuilding. For each baseline separately, run:

```sh
target/release/uharc-dev benchmark \
  --baseline-binary "$BASELINE" \
  --binary "$CANDIDATE" \
  --corpus "$CORPUS_DIR" \
  --output "$NEW_OUTPUT_DIR" \
  --repetitions 8 \
  --case m1 --case m2 --case m3 --case m3-32m-mozilla
```

The JSON preserves both final benchmark reports, both screens, the full selected parity report/command, input pins, source snapshots for all variants and the differential harnesses, isolated profiling sources/manifest/lockfile, production diff, compiler identity and validation logs. The profile is built from the pinned baseline in an isolated directory; normal builds contain no hooks. Local absolute dependency paths in the saved diagnostic manifest must be adjusted when replaying elsewhere.

Warm caches, no CPU affinity, no cache flush/fsync, and uncontrolled host activity remain measurement limits. Individual samples and variation are retained rather than discarded. No hosted workflow, push, release or commit was performed; GitHub workflow settings and files remain unchanged.

Task 3 is next: reprofile ALZ parsing and repeated literal-cost work against this retained search implementation before choosing an experiment.
