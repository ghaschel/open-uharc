//! PPM encoding with owned predictors, class selection and range output.
use crate::{
    context::EncodeContext,
    error::CodecError,
    options::{CodecOrder, CompressionMode, DictionarySetting},
    progress::{ProgressEvent, Stage},
    shared::{
        ppm::{PpmModel, coding::Coding, selection::Selection, text},
        rangecoder::RangeEncoder,
    },
};
/// Classification of original members, retained while reversible filters run.
#[derive(Clone, Copy)]
pub struct PpmTextProfile {
    size: usize,
    raw: bool,
    text_end: usize,
}
fn validate(size: usize, ends: &[u32]) -> Result<(), CodecError> {
    if size > u32::MAX as usize {
        return Err(CodecError::SizeLimitExceeded {
            size: size as u64,
            limit: u32::MAX as u64,
        });
    }
    if ends.windows(2).any(|w| w[0] > w[1]) || ends.last().is_some_and(|&end| end as usize != size)
    {
        return Err(CodecError::InvalidData);
    }
    Ok(())
}
impl PpmTextProfile {
    pub fn from_members(original: &[u8], ends: &[u32]) -> Result<Self, CodecError> {
        validate(original.len(), ends)?;
        let mut start = 0;
        let mut prefix = 0;
        let mut first = None;
        for end in ends
            .iter()
            .copied()
            .map(|e| e as usize)
            .chain(std::iter::once(original.len()))
        {
            if end > start {
                let raw = text::raw_bytes(&original[start..end]);
                if first.is_none() {
                    first = Some(raw);
                }
                if raw {
                    break;
                }
                prefix = end;
            }
            start = end;
        }
        Ok(Self {
            size: original.len(),
            raw: first.unwrap_or(false),
            text_end: if prefix == 0 { original.len() } else { prefix },
        })
    }
}
#[derive(Default)]
pub struct PpmEncoder {
    model: PpmModel,
    selection: Selection,
    symbols: Vec<u8>,
    output: Vec<u8>,
}
impl PpmEncoder {
    pub fn new() -> Self {
        Self::default()
    }
    pub fn reset(&mut self) {
        self.model = PpmModel::default();
        self.selection = Selection::default();
        self.symbols.clear();
        self.output.clear();
    }
    pub fn encode(
        &mut self,
        input: &[u8],
        ends: &[u32],
        context: &mut EncodeContext<'_>,
    ) -> Result<Vec<u8>, CodecError> {
        let order = context.options.codec_order(input.len() as u64)?;
        self.encode_with_order(input, ends, order, context)
    }
    pub fn encode_with_order(
        &mut self,
        input: &[u8],
        ends: &[u32],
        order: CodecOrder,
        context: &mut EncodeContext<'_>,
    ) -> Result<Vec<u8>, CodecError> {
        let profile = PpmTextProfile::from_members(input, ends)?;
        self.encode_preclassified(input, ends, order, profile, context)
    }
    pub fn encode_preclassified(
        &mut self,
        input: &[u8],
        ends: &[u32],
        order: CodecOrder,
        profile: PpmTextProfile,
        context: &mut EncodeContext<'_>,
    ) -> Result<Vec<u8>, CodecError> {
        validate(input.len(), ends)?;
        if context.options.mode != CompressionMode::Ppm
            || order.mode() != CompressionMode::Ppm
            || profile.size != input.len()
        {
            return Err(CodecError::InvalidData);
        }
        if input.is_empty() {
            self.reset();
            return Ok(Vec::new());
        }
        self.model.prepare(order.value())?;
        self.output.clear();
        self.output
            .try_reserve(
                input
                    .len()
                    .checked_add(32)
                    .ok_or(CodecError::AllocationFailed)?,
            )
            .map_err(|_| CodecError::AllocationFailed)?;
        text::symbols(
            input,
            if profile.raw { 0 } else { profile.text_end },
            &mut self.symbols,
        )?;
        let m = &mut self.model;
        m.blk_len4 = input.len() as u32;
        m.byte_class = u8::from(profile.raw);
        m.e0_blk_len = if profile.raw {
            input.len() as u32
        } else {
            profile.text_end as u32
        };
        let mut writer = RangeEncoder::new();
        writer.encode(u32::from(m.byte_class), 1, 2)?;
        if !profile.raw {
            let mut rest = profile.text_end as u32;
            loop {
                writer.encode(rest & 2047, 1, 2048)?;
                rest >>= 11;
                writer.encode(u32::from(rest != 0), 1, 2)?;
                if rest == 0 {
                    break;
                }
            }
            m.detr_thr2 = profile.text_end as u32;
        }
        let mut member = 0;
        let mut next = m.boundary(ends, &mut member, 0, input.len());
        self.selection
            .prepare(context.options.multimedia, next, 0)?;
        let first_size = ends
            .iter()
            .copied()
            .find(|&end| end != 0)
            .map_or(input.len(), |end| end as usize);
        self.selection.initial(input, first_size, profile.raw)?;
        m.block_reset();
        self.selection.frontier(m, input, 0, ends)?;
        write_block(m, &mut writer, self.selection.class)?;
        if profile.raw {
            m.byte_reset()?;
        }
        self.selection.node(m, &mut writer, input, 0, None)?;
        let mut cursor = 0;
        let mut checkpoint = 0;
        while cursor < self.symbols.len() {
            let position = self.output.len();
            if position >= checkpoint {
                report(context, position, input.len(), writer.len());
                checkpoint = position + 65536;
            }
            if position < input.len() && position >= m.e0_blk_len as usize {
                m.promote_bytes()?;
                m.byte_reset()?;
                next = position;
            }
            while position >= next && next < input.len() {
                let boundary = m.boundary(ends, &mut member, next, input.len());
                if boundary <= next {
                    return Err(CodecError::InvalidData);
                }
                next = boundary;
                self.selection.bound = next;
                self.selection.frontier(m, input, position, ends)?;
                write_block(m, &mut writer, self.selection.class)?;
                if m.byte_class != 0 {
                    m.byte_block_reset()?;
                }
                m.out_count = position as u32;
            }
            m.out_count = position as u32;
            let selection = &mut self.selection;
            let matched = m.match_encode(
                &mut writer,
                &self.symbols[cursor..],
                context.options.dictionary != DictionarySetting::Disabled,
                |model, writer, ctx| {
                    selection.node(model, writer, input, model.out_count as usize, Some(ctx))
                },
            )?;
            if matched.lzp_ctx >= 0 {
                m.lzp_update(matched.lzp_ctx as usize, matched.lzp_cls as usize)?;
                if matched.lzp_cls != 1 {
                    m.lzp_nomatch();
                }
            }
            if matched.is_match != 0 {
                for i in 0..matched.raw_len as usize {
                    if self.output.len() >= input.len() {
                        break;
                    }
                    m.match_maintain(
                        matched.raw_syms[i],
                        matched.raw_len as usize - i <= 8,
                        &mut self.output,
                    )?;
                }
                cursor += matched.raw_len as usize;
            } else {
                m.b8 = 0;
                let target = self.symbols[cursor];
                let symbol = m.literal(
                    &mut Coding::Encode(&mut writer),
                    &mut self.output,
                    Some(target),
                )?;
                if symbol != target {
                    return Err(CodecError::InvalidData);
                }
                cursor += 1;
            }
            if self.output.len() > input.len() {
                return Err(CodecError::InvalidData);
            }
        }
        if self.output != input {
            return Err(CodecError::InvalidData);
        }
        writer.flush()?;
        report(context, input.len(), input.len(), writer.len());
        writer.finish()
    }
}
fn write_block(
    model: &mut PpmModel,
    writer: &mut RangeEncoder,
    class: usize,
) -> Result<(), CodecError> {
    model.block_reset();
    writer.encode(class as u32, 1, 10)?;
    model.c20 = 10;
    model.c24 = class as u32;
    model.c28 = class as u32 + 1;
    model.select_class(class as u8)
}
fn report(context: &mut EncodeContext<'_>, completed: usize, total: usize, packed: usize) {
    context.progress.update(ProgressEvent {
        stage: Stage::Compressing(CompressionMode::Ppm),
        completed: completed as u64,
        total: Some(total as u64),
        packed: packed as u64,
    });
}
