# Developer tools

`uharc-dev/` contains the maintained Rust fixture, validation, benchmark and
packaging commands. See its [guide](uharc-dev/README.md).

The two Java files in `ghidra/` are research-only Ghidra API hooks: they assign
names and export decompiler results. Java is required by that host integration;
neither runs in production or ordinary validation. The one-time Python export
regrouper is retired; committed exports and their catalog are preserved.

One-time translation/AST reorganization, C freeze, package shell scripts and
Python verification harnesses were retired after their replacements passed.
Their exact source is in the [verified checkpoint](../docs/validation/rust-native-retirement.json).
No tool here downloads or publishes release packages automatically.
