# UHA03 PPM compatibility follow-up

This document preserves the acceptance scope of the missing task13 decoder.
The implementation is now in `crates/uharc-core/src/decoders/legacy03/ppm/`;
see [task13a validation and measurements](codec-performance-13a.md) for current
results. The original task13 checkpoint left methods22–35 unsupported and was
not completion of the legacy task.

## Pinned references

- `seb3773/uharc`, commit `dde87c26501855069580ea44359b00519f9e4eaf`:
  `src/uha03/uha03_dec4_{clean,lzp,ppm,rc,seed,dgroup}.c` and its state headers.
- Existing safe Rust structure: `crates/uharc-core/src/decoders/legacy04/ppm/`.
- Oracle archives and expected paths/content hashes:
  `tests/fixtures/rust-native/legacy03/archives/manifest.json`.
- The separately built legacy C reference passes these archives. Reference
  availability was not the blocker; the missing Rust model was the remaining work.

## Differences established in the source audit

| Area | UHA03 requirements |
| --- | --- |
| Arithmetic coding | Byte reservoir and seven-bit priming, already implemented in `legacy03/range.rs`; distinct from UHA04's range coder |
| Orders | Methods 22–35, dictionary `1 << (method - 12)` bytes |
| Frequency planes | Real contexts below `0x2fd`, fallback planes through `0x30a`; UHA04 has two additional match contexts |
| Match history | Three-bit rolling history, initial 7; 48 decision rows with increment 64, instead of UHA04's 82 rows and increment 32 |
| Match classes | Deep/repeated/shallow candidates use classes 17/9/1; no UHA04 class-31 or match-streak branches |
| Deep hash | `(a ^ (a >> 15)) ^ ((b ^ (b >> 15)) << 4) ^ ((c ^ (c >> 15)) << 6)` before masking |
| Length decisions | Seed at C data address `0x429a08`, exclusions at `0x429b98`; length contexts `0x2fb/0x2fc`, fallback `0x30a` |
| Text and prediction | Extract semantic tables independently; original word bytes are inverted. Rebuilding the UHA03 cost table produces the same 16,384 prices as UHA04. |
| Distance history | Ordered byte-index rankings and rescaling after 256 observations; UHA04 uses different candidate/ranking updates. |
| Order exclusions | An excluded selected prediction always suppresses UHA03 order updates. |
| Boundaries | Preserve original primer, member resets and flag `0x40` handling, including the `0xfb670` member special case |

The addresses above identify immutable data in the reconstructed C reference;
they are not a proposed Rust memory layout. Use owned records, typed indices,
bounded streams and automatic cleanup. Avoid a C-address interpreter or routing
the order through a modern model.

## Acceptance criteria

1. Port and independently check the frequency/cost models, history/predictors,
   list/order cascade, match decisions, text expansion and block transitions.
2. Pass all 10 PPM archives through list/test/extract with the pinned hashes,
   including small dictionaries, fax, password-protected headers, Kennedy and
   one-byte output. Replace the explicit unsupported expectations only then.
3. Verify truncation/malformed streams, output bounds, reset after failure,
   concurrent instances, filter ordering and shared UHA04/UHA06 regressions.
4. Measure the ordinary release against the separately pinned C reference;
   only then investigate speed. Preserve the campaign C binary and disabled
   GitHub Actions.
