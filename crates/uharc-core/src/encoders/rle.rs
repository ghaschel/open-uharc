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
            if end - position == 8 {
                // Keep short runs scalar. Bound bulk scans by the next report
                // so progress still precedes token emission at the same byte.
                while end < input.len() {
                    let limit = input.len().min(progress_next);
                    end += run_prefix(&input[end..limit], byte);
                    if end >= progress_next && end < input.len() {
                        progress(end, output.len());
                        progress_next = end.saturating_add(65536);
                    }
                    if end < limit || end == input.len() {
                        break;
                    }
                }
                break;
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
            1 | 2 => {
                // Any preceding 65535-byte chunks of this run are already
                // emitted. Begin at the remaining one or two ordinary bytes.
                let start = end - count;
                let limit = input.len().min(progress_next) - start;
                let literals = literal_prefix(&input[start..], limit, escape);
                append(&mut output, &input[start..start + literals])?;
                position = start + literals;
                continue;
            }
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

// The caller has already matched the first eight bytes of this run. All loads
// stay inside the reporting segment; little-endian words identify the first
// mismatching byte in input order on every target.
fn run_prefix(input: &[u8], byte: u8) -> usize {
    let repeated = u64::from_le_bytes([byte; 8]);
    let mut length = 0;
    while input.len() - length >= 8 {
        let word = u64::from_le_bytes(input[length..length + 8].try_into().unwrap());
        let different = word ^ repeated;
        if different != 0 {
            return length + different.trailing_zeros() as usize / 8;
        }
        length += 8;
    }
    while length < input.len() && input[length] == byte {
        length += 1;
    }
    length
}

fn append(output: &mut Vec<u8>, bytes: &[u8]) -> Result<(), CodecError> {
    output
        .try_reserve(bytes.len())
        .map_err(|_| CodecError::AllocationFailed)?;
    output.extend_from_slice(bytes);
    Ok(())
}

/// Ordinary literals may contain pairs, but must stop before a three-byte run.
/// Look past the reporting limit to avoid splitting a run at that boundary.
fn literal_prefix(input: &[u8], limit: usize, escape: u8) -> usize {
    let repeated_escape = u64::from_ne_bytes([escape; 8]);
    let repeated_tag = u64::from_ne_bytes([escape.wrapping_add(1); 8]);
    let mut length = 0;
    while length + 8 <= limit && length + 10 <= input.len() {
        let word = u64::from_ne_bytes(input[length..length + 8].try_into().unwrap());
        let next = u64::from_ne_bytes(input[length + 1..length + 9].try_into().unwrap());
        let after = u64::from_ne_bytes(input[length + 2..length + 10].try_into().unwrap());
        if has_zero_byte(word ^ repeated_escape)
            || has_zero_byte(word ^ repeated_tag)
            || has_zero_byte((word ^ next) | (word ^ after))
        {
            break;
        }
        length += 8;
    }
    while length < limit {
        let byte = input[length];
        if byte == escape
            || byte == escape.wrapping_add(1)
            || (input.get(length + 1) == Some(&byte) && input.get(length + 2) == Some(&byte))
        {
            break;
        }
        length += 1;
    }
    length
}

fn has_zero_byte(word: u64) -> bool {
    // Test existence only: borrow propagation can mark adjacent lanes too.
    word.wrapping_sub(0x0101_0101_0101_0101) & !word & 0x8080_8080_8080_8080 != 0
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

#[cfg(test)]
mod tests {
    use super::literal_prefix;

    fn check(input: &[u8], escape: u8) {
        let marker = input
            .iter()
            .position(|&b| b == escape || b == escape.wrapping_add(1))
            .unwrap_or(input.len());
        let run = input
            .windows(3)
            .position(|w| w[0] == w[1] && w[1] == w[2])
            .unwrap_or(input.len());
        for limit in [0, 1.min(input.len()), input.len() / 2, input.len()] {
            assert_eq!(
                literal_prefix(input, limit, escape),
                marker.min(run).min(limit)
            );
        }
    }

    #[test]
    fn vector_boundaries_all_escape_values_and_exact_tails_match_scalar_search() {
        for escape in 0..=255_u8 {
            let padding = usize::from(escape % 16);
            for length in (0..=34).chain([63, 64, 65, 66]) {
                let plain: Vec<u8> = (0..padding + length)
                    .map(|i| escape.wrapping_add(2 + (i % 2) as u8))
                    .collect();
                check(&plain[padding..], escape);
                for start in 0..length {
                    for kind in 0..3 {
                        let mut input = plain.clone();
                        if kind < 2 {
                            input[padding + start] = escape.wrapping_add(kind);
                        } else {
                            input[padding + start..padding + (start + 3).min(length)]
                                .fill(escape.wrapping_add(4));
                        }
                        check(&input[padding..], escape);
                    }
                }
            }
        }
        // The token maximum and reporting boundary differ by one byte. A run
        // beginning before either limit still needs its two lookahead bytes.
        for escape in [0xed_u8, 0xad, 0x6d, 0x2d] {
            for start in 65527..65539 {
                for tail in 0..=3 {
                    let mut input: Vec<u8> = (0..start).map(|i| (i % 2) as u8).collect();
                    input.extend(std::iter::repeat_n(7, tail));
                    for limit in [65534, 65535, 65536, 65537] {
                        let limit = limit.min(input.len());
                        let expected = input
                            .windows(3)
                            .position(|bytes| bytes[0] == bytes[1] && bytes[1] == bytes[2])
                            .unwrap_or(input.len())
                            .min(limit);
                        assert_eq!(literal_prefix(&input, limit, escape), expected);
                    }
                }
            }
        }
    }

    #[test]
    fn literal_scan_stops_before_markers_and_runs_at_every_alignment() {
        for escape in [0xed_u8, 0xad, 0x6d, 0x2d] {
            for length in 0..40 {
                check(
                    &(0..length).map(|i| (i % 2) as u8).collect::<Vec<_>>(),
                    escape,
                );
            }
            for alignment in 0..16 {
                for byte in 0..=255 {
                    for count in 1..=4 {
                        let mut input: Vec<u8> =
                            (0..16 + alignment).map(|i| (i % 2) as u8).collect();
                        input.extend(std::iter::repeat_n(byte, count));
                        input.extend((0..24).map(|i| (i % 2) as u8));
                        check(&input, escape);
                    }
                }
            }
            // A progress boundary cannot hide a run beginning just before it.
            for start in 65527..65537 {
                let mut input: Vec<u8> = (0..start).map(|i| (i % 2) as u8).collect();
                input.extend([7; 3]);
                input.extend([8, 9]);
                assert_eq!(literal_prefix(&input, 65536, escape), start.min(65536));
            }
        }
    }
}
