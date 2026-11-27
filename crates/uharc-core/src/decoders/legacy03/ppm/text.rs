//! Stateful legacy dictionary and escaped-byte expansion.
use super::tables::{TEXT_CLASS, TEXT_ESCAPES, WORDS};
use crate::error::CodecError;
#[derive(Default)]
pub(super) struct TextOutput {
    pub mode: u8,
    pub marker: u8,
}
impl TextOutput {
    pub fn emit(
        &mut self,
        encoded: u8,
        output: &mut [u8],
        written: &mut usize,
        literal_limit: u32,
        escape_limit: u32,
    ) -> Result<(), CodecError> {
        let symbol = !encoded;
        let produced = *written as u32;
        let mut append = |bytes: &[u8]| -> Result<(), CodecError> {
            let end = written
                .checked_add(bytes.len())
                .ok_or(CodecError::InvalidData)?;
            output
                .get_mut(*written..end)
                .ok_or(CodecError::InvalidData)?
                .copy_from_slice(bytes);
            *written = end;
            Ok(())
        };
        if self.mode == 1 {
            self.mode = 0;
            if produced < escape_limit {
                let mark = u32::from(self.marker)
                    .checked_sub(166)
                    .ok_or(CodecError::InvalidData)?;
                let at = mark * 11 + u32::from(symbol);
                return append(&[*TEXT_ESCAPES
                    .get(at as usize)
                    .ok_or(CodecError::InvalidData)?]);
            }
            return if symbol == 254 {
                append(&[254])
            } else {
                append(&[0, 0, 3, 3, symbol])
            };
        }
        if produced >= escape_limit && symbol == 254 {
            self.mode = 1;
            return Ok(());
        }
        if produced >= literal_limit || symbol < 128 && self.mode == 0 {
            return append(&[symbol]);
        }
        let class = TEXT_CLASS[symbol as usize];
        if class >= 200 {
            let byte = symbol.wrapping_sub(self.mode);
            self.mode = 0;
            return append(&[byte]);
        }
        if class == 100 {
            self.marker = symbol;
            self.mode = 1;
            return Ok(());
        }
        if class == 99 {
            self.mode = 32;
            return Ok(());
        }
        let word = *WORDS.get(class as usize).ok_or(CodecError::InvalidData)?;
        if self.mode != 0 {
            let (&first, rest) = word.split_first().ok_or(CodecError::InvalidData)?;
            append(&[first.wrapping_sub(32)])?;
            self.mode = 0;
            append(rest)
        } else {
            append(word)
        }
    }
}
