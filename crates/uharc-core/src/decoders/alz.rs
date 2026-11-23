//! Bounded ALZ decoding with owned, reusable dictionary and probability models.
use crate::{
    context::DecodeContext,
    error::CodecError,
    options::FormatVersion,
    progress::{ProgressEvent, Stage},
    shared::{alz::codec::CodecModel, rangecoder::RangeDecoder},
};

#[derive(Default)]
pub struct AlzDecoder {
    model: CodecModel,
}
impl AlzDecoder {
    pub fn new() -> Self {
        Self::default()
    }
    pub fn reset(&mut self) {
        self.model.reset();
    }
    pub fn decode(
        &mut self,
        input: &[u8],
        output: &mut [u8],
        member_ends: &[u32],
        context: &mut DecodeContext<'_>,
    ) -> Result<(), CodecError> {
        self.decode_with(input, output.len(), member_ends, context, |i, b| {
            output[i..i + b.len()].copy_from_slice(b)
        })
    }
    fn decode_with(
        &mut self,
        input: &[u8],
        size: usize,
        ends: &[u32],
        context: &mut DecodeContext<'_>,
        mut write: impl FnMut(usize, &[u8]),
    ) -> Result<(), CodecError> {
        if context.options.version != FormatVersion::Uha06 {
            return Err(CodecError::UnsupportedVersion(
                context.options.version as u8,
            ));
        }
        let order = context.options.order.value();
        if !(40..=87).contains(&order) {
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
        let mut reader = RangeDecoder::new(input)?;
        self.model.prepare(order)?;
        let m = &mut self.model;
        m.escape(&mut reader)?;
        let mut member = 0;
        let mut next = boundary(ends, &mut member, 0, size);
        let mut checkpoint = 65536;
        report(context, 0, size, reader.position());
        while (m.state.output_pos as usize) < size {
            let position = m.state.output_pos as usize;
            if position >= checkpoint {
                report(context, position, size, reader.position());
                checkpoint = position + 65536;
            }
            if position >= next {
                m.rebuild(&mut reader)?;
                next = boundary(ends, &mut member, next, size);
            }
            let mut escapes = 0;
            let token = loop {
                let token = m.decode_token(&mut reader)?;
                if token != 0 {
                    break token;
                }
                m.escape(&mut reader)?;
                escapes += 1;
                if escapes > 64 {
                    return Err(CodecError::InvalidData);
                }
            };
            if token == 4 {
                let byte = m.literal(&mut reader)?;
                m.bytes.predicted = None;
                write(position, &[byte]);
                m.put(byte);
                m.side_update(byte);
                m.state.repeat_run = 0;
            } else {
                let (distance, count) = m.decode_match(&mut reader, token)?;
                if count > size - position {
                    return Err(CodecError::InvalidData);
                }
                let before = m.state.window_pos;
                if m.state.escape_selector == 0 {
                    m.copy_plain(distance, count);
                    let start = before as usize;
                    let first = count.min(m.history.len() - start);
                    write(position, &m.history[start..start + first]);
                    if first < count {
                        write(position + first, &m.history[..count - first]);
                    }
                } else {
                    // Multimedia history advances once per byte, including overlap.
                    for i in 0..count {
                        let byte = m.previous(distance);
                        write(position + i, &[byte]);
                        m.put(byte);
                        m.side_update(byte);
                    }
                }
                m.state.match_flag_byte = u8::from(count != 255);
                if count != 255 {
                    let tail = before
                        .wrapping_sub(distance.max(1))
                        .wrapping_add(count as u32)
                        & m.mask;
                    m.state.last_match_tail = m.history[tail as usize];
                    m.bytes.predicted = Some(m.state.last_match_tail);
                    m.state.repeat_run = 0;
                } else {
                    m.bytes.predicted = None;
                    m.state.repeat_run = m.state.repeat_run.wrapping_add(1);
                }
            }
        }
        report(context, size, size, reader.position());
        Ok(())
    }
}
fn boundary(ends: &[u32], member: &mut usize, previous: usize, size: usize) -> usize {
    let target = previous + (size - previous).min(0x20000);
    while *member < ends.len() && (ends[*member] as usize) < target {
        *member += 1;
    }
    ends.get(*member).map_or(size, |&end| end as usize)
}
fn report(context: &mut DecodeContext<'_>, completed: usize, total: usize, packed: usize) {
    context.progress.update(ProgressEvent {
        stage: Stage::Decompressing,
        completed: completed as u64,
        total: Some(total as u64),
        packed: packed as u64,
    });
}
