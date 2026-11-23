//! ALZ encoding with instance-owned models, match search and parser state.
use crate::{
    context::EncodeContext,
    error::CodecError,
    options::{CodecOrder, CompressionMode},
    shared::alz::parser::Parser,
};
#[derive(Default)]
pub struct AlzEncoder {
    parser: Parser,
}
impl AlzEncoder {
    pub fn new() -> Self {
        Self::default()
    }
    pub fn reset(&mut self) {
        self.parser.reset();
    }
    pub fn encode(
        &mut self,
        input: &[u8],
        member_ends: &[u32],
        context: &mut EncodeContext<'_>,
    ) -> Result<Vec<u8>, CodecError> {
        let order = context.options.codec_order(input.len() as u64)?;
        self.encode_with_order(input, member_ends, order, context)
    }
    pub fn encode_with_order(
        &mut self,
        input: &[u8],
        member_ends: &[u32],
        order: CodecOrder,
        context: &mut EncodeContext<'_>,
    ) -> Result<Vec<u8>, CodecError> {
        if !matches!(
            context.options.mode,
            CompressionMode::Alz1 | CompressionMode::Alz2 | CompressionMode::Alz3
        ) || order.mode() != context.options.mode
        {
            return Err(CodecError::InvalidData);
        }
        self.parser
            .encode(input, member_ends, order.value(), context)
    }
}
