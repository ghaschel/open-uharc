//! UHARC order-0/1 RLE encoding.
use crate::error::CodecError;

pub fn encode(input: &[u8]) -> Result<Vec<u8>, CodecError> {
    encode_with_progress(input, |_, _| {})
}

/// Report input bytes scanned and output bytes emitted. Empty input has no events.
pub fn encode_with_progress(
    input: &[u8],
    mut progress: impl FnMut(usize, usize),
) -> Result<Vec<u8>, CodecError> {
    let mut output = Vec::new();
    if input.is_empty() {
        return Ok(output);
    }
    output
        .try_reserve(input.len())
        .map_err(|_| CodecError::AllocationFailed)?;
    let mut escape = 0xed_u8;
    let mut position = 0;
    let mut progress_next = 65536;
    progress(0, 0);

    while position < input.len() {
        if position >= progress_next {
            progress(position, output.len());
            progress_next = position.saturating_add(65536);
        }
        let byte = input[position];
        let mut end = position + 1;
        while end < input.len() && input[end] == byte {
            end += 1;
            if end >= progress_next && end < input.len() {
                progress(end, output.len());
                progress_next = end.saturating_add(65536);
            }
        }
        let mut count = end - position;
        let tag = escape.wrapping_add(1);
        while count > 65535 {
            append(&mut output, &[tag, 255, 255, 255, byte])?;
            count -= 65535;
        }
        match count {
            1 | 2 if byte == escape || byte == tag => {
                let selector = (u8::from(byte == tag)) + if count == 2 { 2 } else { 0 };
                append(&mut output, &[tag, selector])?;
                escape = escape.wrapping_sub(0x40);
            }
            1 => append(&mut output, &[byte])?,
            2 => append(&mut output, &[byte, byte])?,
            3 => append(&mut output, &[escape, byte])?,
            4..=254 => append(&mut output, &[tag, count as u8, byte])?,
            _ => {
                let length = (count as u16).to_le_bytes();
                append(&mut output, &[tag, 255, length[0], length[1], byte])?;
            }
        }
        position = end;
    }
    progress(input.len(), output.len());
    Ok(output)
}

fn append(output: &mut Vec<u8>, bytes: &[u8]) -> Result<(), CodecError> {
    output
        .try_reserve(bytes.len())
        .map_err(|_| CodecError::AllocationFailed)?;
    output.extend_from_slice(bytes);
    Ok(())
}

/// Encode a complete payload with this operation's explicit configuration.
pub fn encode_with_context(
    input: &[u8],
    context: &mut crate::context::EncodeContext<'_>,
) -> Result<Vec<u8>, CodecError> {
    use crate::{
        options::CompressionMode,
        progress::{ProgressEvent, Stage},
    };
    if context.options.mode != CompressionMode::Rle {
        return Err(CodecError::InvalidData);
    }
    context.options.codec_order(input.len() as u64)?;
    let mut report = |completed: usize, packed: usize| {
        context.progress.update(ProgressEvent {
            stage: Stage::Compressing(CompressionMode::Rle),
            completed: completed as u64,
            total: Some(input.len() as u64),
            packed: packed as u64,
        })
    };
    if input.is_empty() {
        report(0, 0);
    }
    encode_with_progress(input, report)
}
