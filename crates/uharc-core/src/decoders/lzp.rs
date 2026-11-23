//! Checked LZP decoding. Ring history is initialized and overlapping copies are sequential.
use crate::{
    context::DecodeContext,
    error::CodecError,
    options::FormatVersion,
    progress::{ProgressEvent, Stage},
    shared::{
        lzp::{Boundaries, LzpState},
        rangecoder::RangeDecoder,
    },
};
#[derive(Default)]
pub struct LzpDecoder {
    state: LzpState,
}
impl LzpDecoder {
    pub fn new() -> Self {
        Self::default()
    }
    pub fn reset(&mut self) {
        self.state.reset();
    }
    pub fn decode(
        &mut self,
        input: &[u8],
        output: &mut [u8],
        member_ends: &[u32],
        context: &mut DecodeContext<'_>,
    ) -> Result<(), CodecError> {
        self.decode_with(input, output.len(), member_ends, context, |i, b| {
            output[i] = b
        })
    }
    fn decode_with(
        &mut self,
        input: &[u8],
        total: usize,
        member_ends: &[u32],
        context: &mut DecodeContext<'_>,
        mut write: impl FnMut(usize, u8),
    ) -> Result<(), CodecError> {
        if context.options.version != FormatVersion::Uha06 {
            return Err(CodecError::UnsupportedVersion(
                context.options.version as u8,
            ));
        }
        let order = context.options.order.value();
        if !(8..=23).contains(&order) {
            return Err(CodecError::UnsupportedOrder(order));
        }
        let mut boundaries = Boundaries::new(total, member_ends)?;
        if total == 0 {
            return Ok(());
        }
        let mut reader = RangeDecoder::new(input)?;
        self.state.prepare(order)?;
        let state = &mut self.state;
        let mut checkpoint = 65536;
        report(context, 0, total, reader.position());
        while state.position < total {
            if state.position >= checkpoint {
                report(context, state.position, total, reader.position());
                checkpoint = state.position + 65536;
            }
            if state.position >= boundaries.next {
                state.reset_models();
                boundaries.advance();
            }
            if let Some(candidate) = state.candidate()
                && let Some((start, count)) =
                    state.decode_match(&mut reader, candidate, total - state.position)?
            {
                for i in 0..count {
                    let byte = state.history_byte(start + i);
                    write(state.position, !byte);
                    state.put(byte);
                }
                if count != 0 {
                    continue;
                }
            }
            let ctx = state.literal_context();
            let symbol = state
                .model
                .decode(&mut reader, ctx, state.excluded_literal())?;
            state.model.update(ctx, symbol);
            state.after_literal(symbol);
            write(state.position, !symbol);
            state.put(symbol);
        }
        report(context, total, total, reader.position());
        Ok(())
    }
}
fn report(context: &mut DecodeContext<'_>, completed: usize, total: usize, packed: usize) {
    context.progress.update(ProgressEvent {
        stage: Stage::Decompressing,
        completed: completed as u64,
        total: Some(total as u64),
        packed: packed as u64,
    });
}
