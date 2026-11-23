//! Owned LZ78 encoder. One dictionary spans all members in a solid payload.
use crate::{
    context::EncodeContext,
    error::CodecError,
    options::CompressionMode,
    progress::{ProgressEvent, Stage},
    shared::lz78::{Dictionary, Entry, NONE, RUN},
};
#[derive(Default)]
pub struct Lz78Encoder {
    dictionary: Dictionary,
}
impl Lz78Encoder {
    pub fn new() -> Self {
        Self::default()
    }
    pub fn reset(&mut self) {
        if !self.dictionary.entries.is_empty() {
            self.dictionary.reset(true);
        }
    }
    pub fn encode(
        &mut self,
        input: &[u8],
        context: &mut EncodeContext<'_>,
    ) -> Result<Vec<u8>, CodecError> {
        if context.options.mode != CompressionMode::Lz78 {
            return Err(CodecError::InvalidData);
        }
        let order = context.options.codec_order(input.len() as u64)?.value();
        // Empty payloads are canonicalized by the archive writer, but the codec
        // must still validate the requested mode before returning.
        if input.is_empty() {
            report(context, 0, 0, 0);
            return Ok(Vec::new());
        }
        self.dictionary.prepare(order, true)?;
        let d = &mut self.dictionary;
        let mut w = BitWriter::default();
        report(context, 0, input.len(), 0);
        let mut checkpoint = 65536usize;
        let mut symbol = usize::from(input[0]);
        let mut position = 1;
        w.input_bytes = 1;
        loop {
            if position >= checkpoint && position < input.len() {
                report(context, position, input.len(), w.bytes.len());
                checkpoint = position.saturating_add(65536);
            }
            if symbol < NONE {
                let mut end = position;
                while end < input.len() && usize::from(input[end]) == symbol {
                    end += 1;
                    if end >= checkpoint && end < input.len() {
                        report(context, end, input.len(), w.bytes.len());
                        checkpoint = end.saturating_add(65536);
                    }
                }
                // Keep the pending literal after a run; the decoder's previous
                // dictionary entry does not change while reading a run token.
                if end - position >= 256 {
                    w.run(d, (end - position) as u32, symbol as u8)?;
                    position = end;
                }
            }
            if position == input.len() {
                break;
            }
            let byte = input[position];
            position += 1;
            w.input_bytes = w.input_bytes.wrapping_add(1);
            let mut child = d.entries[symbol].link as usize;
            let mut sibling = NONE;
            while child != NONE && d.entries[child].byte != byte {
                sibling = child;
                child = d.entries[child].parent as usize;
            }
            if child != NONE {
                symbol = child;
                continue;
            }
            w.code(d, symbol)?;
            if d.next < d.entries.len() {
                d.entries[d.next] = Entry {
                    link: NONE as u16,
                    parent: NONE as u16,
                    byte,
                };
                if sibling == NONE {
                    d.entries[symbol].link = d.next as u16;
                } else {
                    d.entries[sibling].parent = d.next as u16;
                }
                if d.next == 1usize << d.width {
                    d.width += 1;
                    if d.width == 10 {
                        w.ratio = (w.coded_bits.wrapping_mul(4) / w.input_bytes).min(32);
                    }
                }
                d.next += 1;
                if d.width > 9 {
                    if d.next & 0x7f == 0 {
                        w.coded_bits >>= 1;
                        w.input_bytes >>= 1;
                    }
                    if w.ratio < w.coded_bits.wrapping_mul(4) / w.input_bytes {
                        w.code(d, NONE)?;
                        d.reset(true);
                        w.coded_bits = 0;
                        w.input_bytes = 0;
                    }
                }
            } else {
                d.rebuild_encoder()?;
                if w.input_bytes.wrapping_mul(80) < w.coded_bits.wrapping_mul(w.ratio) {
                    w.ratio = w.ratio.wrapping_sub(1);
                }
            }
            symbol = usize::from(byte);
        }
        w.code(d, symbol)?;
        if w.bits != 0 {
            w.byte((w.acc << (8 - w.bits)) as u8)?;
        }
        report(context, input.len(), input.len(), w.bytes.len());
        Ok(w.bytes)
    }
}
fn report(context: &mut EncodeContext<'_>, completed: usize, total: usize, packed: usize) {
    context.progress.update(ProgressEvent {
        stage: Stage::Compressing(CompressionMode::Lz78),
        completed: completed as u64,
        total: Some(total as u64),
        packed: packed as u64,
    });
}
#[derive(Default)]
struct BitWriter {
    bytes: Vec<u8>,
    acc: u32,
    bits: u32,
    coded_bits: u32,
    input_bytes: u32,
    ratio: u32,
}
impl BitWriter {
    fn byte(&mut self, byte: u8) -> Result<(), CodecError> {
        self.bytes
            .try_reserve(1)
            .map_err(|_| CodecError::AllocationFailed)?;
        self.bytes.push(byte);
        Ok(())
    }
    fn bits(&mut self, value: u32, n: u32) -> Result<(), CodecError> {
        self.acc = self.acc.wrapping_shl(n) | (value & ((1 << n) - 1));
        self.bits += n;
        self.coded_bits = self.coded_bits.wrapping_add(n);
        while self.bits >= 8 {
            self.bits -= 8;
            self.byte((self.acc >> self.bits) as u8)?;
        }
        Ok(())
    }
    fn code(&mut self, d: &mut Dictionary, mut code: usize) -> Result<(), CodecError> {
        let top = 1usize << d.width;
        let half = top >> 1;
        let limit = top - d.next;
        if d.literals != 0 && d.width != 9 {
            if code < NONE {
                d.literals = d.literals.wrapping_add(15);
                return self.bits(code as u32, 9);
            }
            self.bits(1, 1)?;
            code -= NONE;
            d.literals >>= 1;
        } else if code < NONE && d.width != 9 {
            d.literals = 1;
        }
        if code + 1 < limit {
            self.bits(code as u32, d.width - 1)
        } else {
            if code >= half {
                code = top - 1 - code + half;
            }
            self.bits(
                (((code & (half - 1)) << 1) | (code >> (d.width - 1))) as u32,
                d.width,
            )
        }
    }
    fn run(&mut self, d: &mut Dictionary, length: u32, byte: u8) -> Result<(), CodecError> {
        self.code(d, RUN)?;
        self.input_bytes = self.input_bytes.wrapping_add(256);
        if length < 512 {
            self.bits(1, 1)?;
            self.bits(length - 256, 8)?;
        } else if length < 4608 {
            self.bits(1, 2)?;
            self.bits(length - 512, 12)?;
        } else if length < 70144 {
            self.bits(1, 3)?;
            self.bits(length - 4608, 16)?;
        } else {
            self.bits(0, 3)?;
            self.bits((length - 4608) & 0xffff, 16)?;
            self.bits((length - 4608) >> 16, 16)?;
        }
        self.bits(u32::from(byte), 8)
    }
}
