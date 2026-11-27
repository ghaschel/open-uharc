# LZ78 decoder reference

The LZ78 decoder and dictionary rebuild in
`crates/uharc-core/src/{decoders,shared}/lz78.rs` were adapted from
[jamescarruthers/uharc-rs](https://github.com/jamescarruthers/uharc-rs),
`src/codec/lz78.rs` (Git blob `d7217c33e51b2f99502cd051b2cfb14e879803d5`),
and checked against the original UHARC 0.6b executable. The encoder follows
the original executable's bit coding and trie operations.

MIT License

Copyright (c) 2026 James Carruthers

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

# Legacy UHARC decoding references

The Rust UHA02 combined model and executable transform, UHA03 LZP, PPM and combined decoders,
and their container/table handling were adapted using
[seb3773/uharc](https://github.com/seb3773/uharc/tree/dde87c26501855069580ea44359b00519f9e4eaf),
commit `dde87c26501855069580ea44359b00519f9e4eaf`, particularly
`src/uha02/uha02_dec3.c`, `src/uha02/uha02_codec.c`,
`src/uha03/uha03_dec3.c`, `src/uha03/uha03_dec5.c`, and
`src/uha03/uha03_codec.c`, and
`src/uha03/uha03_dec4_{clean,lzp,ppm,rc,seed,dgroup}.c`.
That revision's README distributes the reimplementation under the MIT License
(the permission and warranty terms reproduced above). It credits Uwe Herklotz
for UHARC's original algorithms and
[roytam1/unuharc_recon](https://github.com/roytam1/unuharc_recon)
for the earlier legacy decoder reconstruction.

Original-format test archives and source-file hashes are pinned in their fixture
manifests. Those are interoperability test data, not new archives produced by
the Rust encoder. Reference C sources and executables used for this audit are
not linked into Rust or included as active build dependencies.
