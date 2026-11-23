//! Bounded inverse PPM symbol transform.
use super::{state::Detransform, tables::*};
use crate::error::CodecError;
impl Detransform {
    pub(crate) fn emit(
        &mut self,
        symbol: u8,
        count: u32,
        first: u32,
        second: u32,
        out: &mut Vec<u8>,
    ) -> Result<(), CodecError> {
        let byte = !symbol;
        let flag = self.flag;
        if flag == 1 {
            self.flag = 0;
            if count < first {
                let index = u32::from(self.arg)
                    .wrapping_sub(166)
                    .wrapping_mul(11)
                    .wrapping_add(byte.into()) as usize;
                out.push(*DetrEsc.get(index).ok_or(CodecError::InvalidData)?);
            } else if byte == 254 {
                out.push(254);
            } else {
                out.extend_from_slice(&[0, 0, 3, 3, byte]);
            }
            return Ok(());
        }
        if count >= first && byte == 254 {
            self.flag = 1;
            return Ok(());
        }
        if count >= second || byte < 128 && flag == 0 {
            out.push(byte);
            return Ok(());
        }
        let class = DetrClass[byte as usize];
        match class {
            200..=255 => {
                out.push(byte.wrapping_sub(flag));
                self.flag = 0;
            }
            100 => {
                self.arg = byte;
                self.flag = 1;
            }
            99 => {
                self.flag = 32;
            }
            _ => {
                let offset = usize::from(
                    *DetrStrOff
                        .get(class as usize)
                        .ok_or(CodecError::InvalidData)?,
                );
                let count = usize::from(DetrStrLen[class as usize]);
                let bytes = DetrStrData
                    .get(offset..offset + count)
                    .ok_or(CodecError::InvalidData)?;
                for (i, &b) in bytes.iter().enumerate() {
                    out.push((!b).wrapping_sub(if flag != 0 && i == 0 { 32 } else { 0 }));
                }
                self.flag = 0;
            }
        }
        Ok(())
    }
}
