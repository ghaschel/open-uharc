//! Checked entropy operations shared by PPM encode/decode model transitions.
use crate::{
    error::CodecError,
    shared::rangecoder::{RangeDecoder, RangeEncoder},
};
pub(crate) enum Coding<'a, 'b> {
    Decode(&'a mut RangeDecoder<'b>),
    Encode(&'a mut RangeEncoder),
}
impl Coding<'_, '_> {
    #[inline]
    pub fn threshold(&mut self, total: u32, encoding_low: u32) -> Result<u32, CodecError> {
        match self {
            Self::Decode(r) => r.threshold(total),
            Self::Encode(_) => Ok(encoding_low),
        }
    }
    #[inline]
    pub fn interval(&mut self, low: u32, width: u32, total: u32) -> Result<(), CodecError> {
        match self {
            Self::Decode(r) => r.remove(low, width),
            Self::Encode(w) => w.encode(low, width, total),
        }
    }
    #[inline]
    pub fn uniform(&mut self, total: u32, expected: u32) -> Result<u32, CodecError> {
        let symbol = self.threshold(total, expected)?;
        self.interval(symbol, 1, total)?;
        Ok(symbol)
    }
    #[inline]
    pub fn bit(
        &mut self,
        probability: u32,
        total: u32,
        expected: bool,
    ) -> Result<bool, CodecError> {
        if probability > total {
            return Err(CodecError::InvalidData);
        }
        let hit = self.threshold(total, if expected { 0 } else { probability })? < probability;
        self.interval(
            if hit { 0 } else { probability },
            if hit {
                probability
            } else {
                total - probability
            },
            total,
        )?;
        Ok(hit)
    }
}
