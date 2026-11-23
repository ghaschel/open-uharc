# Development

Use stable Rust/Cargo and your platform linker/SDK. Production, tests, fixtures,
parity replay, benchmarks and packaging are Rust. No C compiler, Python, Make,
original executable or Wibo is used by the normal workflow. Rust's standard
library and narrowly isolated filesystem/process bindings still call the OS.

```sh
cargo build --release --locked -p uharc-cli -p uharc-dev
cargo test --workspace --all-features --locked
cargo test --workspace --all-features --release --locked
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --all-features --locked -- -D warnings
```

The CLI is `target/release/uharc`. `cargo run -p uharc-dev -- --help` lists developer
commands. See [tool commands](../tools/uharc-dev/README.md) for frozen replay,
fixture preparation, sequential benchmarks and packaging. Original Windows UHARC
and Wibo are optional external references only. The frozen 731-case bundle has
an independently published hash inventory; expected outputs are never generated
from the candidate.

Use focused checks for the changed behavior. Codec/wire changes need independent
byte comparisons; documentation and tooling changes do not automatically need
all codec tests or benchmarks. Benchmark sequentially without concurrent builds.
Keep failed outputs and exact executable/input identities.

The supported source targets are macOS ARM64/x86_64, Linux ARM64/x86_64 and
Windows x86_64 MSVC. Runtime evidence is currently macOS ARM64; other native
platform runs remain deferred.

## Hosted automation

GitHub Actions is intentionally disabled repository-wide, for all branches.
Validation currently runs locally. Hosted automation is reserved for production
builds when a new release is generated, and will be configured and enabled only
after an explicit maintainer request. Do not enable push/PR checks or automatic
re-enabling. The checked-in workflow is dormant configuration; it is not evidence
of passing native Linux/Windows runs.

[Source map](code-map.md), [assertion mapping](validation/rust-native-test-map.md),
[retirement inventory](validation/rust-native-retirement.json), and
[historical C development](history/c-development.md) preserve the migration trail.

## AddressSanitizer

The normal build stays stable Rust. Sanitizer builds use the compiler's unstable
instrumentation support in an isolated target directory. On this Homebrew Rust
1.98.1 installation, the bundled ASan runtime is absent; the installed matching
LLVM22 runtime supplies it:

```sh
CARGO_TARGET_DIR=build/rust-native-asan RUSTC_BOOTSTRAP=1 \
RUSTFLAGS='--cfg uharc_address_sanitizer -Zsanitizer=address -Zexternal-clangrt -Lnative=/opt/homebrew/opt/llvm@22/lib/clang/22/lib/darwin -lclang_rt.asan_osx_dynamic -Clink-arg=-Wl,-rpath,/opt/homebrew/opt/llvm@22/lib/clang/22/lib/darwin -Cforce-frame-pointers=yes' \
ASAN_OPTIONS='detect_leaks=0:halt_on_error=1' \
cargo test --workspace --all-features --release --locked --target aarch64-apple-darwin
```

Use your compiler's matching runtime on other installations. The custom cfg
enables `sanitize(address="off")` only on the immutable OS initializer-table
pointer. Padding that pointer with ASan redzones corrupts the OS table layout.
The initializer function, stored state and all other project code remain
instrumented. The same exception applies to the Linux initializer array.
Rust std/system libraries are not rebuilt with ASan; leak checking is disabled
on this Darwin run. Earlier linker/runtime failures and the isolated reproducer
remain in the final acceptance evidence. Rust UBSan is not claimed.
