//! UHARC range coding with owned output and checked borrowed input.
//! Arithmetic and five-byte termination follow the pinned reference coder.
use crate::{error::CodecError, shared::bytes::ByteReader};
const TOP: u32 = 0x0100_0000;

pub struct RangeEncoder {
    low: u64,
    range: u32,
    bytes: Vec<u8>,
    pending: u32,
    cache: u8,
    error: Option<CodecError>,
    finished: bool,
}
impl Default for RangeEncoder {
    fn default() -> Self {
        Self::new()
    }
}
impl RangeEncoder {
    pub const fn new() -> Self {
        Self {
            low: 0,
            range: u32::MAX,
            bytes: Vec::new(),
            pending: 0,
            cache: 0,
            error: None,
            finished: false,
        }
    }
    /// Retain capacity but reset every semantic field for an independent stream.
    pub fn reset(&mut self) {
        self.low = 0;
        self.range = u32::MAX;
        self.bytes.clear();
        self.pending = 0;
        self.cache = 0;
        self.error = None;
        self.finished = false;
    }
    pub fn as_slice(&self) -> &[u8] {
        &self.bytes
    }
    pub fn len(&self) -> usize {
        self.bytes.len()
    }
    pub fn is_empty(&self) -> bool {
        self.bytes.is_empty()
    }
    pub fn pending_bytes(&self) -> u32 {
        self.pending
    }
    pub fn reserve_capacity(&mut self, capacity: usize) -> Result<(), CodecError> {
        if capacity > self.bytes.capacity() {
            self.bytes
                .try_reserve_exact(capacity - self.bytes.len())
                .map_err(|_| CodecError::AllocationFailed)?;
        }
        Ok(())
    }
    fn shift_low(&mut self) -> Result<(), CodecError> {
        let carry = (self.low >> 32) as u32;
        if (self.low as u32) < 0xff00_0000 || carry != 0 {
            let extra = self.pending as usize + 1;
            self.bytes
                .try_reserve(extra)
                .map_err(|_| CodecError::AllocationFailed)?;
            self.bytes.push(self.cache.wrapping_add(carry as u8));
            self.bytes.resize(
                self.bytes.len() + self.pending as usize,
                0xff_u8.wrapping_add(carry as u8),
            );
            self.pending = 0;
            self.cache = ((self.low as u32) >> 24) as u8;
        } else {
            self.pending = self.pending.checked_add(1).ok_or(CodecError::InvalidData)?;
        }
        self.low = (self.low as u32).wrapping_shl(8) as u64;
        Ok(())
    }
    fn encode_inner(
        &mut self,
        cumulative: u32,
        frequency: u32,
        total: u32,
    ) -> Result<(), CodecError> {
        if let Some(error) = self.error {
            return Err(error);
        }
        if self.finished
            || frequency == 0
            || total == 0
            || cumulative >= total
            || frequency > total - cumulative
        {
            return Err(CodecError::InvalidData);
        }
        self.range /= total;
        if self.range == 0 {
            return Err(CodecError::InvalidData);
        }
        self.low = self
            .low
            .wrapping_add(u64::from(self.range) * u64::from(cumulative));
        self.range *= frequency;
        while self.range < TOP {
            self.shift_low()?;
            self.range <<= 8;
        }
        Ok(())
    }
    pub fn encode(
        &mut self,
        cumulative: u32,
        frequency: u32,
        total: u32,
    ) -> Result<(), CodecError> {
        let result = self.encode_inner(cumulative, frequency, total);
        if let Err(error) = result {
            self.error = Some(error);
        }
        result
    }
    pub fn encode_fixed12(&mut self, cumulative: u32, frequency: u32) -> Result<(), CodecError> {
        self.encode(cumulative, frequency, 4096)
    }
    pub fn flush(&mut self) -> Result<(), CodecError> {
        if let Some(error) = self.error {
            return Err(error);
        }
        if self.finished {
            return Ok(());
        }
        for _ in 0..5 {
            if let Err(error) = self.shift_low() {
                self.error = Some(error);
                return Err(error);
            }
        }
        self.finished = true;
        Ok(())
    }
    pub fn finish(mut self) -> Result<Vec<u8>, CodecError> {
        self.flush()?;
        Ok(self.bytes)
    }
}

