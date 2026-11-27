//! Independent UHA03 PPM state, bounded decoding and dictionary/text expansion.
mod channels;
mod coding;
mod frequencies;
mod history;
mod length;
mod literal;
mod matches;
mod model;
mod orders;
mod predictor;
mod prices;
mod promote;
mod records;
mod tables;
mod text;

use crate::{decoders::legacy03::range::RangeDecoder, error::CodecError};
pub(super) use model::Ppm;
impl Ppm {
    pub fn decode(
        &mut self,
        input: &[u8],
        output: &mut [u8],
        order: u8,
        flags: u8,
        ends: &[u32],
    ) -> Result<(), CodecError> {
        self.prepare(order, flags, ends)?;
        if output.is_empty() {
            return Ok(());
        }
        let mut reader = RangeDecoder::new(input)?;
        self.header(&mut reader)?;
        let mut written = 0;
        let mut idle = 0;
        while written < output.len() {
            let before = written;
            if written as u32 >= self.trigger {
                self.promote(written)?;
            }
            if written as u32 >= self.boundary {
                self.block(&mut reader, ends, output.len(), written)?;
            }
            let matched = self.match_token(&mut reader, output, &mut written)?;
            if !matched {
                self.literal(&mut reader, output, &mut written)?;
            }
            if written == before {
                idle += 1;
                if idle > 1024 {
                    return Err(CodecError::InvalidData);
                }
            } else {
                idle = 0;
            }
        }
        Ok(())
    }
}
