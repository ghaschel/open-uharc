# Tests and independent fixtures

Run `cargo test --workspace --all-features --locked` (and `--release`). API and
CLI tests live beside their owning crates; developer-tool tests live under
`tools/uharc-dev/tests/`. No Python or linked C oracle is used.

`fixtures/` preserves original archives, pinned expected outputs and model
witnesses generated independently before migration. The
[assertion mapping](../docs/validation/rust-native-test-map.md) explains which
Rust tests replace each retired suite. The
[tool guide](../tools/uharc-dev/README.md) covers declarative fixture generation,
frozen replay, corruption decisions and optional original-executable checks.

Two ignored helper tests in the developer crate are child-process fixtures;
parent tests explicitly execute them to verify timeout/resource accounting.
Native Windows tests run only on Windows; a cross compilation does not claim
those runtime checks passed. Historical C/Python harnesses remain recoverable
from the [checkpoint](../docs/validation/rust-native-retirement.json).
