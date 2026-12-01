# Legacy/NEON task 30 — Final README verification

Date: 2026-12-01. Complete. Documentation now uses the
[task 29 final acceptance](legacy-neon-29-final.md) and its
[structured evidence](legacy-neon-29-final.json), committed separately as
`21f947b05c9e19978733720825a878c904355b88` before this task began. The historical
[pre-merge README checkpoint](legacy-neon-30.md) remains unchanged.

## Updated documentation

The [root README](../../README.md) reports the completed 30-task campaign and
fresh 731-case modern parity, 219-original legacy replay, 284 workspace tests per
profile and 14 probe tests per profile. Benchmark coverage is 71 modern workloads,
1,007 comparisons, 16,112 measured process samples and 2,014 excluded warmups.

Performance tables keep campaign-start Rust, frozen C and pinned newer C separate.
They distinguish compression from extraction, elapsed reductions from throughput
ratios, whole-process RSS from table storage, modern from legacy codecs, and primary
from confirmation results. All eight modes, large Mozilla, selected gains and adverse
inputs are visible. Newer C's 19 failed modern directions and 12 UHA02 path failures
are excluded from the affected speed claims. Successful LZ78 self-roundtrips are not
misrepresented as interoperable output.

The documentation preserves the costs of many-file STORE, escape-heavy RLE and
some PPM/LZ78 controls, mixed or inconclusive results, fixture/platform limitations,
rejected experiments and the limits of NEON attribution. The 17 retained task outcomes,
ten rejections and one infrastructure investigation link to the complete experiment
review. The documentation index, validation index, plan and spec now mark the campaign
complete. Historical reports retain their original scope.

## Verification

- Parsed the Markdown tables and independently recomputed **266 numeric cells**
  from the pinned paired medians: time, throughput, CPU, RSS, case counts and
  unweighted family geometric means. Checked rounding and excluded-reference cells.
- Verified local link targets and Markdown heading anchors across the five modified
  existing documents and this report. Checked that obsolete pending-experiment and
  earlier acceptance counts are absent from the current README/index introductions.
- Verified all **239 Rust/Cargo source hashes** and the final executable identity.
  All **1,354 pre-existing files outside the five edited documents** match the
  task-start manifest, including historical evidence, task 29's report/JSON, Cargo
  dependencies and workflows.
- The README's **Origins and credits** and **Build and use** sections are byte-for-byte
  unchanged. Credit to our own binary unpacking/decompilation and
  [seb3773/uharc](https://github.com/seb3773/uharc) remains intact.
- `git diff --check` passed. No codec tests, builds or benchmarks were rerun for
  this documentation-only task. Task 29's fresh executable-level acceptance applies
  to the unchanged production source. GitHub Actions remain disabled.

The final CLI remains
`7f3ec5e83fe833ff2bbbe1900e0aee0d25145505b5db927185e7782347999a42`.
The task 29 structured evidence remains
`1d573f979ee5d6c870b58d19e18f0797aded4957e193ba837304cd824875f374`.

## Checkpoints and reproduction

`build/legacy-neon-30-final/` retains initial, implementation and final source
snapshots, exact generated table records, the documentation generator, independent
verification script, logs and publication checks. `RESUME.md` records completion.
The benchmark inputs, raw samples and checkpoints remain under
`build/legacy-neon-29-final/`; see its
[reproduction record](legacy-neon-29-final.md#reproduction-and-resumption).

From this worktree root, repeat the documentation checks with:

```sh
python3 build/legacy-neon-30-final/verify-docs.py
```

Task 30 has its own commit after task 29. This completion does not automatically
push, merge or begin another experiment.
