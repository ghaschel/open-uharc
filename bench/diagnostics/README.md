# Isolated instrumentation

`codec-stages.patch` supports the current all-codec performance campaign. It
targets core commit `9a9606f` and the expanded task-1 timing harness, adding sampled
stage timings and work counters in a disposable copy only. The
[profiling guide](../profiling.md) documents its recipe, row format and limits.

## Historical patches

These patches reproduce the investigations behind performance steps 1–3. They
apply to isolated copies of the pinned Rust baseline, not to the current crates.
Normal Cargo builds do not apply them.

- `codec-profile.patch`: LZP/model/range-output call and work counters.
- `ppm-profile.patch`: PPM prediction and cost-evaluation counters, including the
  preceding LZP change required by that experiment.

Keep their contents unchanged so recorded diagnostic results remain reproducible.
The [profiling guide](../profiling.md) describes the exact starting revision,
application commands and measurement limits. Historical JSON reports retain the
paths used when those experiments ran; the patches now live in this directory.
