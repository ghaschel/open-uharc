//! UHARC RLE decoding into a caller-sized buffer.
use crate::error::CodecError;

/// Fill exactly `output.len()` bytes. As in UHARC, any trailing input is ignored.
/// On failure, successfully decoded prefixes remain in the output buffer.
pub fn decode(input: &[u8], mut output: &mut [u8]) -> Result<(), CodecError> {
    let mut input = input.iter().copied();
    let mut escape = 0xed_u8;
    while !output.is_empty() {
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
        if count > output.len() {
            return Err(CodecError::InvalidData);
        }
        let (run, remaining) = output.split_at_mut(count);
        run.fill(value);
        output = remaining;
    }
    Ok(())
}
