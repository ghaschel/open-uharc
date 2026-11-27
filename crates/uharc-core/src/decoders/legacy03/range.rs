//! The 0.3 byte-reservoir arithmetic coder; distinct from 0.4/0.6.
use crate::{error::CodecError, shared::bytes::ByteReader};

pub(super) struct RangeDecoder<'a> {
    input: ByteReader<'a>,
    code: u32,
    range: u32,
    reservoir: u8,
    pending: Option<(u32, u32, u32)>,
}
impl<'a> RangeDecoder<'a> {
    pub fn new(input: &'a [u8]) -> Result<Self, CodecError> {
        let mut input = ByteReader::new(input);
        input.byte()?; // Original stream marker (~output length).
        let reservoir = input.byte()?;
        Ok(Self {
            input,
            code: u32::from(reservoir >> 1),
            range: 0x80,
            reservoir,
            pending: None,
        })
    }
    pub fn threshold(&mut self, total: u32) -> Result<u32, CodecError> {
        if total == 0 || self.pending.is_some() {
            return Err(CodecError::InvalidData);
        }
        while self.range <= 0x800000 {
            let byte = self.input.byte()?;
            self.code =
                (self.code << 8) | u32::from(self.reservoir & 1) << 7 | u32::from(byte >> 1);
            self.range <<= 8;
            self.reservoir = byte;
        }
        let unit = self.range / total;
        if unit == 0 {
            return Err(CodecError::InvalidData);
        }
        let point = (self.code / unit).min(total - 1);
        self.pending = Some((total, unit, point));
        Ok(point)
    }
    pub fn remove(&mut self, low: u32, frequency: u32) -> Result<(), CodecError> {
        let (total, unit, point) = self.pending.take().ok_or(CodecError::InvalidData)?;
        if frequency == 0
            || low > point
            || low >= total
            || frequency > total - low
            || point - low >= frequency
        {
            return Err(CodecError::InvalidData);
        }
        let base = unit * low;
        self.code = self.code.wrapping_sub(base);
        self.range = if low + frequency < total {
            unit * frequency
        } else {
            self.range - base
        };
        Ok(())
    }
    pub fn uniform(&mut self, total: u32) -> Result<u32, CodecError> {
        let point = self.threshold(total)?;
        self.remove(point, 1)?;
        Ok(point)
    }
    pub fn symbol(&mut self, cumulative: &[u16]) -> Result<usize, CodecError> {
        let total = u32::from(*cumulative.last().ok_or(CodecError::InvalidData)?);
        let point = self.threshold(total)?;
        let symbol = cumulative[..cumulative.len() - 1]
            .iter()
            .rposition(|&value| u32::from(value) <= point)
            .ok_or(CodecError::InvalidData)?;
        self.remove(
            u32::from(cumulative[symbol]),
            u32::from(cumulative[symbol + 1] - cumulative[symbol]),
        )?;
        Ok(symbol)
    }
    pub fn binary(&mut self, split: u32, total: u32) -> Result<bool, CodecError> {
        let bit = self.threshold(total)? >= split;
        if bit {
            self.remove(split, total - split)?;
        } else {
            self.remove(0, split)?;
        }
        Ok(bit)
    }
}
