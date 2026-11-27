//! Owned legacy 0.4 codec dispatch. Container decryption and filters stay outside.
mod alz;
pub(crate) mod lz78;
mod lzp;
mod ppm;
use crate::{
    context::DecodeContext,
    error::CodecError,
    options::FormatVersion,
    progress::{ProgressEvent, Stage},
};
#[derive(Default)]
pub struct LegacyDecoder {
    alz: alz::Alz,
    lz78: lz78::Lz78,
    lzp: lzp::Lzp,
    ppm: ppm::Ppm,
    output: Vec<u8>,
}
impl LegacyDecoder {
    pub fn new() -> Self {
        Self::default()
    }
    pub fn reset(&mut self) {
        *self = Self::default();
    }
    pub fn decode(
        &mut self,
        input: &[u8],
        output: &mut [u8],
        ends: &[u32],
        context: &mut DecodeContext<'_>,
    ) -> Result<(), CodecError> {
        self.decode_with(input, output.len(), ends, context, |bytes| {
            output.copy_from_slice(bytes)
        })
    }
    fn decode_with(
        &mut self,
        input: &[u8],
        size: usize,
        ends: &[u32],
        context: &mut DecodeContext<'_>,
        write: impl FnOnce(&[u8]),
    ) -> Result<(), CodecError> {
        if context.options.version != FormatVersion::Uha04 {
            return Err(CodecError::UnsupportedVersion(
                context.options.version as u8,
            ));
        }
        let order = context.options.order.value();
        if size > u32::MAX as usize {
            return Err(CodecError::SizeLimitExceeded {
                size: size as u64,
                limit: u32::MAX as u64,
            });
        }
        if ends.windows(2).any(|p| p[0] > p[1])
            || ends.last().is_some_and(|&end| end as usize != size)
        {
            return Err(CodecError::InvalidData);
        }
        self.output.clear();
        self.output
            .try_reserve(size)
            .map_err(|_| CodecError::AllocationFailed)?;
        self.output.resize(size, 0);
        context.progress.update(ProgressEvent {
            stage: Stage::Decompressing,
            completed: 0,
            total: Some(size as u64),
            packed: 0,
        });
        match order {
            0 => self
                .output
                .copy_from_slice(input.get(..size).ok_or(CodecError::UnexpectedEndOfInput)?),
            1 => super::rle::decode(input, &mut self.output)?,
            2..=7 => self.lz78.decode(input, &mut self.output, order)?,
            8..=23 => self.lzp.decode(input, &mut self.output, order, ends)?,
            24..=39 => self.ppm.decode(
                input,
                &mut self.output,
                order,
                context.options.filters.bits(),
                ends,
            )?,
            40..=87 => self.alz.decode(input, &mut self.output, order, ends)?,
            _ => unreachable!(),
        }
        write(&self.output);
        context.progress.update(ProgressEvent {
            stage: Stage::Decompressing,
            completed: size as u64,
            total: Some(size as u64),
            packed: input.len() as u64,
        });
        Ok(())
    }
}
