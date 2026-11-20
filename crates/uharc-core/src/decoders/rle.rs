//! UHARC RLE decoding into a caller-sized buffer.
use crate::error::CodecError;
use std::mem::MaybeUninit;

/// Fill exactly `output.len()` bytes. As in UHARC, any trailing input is ignored.
/// On failure, successfully decoded prefixes remain in the output buffer.
pub fn decode(input: &[u8], output: &mut [u8]) -> Result<(), CodecError> {
    decode_runs(input, output.len(), |start, end, value| {
        output[start..end].fill(value)
    })
}

/// Decode into storage that may be uninitialized, such as a C malloc buffer.
/// On success every output byte is initialized. On error only complete prefix
/// runs were written; callers must not read the remaining uninitialized bytes.
/// The untouched suffix is preserved if the caller supplied initialized storage.
pub fn decode_uninit(input: &[u8], output: &mut [MaybeUninit<u8>]) -> Result<(), CodecError> {
    decode_runs(input, output.len(), |start, end, value| {
        output[start..end].fill(MaybeUninit::new(value));
    })
}

fn decode_runs(
    input: &[u8],
    output_length: usize,
    mut write_run: impl FnMut(usize, usize, u8),
) -> Result<(), CodecError> {
    let mut input = input.iter().copied();
    let mut escape = 0xed_u8;
    let mut position = 0;
    while position < output_length {
        let byte = input.next().ok_or(CodecError::InvalidData)?;
        let tag = escape.wrapping_add(1);
        let (value, count) = if byte == tag {
            let selector = input.next().ok_or(CodecError::InvalidData)?;
            match selector {
                0..=3 => {
                    let value = if selector & 1 == 0 { escape } else { tag };
                    escape = escape.wrapping_sub(0x40);
                    (value, if selector < 2 { 1 } else { 2 })
                }
                255 => {
                    let low = input.next().ok_or(CodecError::InvalidData)?;
                    let high = input.next().ok_or(CodecError::InvalidData)?;
                    let value = input.next().ok_or(CodecError::InvalidData)?;
                    (value, usize::from(u16::from_le_bytes([low, high])))
                }
                _ => (
                    input.next().ok_or(CodecError::InvalidData)?,
                    usize::from(selector),
                ),
            }
        } else if byte == escape {
            (input.next().ok_or(CodecError::InvalidData)?, 3)
        } else {
            (byte, 1)
        };
        if count > output_length - position {
            return Err(CodecError::InvalidData);
        }
        write_run(position, position + count, value);
        position += count;
    }
    Ok(())
}
