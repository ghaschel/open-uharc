//! UHARC RLE decoding into a caller-sized buffer.
use crate::error::CodecError;

/// Fill exactly `output.len()` bytes. As in UHARC, any trailing input is ignored.
/// On failure, successfully decoded prefixes remain in the output buffer.
pub fn decode(input: &[u8], output: &mut [u8]) -> Result<(), CodecError> {
    let output_length = output.len();
    let mut input = input.iter();
    let mut escape = 0xed_u8;
    let mut position = 0;
    while position < output_length {
        let byte = input.next().copied().ok_or(CodecError::InvalidData)?;
        let tag = escape.wrapping_add(1);
        if byte != escape && byte != tag {
            output[position] = byte;
            position += 1;
            let remaining = input.as_slice();
            let limit = remaining.len().min(output_length - position);
            // Keep short literals and consecutive run tokens on the scalar path.
            if limit >= 8 && remaining[0] != escape && remaining[0] != tag {
                let literals = literal_prefix(&remaining[..limit], escape);
                output[position..position + literals].copy_from_slice(&remaining[..literals]);
                position += literals;
                input = remaining[literals..].iter();
            }
            continue;
        }
        if byte == escape {
            let value = input.next().copied().ok_or(CodecError::InvalidData)?;
            if output_length - position < 3 {
                return Err(CodecError::InvalidData);
            }
            output[position..position + 3].copy_from_slice(&[value; 3]);
            position += 3;
            continue;
        }
        let (value, count) = {
            let selector = input.next().copied().ok_or(CodecError::InvalidData)?;
            match selector {
                0..=3 => {
                    let value = if selector & 1 == 0 { escape } else { tag };
                    let count = if selector < 2 { 1 } else { 2 };
                    if count > output_length - position {
                        return Err(CodecError::InvalidData);
                    }
                    output[position] = value;
                    if count == 2 {
                        output[position + 1] = value;
                    }
                    position += count;
                    escape = escape.wrapping_sub(0x40);
                    continue;
                }
                255 => {
                    let low = input.next().copied().ok_or(CodecError::InvalidData)?;
                    let high = input.next().copied().ok_or(CodecError::InvalidData)?;
                    let value = input.next().copied().ok_or(CodecError::InvalidData)?;
                    (value, usize::from(u16::from_le_bytes([low, high])))
                }
                _ => (
                    input.next().copied().ok_or(CodecError::InvalidData)?,
                    usize::from(selector),
                ),
            }
        };
        if count > output_length - position {
            return Err(CodecError::InvalidData);
        }
        output[position..position + count].fill(value);
        position += count;
    }
    Ok(())
}

/// Find ordinary bytes without reading past either the input or output boundary.
fn literal_prefix(input: &[u8], escape: u8) -> usize {
    let repeated_escape = u64::from_ne_bytes([escape; 8]);
    let repeated_tag = u64::from_ne_bytes([escape.wrapping_add(1); 8]);
    let mut length = 0;
    for bytes in input.as_chunks::<8>().0 {
        let word = u64::from_ne_bytes(*bytes);
        if has_zero_byte(word ^ repeated_escape) || has_zero_byte(word ^ repeated_tag) {
            break;
        }
        length += 8;
    }
    length
        + input[length..]
            .iter()
            .take_while(|&&b| b != escape && b != escape.wrapping_add(1))
            .count()
}

fn has_zero_byte(word: u64) -> bool {
    // A zero lane borrows into its high bit; the inverted word suppresses
    // high-bit bytes. Only the existence of a zero matters, on either endian.
    word.wrapping_sub(0x0101_0101_0101_0101) & !word & 0x8080_8080_8080_8080 != 0
}
