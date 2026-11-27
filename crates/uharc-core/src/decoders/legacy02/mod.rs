//! Version 0.2 codecs and executable transform.
//! Errors can leave a partial output slice; callers must discard it on failure.
mod model;
mod tables;
use crate::error::CodecError;

pub fn decode(input: &[u8], output: &mut [u8], order: u8) -> Result<(), CodecError> {
    match order {
        0 => {
            output.copy_from_slice(
                input
                    .get(..output.len())
                    .ok_or(CodecError::UnexpectedEndOfInput)?,
            );
            Ok(())
        }
        1 => super::rle::decode(input, output),
        2..=7 => super::legacy04::lz78::Lz78::default().decode(input, output, order),
        8..=43 => model::decode(input, output, order),
        _ => Err(CodecError::UnsupportedOrder(order)),
    }
}

/// Original 0.2 E8/E9 transform, applied separately to each executable member.
pub fn inverse_executable(bytes: &mut [u8]) {
    if bytes.len() <= 15 || !matches!(&bytes[..2], b"MZ" | b"ZM") {
        return;
    }
    let length = bytes.len() as i64;
    let mut at = 0;
    while at < bytes.len() - 15 {
        if !matches!(bytes[at], 0xe8 | 0xe9) {
            at += 1;
            continue;
        }
        let value = i64::from(i32::from_le_bytes(
            bytes[at + 1..at + 5].try_into().unwrap(),
        ));
        let position = at as i64;
        let relative = if value > 0 && value < length {
            Some((if value == position { 0 } else { value }) - position)
        } else if value < 0 && value >= -position {
            Some(length + value)
        } else {
            None
        };
        if let Some(relative) = relative {
            bytes[at + 1..at + 5].copy_from_slice(&(relative as u32).to_le_bytes());
            at += 5;
        } else {
            at += 4;
        }
    }
}
