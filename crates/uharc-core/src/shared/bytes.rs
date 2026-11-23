//! Checked borrowed byte input. Reading beyond the end never fabricates bytes.
use crate::error::CodecError;

#[derive(Clone, Debug)]
pub struct ByteReader<'a> {
    bytes: &'a [u8],
    position: usize,
}
impl<'a> ByteReader<'a> {
    pub fn new(bytes: &'a [u8]) -> Self {
        Self { bytes, position: 0 }
    }
    pub fn position(&self) -> usize {
        self.position
    }
    pub fn remaining(&self) -> usize {
        self.bytes.len() - self.position
    }
    pub fn byte(&mut self) -> Result<u8, CodecError> {
        let value = *self
            .bytes
            .get(self.position)
            .ok_or(CodecError::UnexpectedEndOfInput)?;
        self.position += 1;
        Ok(value)
    }
    pub fn take(&mut self, length: usize) -> Result<&'a [u8], CodecError> {
        if length > self.remaining() {
            return Err(CodecError::UnexpectedEndOfInput);
        }
        let start = self.position;
        self.position += length;
        Ok(&self.bytes[start..self.position])
    }
    pub fn le_u16(&mut self) -> Result<u16, CodecError> {
        let b = self.take(2)?;
        Ok(u16::from_le_bytes([b[0], b[1]]))
    }
    pub fn le_u32(&mut self) -> Result<u32, CodecError> {
        let b = self.take(4)?;
        Ok(u32::from_le_bytes([b[0], b[1], b[2], b[3]]))
    }
}
