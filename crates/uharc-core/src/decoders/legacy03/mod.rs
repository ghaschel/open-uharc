//! Version 0.3 codecs. Method numbers and arithmetic coding are version-specific.
//! Errors can leave a partial output slice; callers must discard it on failure.
mod combined;
mod combined_tables;
mod lzp;
mod ppm;
mod range;
use crate::error::CodecError;

#[derive(Default)]
pub struct LegacyDecoder {
    lz78: super::legacy04::lz78::Lz78,
    lzp: lzp::Lzp,
    ppm: ppm::Ppm,
}
impl LegacyDecoder {
    pub fn decode(
        &mut self,
        input: &[u8],
        output: &mut [u8],
        order: u8,
        ends: &[u32],
    ) -> Result<(), CodecError> {
        self.decode_with_flags(input, output, order, 0, ends)
    }
    /// Decode with the complete archive family byte, including PPM text flags.
    /// Member ends must be monotonic and terminate at the output length.
    pub fn decode_with_flags(
        &mut self,
        input: &[u8],
        output: &mut [u8],
        order: u8,
        flags: u8,
        ends: &[u32],
    ) -> Result<(), CodecError> {
        if ends.windows(2).any(|p| p[0] > p[1])
            || ends.last().is_some_and(|&n| n as usize != output.len())
        {
            return Err(CodecError::InvalidData);
        }
        match order {
            0 | 80 => {
                output.copy_from_slice(
                    input
                        .get(..output.len())
                        .ok_or(CodecError::UnexpectedEndOfInput)?,
                );
                Ok(())
            }
            1 => super::rle::decode(input, output),
            2..=7 => self.lz78.decode(input, output, order),
            8..=21 => self.lzp.decode(input, output, order, ends),
            22..=35 => self.ppm.decode(input, output, order, flags, ends),
            36..=79 => combined::decode(input, output, order),
            _ => Err(CodecError::UnsupportedOrder(order)),
        }
    }
}
