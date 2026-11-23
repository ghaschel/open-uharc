//! Checked PPM decoding with reusable, independently owned model state.
use crate::{
    context::DecodeContext,
    error::CodecError,
    options::FormatVersion,
    progress::{ProgressEvent, Stage},
    shared::{
        ppm::{PpmModel, coding::Coding},
        rangecoder::RangeDecoder,
    },
};
#[derive(Default)]
pub struct PpmDecoder {
    model: PpmModel,
    output: Vec<u8>,
}
impl PpmDecoder {
    pub fn new() -> Self {
        Self::default()
    }
    pub fn reset(&mut self) {
        self.model = PpmModel::default();
        self.output.clear();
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
        let order = context.options.order.value();
        if context.options.version != FormatVersion::Uha06 {
            return Err(CodecError::UnsupportedVersion(
                context.options.version as u8,
            ));
        }
        if !(24..=39).contains(&order) {
            return Err(CodecError::UnsupportedOrder(order));
        }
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
        if size == 0 {
            self.reset();
            return Ok(());
        }
        self.output.clear();
        self.output
            .try_reserve(size.checked_add(32).ok_or(CodecError::AllocationFailed)?)
            .map_err(|_| CodecError::AllocationFailed)?;
        self.model.prepare(order)?;
        let m = &mut self.model;
        m.blk_len4 = size as u32;
        let mut reader = RangeDecoder::new(input)?;
        m.read_header(&mut Coding::Decode(&mut reader))?;
        let mut member = 0;
        let mut next = m.boundary(ends, &mut member, 0, size);
        m.read_block(&mut Coding::Decode(&mut reader))?;
        if m.byte_class != 0 {
            m.byte_reset()?;
        }
        let mut checkpoint = 0;
        let mut idle = 0;
        while self.output.len() < size {
            let position = self.output.len();
            if position >= checkpoint {
                context.progress.update(ProgressEvent {
                    stage: Stage::Decompressing,
                    completed: position as u64,
                    total: Some(size as u64),
                    packed: reader.position() as u64,
                });
                checkpoint = position + 65536;
            }
            if position >= m.e0_blk_len as usize {
                m.promote_bytes()?;
                m.byte_reset()?;
                next = position;
            }
            if position >= next {
                next = m.boundary(ends, &mut member, next, size);
                m.read_block(&mut Coding::Decode(&mut reader))?;
                if m.byte_class != 0 {
                    m.byte_block_reset()?;
                }
                m.out_count = position as u32;
            }
            let matched = m.match_decode(&mut Coding::Decode(&mut reader))?;
            if matched.lzp_ctx >= 0 {
                m.lzp_update(matched.lzp_ctx as usize, matched.lzp_cls as usize)?;
                if matched.lzp_cls != 1 {
                    m.lzp_nomatch();
                }
            }
            if matched.is_match != 0 {
                for i in 0..matched.raw_len as usize {
                    if self.output.len() >= size {
                        break;
                    }
                    m.match_maintain(
                        matched.raw_syms[i],
                        matched.raw_len as usize - i <= 8,
                        &mut self.output,
                    )?;
                }
            } else {
                m.b8 = 0;
                m.literal(&mut Coding::Decode(&mut reader), &mut self.output, None)?;
            }
            if self.output.len() > size {
                return Err(CodecError::InvalidData);
            }
            if self.output.len() == position {
                idle += 1;
                if idle > 1024 {
                    return Err(CodecError::InvalidData);
                }
            } else {
                idle = 0;
            }
        }
        write(&self.output);
        context.progress.update(ProgressEvent {
            stage: Stage::Decompressing,
            completed: size as u64,
            total: Some(size as u64),
            packed: reader.position() as u64,
        });
        Ok(())
    }
}
