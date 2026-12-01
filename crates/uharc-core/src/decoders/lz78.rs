//! Checked LZ78 decoding with an owned dictionary and expansion stack.
use crate::{
    context::DecodeContext,
    error::CodecError,
    progress::{ProgressEvent, Stage},
    shared::{
        bytes::ByteReader,
        lz78::{Dictionary, Entry, NONE, RUN},
    },
};
#[derive(Default)]
pub struct Lz78Decoder {
    dictionary: Dictionary,
    stack: Vec<u8>,
}
impl Lz78Decoder {
    pub fn new() -> Self {
        Self::default()
    }
    pub fn reset(&mut self) {
        self.stack.clear();
        if !self.dictionary.entries.is_empty() {
            self.dictionary.reset(false);
        }
    }
    pub fn decode(
        &mut self,
        input: &[u8],
        output: &mut [u8],
        context: &mut DecodeContext<'_>,
    ) -> Result<(), CodecError> {
        self.decode_into(input, output, context)
    }
    fn decode_into(
        &mut self,
        input: &[u8],
        output: &mut [u8],
        context: &mut DecodeContext<'_>,
    ) -> Result<(), CodecError> {
        if context.options.version != crate::options::FormatVersion::Uha06 {
            return Err(CodecError::UnsupportedVersion(
                context.options.version as u8,
            ));
        }
        let order = context.options.order.value();
        if !(2..=7).contains(&order) {
            return Err(CodecError::UnsupportedOrder(order));
        }
        if output.len() > u32::MAX as usize {
            return Err(CodecError::SizeLimitExceeded {
                size: output.len() as u64,
                limit: u64::from(u32::MAX),
            });
        }
        if output.is_empty() {
            return Ok(());
        }
        self.dictionary.prepare(order, false)?;
        let d = &mut self.dictionary;
        self.stack.clear();
        self.stack
            .try_reserve(d.entries.len())
            .map_err(|_| CodecError::AllocationFailed)?;
        let mut reader = BitReader {
            reader: ByteReader::new(input),
            acc: 0,
            bits: 0,
        };
        let mut written = 0;
        let mut checkpoint = 65536;
        while written < output.len() {
            let code = reader.code(d)?;
            if code > d.next {
                return Err(CodecError::InvalidData);
            }
            if code == NONE {
                d.reset(false);
                continue;
            }
            if code == RUN {
                let count = if reader.bits(1)? != 0 {
                    u64::from(reader.bits(8)?)
                } else if reader.bits(1)? != 0 {
                    u64::from(reader.bits(12)?) + 0x100
                } else if reader.bits(1)? != 0 {
                    u64::from(reader.bits(16)?) + 0x1100
                } else {
                    let low = reader.bits(16)?;
                    u64::from(low) + (u64::from(reader.bits(16)?) << 16) + 0x1100
                };
                let byte = reader.bits(8)? as u8;
                let count = count + 0x100;
                if count > (output.len() - written) as u64 {
                    return Err(CodecError::InvalidData);
                }
                output[written..written + count as usize].fill(byte);
                written += count as usize;
            } else {
                let special = code == d.next && d.previous != NONE;
                let mut symbol = if special { d.previous } else { code };
                self.stack.clear();
                loop {
                    if self.stack.len() >= d.entries.len() {
                        return Err(CodecError::InvalidData);
                    }
                    let entry = d.entries.get(symbol).ok_or(CodecError::InvalidData)?;
                    self.stack.push(entry.byte);
                    if entry.parent == NONE as u16 {
                        break;
                    }
                    symbol = entry.parent as usize;
                }
                if self.stack.len() + usize::from(special) > output.len() - written {
                    return Err(CodecError::InvalidData);
                }
                let first = *self.stack.last().expect("nonempty expansion");
                for &byte in self.stack.iter().rev() {
                    output[written] = byte;
                    written += 1;
                }
                if special {
                    output[written] = first;
                    written += 1;
                }
                if d.previous != NONE {
                    d.entries[d.next] = Entry {
                        link: NONE as u16,
                        parent: d.previous as u16,
                        byte: first,
                    };
                }
                d.next += 1;
                if d.next == 1usize << d.width {
                    d.width += 1;
                }
                d.previous = code;
                if d.next == d.entries.len() {
                    d.rebuild_decoder()?;
                }
            }
            if written >= checkpoint || written == output.len() {
                context.progress.update(ProgressEvent {
                    stage: Stage::Decompressing,
                    completed: written as u64,
                    total: Some(output.len() as u64),
                    packed: reader.reader.position() as u64,
                });
                checkpoint = written.saturating_add(65536);
            }
        }
        Ok(())
    }
}
struct BitReader<'a> {
    reader: ByteReader<'a>,
    acc: u32,
    bits: u32,
}
impl BitReader<'_> {
    fn bits(&mut self, n: u32) -> Result<u32, CodecError> {
        while self.bits < n {
            self.acc = self.acc.wrapping_shl(8) | u32::from(self.reader.byte()?);
            self.bits += 8;
        }
        self.bits -= n;
        Ok((self.acc >> self.bits) & ((1 << n) - 1))
    }
    fn code(&mut self, d: &mut Dictionary) -> Result<usize, CodecError> {
        let top = 1usize << d.width;
        let limit = top - (d.next + 1);
        let literal = d.literals != 0 && d.width != 9;
        if literal && self.bits(1)? == 0 {
            d.literals = d.literals.wrapping_add(15);
            return Ok(self.bits(8)? as usize);
        }
        let mut value = self.bits(d.width - 1)? as usize;
        if value + 1 >= limit && self.bits(1)? != 0 {
            value = top - 1 - value;
        }
        if literal {
            d.literals >>= 1;
            value += NONE;
        } else if value < NONE && d.width != 9 {
            d.literals = 1;
        }
        Ok(value)
    }
}

#[cfg(test)]
mod phrase_tests {
    use super::*;

    #[test]
    fn original_next_code_rejects_short_output_before_phrase_emission() {
        let packed = [0x41, 0xfd, 0x80]; // Independent original vector: AAA.
        let mut decoder = Lz78Decoder::new();
        for len in 0..=3 {
            let mut output = [0x69; 5];
            let result = decoder.decode(
                &packed,
                &mut output[1..len + 1],
                &mut DecodeContext {
                    options: &crate::options::DecoderOptions::from_header(6, 1, 2).unwrap(),
                    progress: &mut crate::progress::NoProgress,
                },
            );
            if len == 2 {
                assert_eq!(result, Err(CodecError::InvalidData));
                assert_eq!(&output[1..3], &[b'A', 0x69]);
            } else {
                result.unwrap();
                assert!(output[1..len + 1].iter().all(|&b| b == b'A'));
            }
            assert_eq!(output[0], 0x69);
            assert!(output[len + 1..].iter().all(|&b| b == 0x69));
            decoder.reset();
        }
    }
}