pub struct RangeDecoder<'a> {
    reader: ByteReader<'a>,
    code: u32,
    range: u32,
    // The code/range pair cannot change between threshold and remove. Retain
    // the checked threshold to validate removal without a second division.
    pending_total: Option<(u32, u32)>,
    error: Option<CodecError>,
}
impl<'a> RangeDecoder<'a> {
    pub fn new(input: &'a [u8]) -> Result<Self, CodecError> {
        let mut reader = ByteReader::new(input);
        let mut code = 0u32;
        for _ in 0..5 {
            code = code.wrapping_shl(8) | u32::from(reader.byte()?);
        }
        Ok(Self {
            reader,
            code,
            range: u32::MAX,
            pending_total: None,
            error: None,
        })
    }
    pub fn position(&self) -> usize {
        self.reader.position()
    }
    fn fail<T>(&mut self, error: CodecError) -> Result<T, CodecError> {
        self.error = Some(error);
        Err(error)
    }
    pub fn threshold(&mut self, total: u32) -> Result<u32, CodecError> {
        if let Some(error) = self.error {
            return Err(error);
        }
        if total == 0 || self.pending_total.is_some() {
            return self.fail(CodecError::InvalidData);
        }
        self.range /= total;
        if self.range == 0 {
            return self.fail(CodecError::InvalidData);
        }
        let t = self.code / self.range;
        if t >= total {
            return self.fail(CodecError::InvalidData);
        }
        self.pending_total = Some((total, t));
        Ok(t)
    }
    pub fn fixed12(&mut self) -> Result<u32, CodecError> {
        self.threshold(4096)
    }
    pub fn remove(&mut self, cumulative: u32, frequency: u32) -> Result<(), CodecError> {
        if let Some(error) = self.error {
            return Err(error);
        }
        let Some((total, t)) = self.pending_total.take() else {
            return self.fail(CodecError::InvalidData);
        };
        if frequency == 0 || cumulative >= total || frequency > total - cumulative {
            return self.fail(CodecError::InvalidData);
        }
        if t < cumulative || t >= cumulative + frequency {
            return self.fail(CodecError::InvalidData);
        }
        self.code -= self.range * cumulative;
        self.range *= frequency;
        while self.range < TOP {
            let byte = match self.reader.byte() {
                Ok(b) => b,
                Err(e) => return self.fail(e),
            };
            self.code = self.code.wrapping_shl(8) | u32::from(byte);
            self.range <<= 8;
        }
        Ok(())
    }
    pub fn uniform(&mut self, total: u32) -> Result<u32, CodecError> {
        let t = self.threshold(total)?;
        self.remove(t, 1)?;
        Ok(t)
    }
    pub fn binary(&mut self, split: u32, total: u32) -> Result<bool, CodecError> {
        if split == 0 || split >= total {
            return self.fail(CodecError::InvalidData);
        }
        let bit = self.threshold(total)? >= split;
        self.remove(
            if bit { split } else { 0 },
            if bit { total - split } else { split },
        )?;
        Ok(bit)
    }
    pub fn bit12(&mut self, split: u32) -> Result<bool, CodecError> {
        self.binary(split, 4096)
    }
    pub fn adaptive_bit12(
        &mut self,
        probability: &mut u16,
        shift: u32,
    ) -> Result<bool, CodecError> {
        let split = u32::from(*probability);
        let bit = self.bit12(split)?;
        let shift = shift.clamp(1, 12);
        *probability = if bit {
            split - (split >> shift)
        } else {
            split + ((4096 - split) >> shift)
        } as u16;
        Ok(bit)
    }
}
