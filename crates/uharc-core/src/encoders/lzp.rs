//! LZP encoding with owned history, adaptive models and explicit solid boundaries.
use crate::{
    context::EncodeContext,
    error::CodecError,
    options::CompressionMode,
    progress::{ProgressEvent, Stage},
    shared::{
        lzp::{Boundaries, LzpState},
        rangecoder::RangeEncoder,
    },
};
#[derive(Default)]
pub struct LzpEncoder {
    state: LzpState,
}
impl LzpEncoder {
    pub fn new() -> Self {
        Self::default()
    }
    pub fn reset(&mut self) {
        self.state.reset();
    }
    pub fn encode(
        &mut self,
        input: &[u8],
        member_ends: &[u32],
        context: &mut EncodeContext<'_>,
    ) -> Result<Vec<u8>, CodecError> {
        if context.options.mode != CompressionMode::Lzp {
            return Err(CodecError::InvalidData);
        }
        if input.is_empty() {
            Boundaries::new(0, member_ends)?;
            report(context, 0, 0, 0);
            return Ok(Vec::new());
        }
        let order = context.options.codec_order(input.len() as u64)?;
        self.encode_with_order(input, member_ends, order, context)
    }
    /// Metadata sections use a fixed wire order independent of their byte length.
    pub fn encode_with_order(
        &mut self,
        input: &[u8],
        member_ends: &[u32],
        order: crate::options::CodecOrder,
        context: &mut EncodeContext<'_>,
    ) -> Result<Vec<u8>, CodecError> {
        if context.options.mode != CompressionMode::Lzp {
            return Err(CodecError::InvalidData);
        }
        let mut boundaries = Boundaries::new(input.len(), member_ends)?;
        let mut writer = RangeEncoder::new();
        report(context, 0, input.len(), 0);
        self.state.prepare(order.value())?;
        let state = &mut self.state;
        let mut checkpoint = 65536;
        while state.position < input.len() {
            if state.position >= checkpoint {
                report(context, state.position, input.len(), writer.len());
                checkpoint = state.position + 65536;
            }
            if state.position >= boundaries.next {
                state.reset_models();
                boundaries.advance();
            }
            if let Some(candidate) = state.candidate()
                && let Some((start, count)) = state.encode_match(&mut writer, input, candidate)?
            {
                for i in 0..count {
                    state.put(state.history_byte(start + i));
                }
                if count != 0 {
                    continue;
                }
            }
            let ctx = state.literal_context();
            let symbol = !input[state.position];
            state
                .model
                .encode(&mut writer, ctx, state.excluded_literal(), symbol)?;
            state.model.update(ctx, symbol);
            state.after_literal(symbol);
            state.put(symbol);
        }
        let packed = writer.finish()?;
        report(context, input.len(), input.len(), packed.len());
        Ok(packed)
    }
}
fn report(context: &mut EncodeContext<'_>, completed: usize, total: usize, packed: usize) {
    context.progress.update(ProgressEvent {
        stage: Stage::Compressing(CompressionMode::Lzp),
        completed: completed as u64,
        total: Some(total as u64),
        packed: packed as u64,
    });
}
