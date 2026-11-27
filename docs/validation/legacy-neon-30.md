# Legacy/NEON task 30 — README checkpoint

Date: 2026-11-26. Complete for the accepted source after tasks 1–4; experiments
5–28 remain pending. This documentation checkpoint and task 29 were brought
forward at the user's request before merging into main.

The root README now uses [task-29 measurements](legacy-neon-29.md), with separate
frozen-C/newer-C baselines and campaign-start Rust comparisons. It documents all
eight modern modes in both directions, ALZ memory and full Mozilla, adverse
controls, UHA02/03/04 filesystem-extraction family tables, and the reference
failures that prevent speed claims. Throughput ratios and time reductions use
their distinct formulas; case counts, units, build flags and sample method are
explicit. Full individual results and raw samples remain linked.

The four retained legacy decisions, rejected outlining experiment, small-control
costs, finite fixture/platform coverage, deferred UHA03 methods 78/79, and pending
NEON work remain visible. Origins/credits, build/use instructions and the existing
scope/limitations section are preserved exactly. Documentation and validation
indexes link the current checkpoint, while all historical reports remain intact.

`build/legacy-neon-29/verify-complete.py` recalculates every timing summary from raw
samples, verifies table generation and local Markdown destinations, checks the
exact source/binary/input identities, and proves preservation of pre-existing
work, Git index/HEAD and plan tasks 5–28. It also checks the final read-only GitHub
Actions state. The full codec checks completed before timing; documentation-only
edits do not trigger another codec replay.

Implementation/validation checkpoints, test logs, timing samples and source
snapshots remain available for another chat. No staging, commit, merge, push,
workflow change or cleanup was performed. GitHub Actions remain disabled.
