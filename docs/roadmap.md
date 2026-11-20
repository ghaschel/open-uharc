# Roadmap: exact compatibility, Rust, and larger limits

The agreed sequence is to organize the code, establish a reproducible C baseline
with exact compression parity, migrate that behavior to Rust, then expand
memory/file-size limits and investigate better compression. Migration and
algorithm changes have separate validation gates.

As agreed on 2026-11-19, the C parity gate and initial Rust migration are scoped
to macOS ARM64. Windows/Linux runtime testing is deferred until after the Rust
port and initial improvements. Keep cross-platform code and reusable fixtures;
successful macOS results do not establish validation on the deferred platforms.

| Stage | Deliverable | Current state |
| --- | --- | --- |
| 1. Names and modules | Meaningful function names, responsibility-based C modules, traceable Ghidra analysis | Completed; [catalog and remaining large functions](refactoring/README.md) |
| 2. Exact C baseline | Fully passing, explicitly defined macOS compatibility matrix against original UHARC | Completed: 731 normalized matches, 16 full-path cases, verified freeze and 66-case offline replay; [evidence and scope](validation/c-reference.md) |
| 3. Rust migration | The same CLI/format/codec behavior, migrated module by module | In progress: safe Rust CRC32/RLE and a runnable CLI with a temporary C bridge; [migration map](rust-migration.md) |
| 4. Larger limits | Deliberate support for larger inputs, allocations, or dictionaries | Planned; requires format and arithmetic review |
| 5. Compression improvements | Measured reduction in archive bytes with stated speed/memory costs | Planned; no improvement over original UHARC claimed |

## What “100% identical” means for the baseline

Exact compression parity means the same compressed payload bytes for identical
inputs, file order, options, and relevant metadata. Equal archive sizes or a
successful round trip are weaker checks. Wall-clock creation timestamps and
their dependent header checksums can differ; every normalization must be
explicit. A whole-archive identity claim requires controlling all metadata too.

The refactoring checks prove equivalence to the preserved **native** executable
for 179 generated cases. Separately, 72 saved original-archive comparisons
check payload/CRC/name bytes, while original-executable cross-tests check both
decoding directions. Those checks establish different properties and must not
be combined into a claim of universal encoder equivalence.

The frozen migration baseline follows the concrete coverage and reporting
requirements in [original-compression parity](original-compression-parity.md):

1. Original-encoder differential checks across all eight modes,
   dictionary sizes, file order/solid boundaries, filters, passwords and metadata.
2. Deterministic generated inputs around block, dictionary, code-width,
   pruning, and length boundaries, plus an independent real-world corpus.
3. Exact payload bytes, complete extracted file sets, malformed-input
   behavior and sanitizer checks, with retained regression witnesses.
4. Resolved matrix divergences and recorded source/binary hashes, options,
   expected outputs and explicit native/platform scope differences.

“100% passing” refers to that explicit matrix. Finite tests cannot establish
correctness for every possible input. See the [C reference record](validation/c-reference.md)
for the current evidence, replay and limits.

## Rust migration order

Retain the C implementation as an executable reference throughout migration.
Start with the container/CLI and small isolated components such as CRC and RLE,
then migrate codecs individually; defer tightly coupled ALZ/PPM state machines
until their surrounding behavior is well covered. A temporary C ABI bridge
allows both implementations to coexist, with ownership and lifetimes explicit.
Rust's official [FFI guide](https://doc.rust-lang.org/nomicon/ffi.html) documents
this interoperability mechanism; the staged order is this project's plan.

Compare C and Rust results after each module, in debug and release builds.
Preserve fixed-width state, update order, byte order, rounding and intended
wrapping arithmetic. Rust's [overflow behavior](https://doc.rust-lang.org/reference/expressions/operator-expr.html#overflow)
must be handled explicitly where the codec relies on wraparound. Use safe
interfaces around any necessary `unsafe` boundary. Port the understood native
implementation; the Ghidra export is supporting evidence, not Rust input.

## 64-bit execution versus larger limits

The current binary is already **Mach-O 64-bit ARM64**. A Rust ARM64 build would
also be 64-bit from the start. There is no remaining CPU-width conversion that
needs to precede the Rust work.

This does not make every format field or codec counter 64-bit. For example,
`src/uha.h` currently represents member sizes and total packed/unpacked sizes
as `uint32_t`, while memory offsets use `size_t`. Rust similarly distinguishes
fixed-width integers from pointer-sized `usize` in its
[numeric types](https://doc.rust-lang.org/reference/types/numeric.html).

After parity and migration, audit limits individually: allocation arithmetic,
indices, file offsets, totals, dictionary encoding, and serialized fields.
Widen counters only when their semantics allow it. A wider hash or range-coder
state can change the compressed stream; larger serialized fields or dictionary
codes may require a versioned format. Retain original-format support and give
any incompatible extension an explicit mode/version.

Rust and 64-bit execution do not inherently improve compression ratio. Later
encoder experiments should measure total compressed bytes, runtime and memory
on a held-out corpus, while retaining original-decoder checks for changes that
claim compatibility.
