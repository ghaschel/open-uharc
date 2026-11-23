//! Original-member text priority used by deterministic archive ordering.
use super::encoding_tables::{BCLASS1, BCLASS2};
use crate::error::CodecError;
pub fn member_priority(input: &[u8]) -> Result<u32, CodecError> {
    let n = u32::try_from(input.len()).map_err(|_| CodecError::SizeLimitExceeded {
        size: input.len() as u64,
        limit: u32::MAX as u64,
    })?;
    let mut histogram = [0u32; 256];
    let mut pairs = [0u32; 10];
    let (mut previous, mut uncommon, mut capacity, mut sigma, mut spaces) =
        (0u8, 0u32, 0u32, 0u32, 0u32);
    for &b in input {
        histogram[b as usize] += 1;
        if BCLASS1[b as usize] != 0 {
            uncommon += 1;
            previous = b;
            continue;
        }
        match b {
            b' ' => {
                if previous == b {
                    spaces += 1;
                }
            }
            b'a' | b'i' | b'o' | b'u' | b'e' => {
                let index = match b {
                    b'e' => 0,
                    b'o' => 2,
                    b'u' => 4,
                    b'a' => 6,
                    _ => 8,
                };
                pairs[index + usize::from(previous == b)] += 1;
                if b == b'e' {
                    capacity += 1;
                    sigma += u32::from(BCLASS2[previous as usize] >= 1);
                }
            }
            b'E' => {
                capacity += 1;
                sigma += u32::from(BCLASS2[previous as usize] >= 2);
            }
            _ => (),
        }
        previous = b;
    }
    if u64::from(uncommon) * 32 > u64::from(n) {
        return Ok(0);
    }
    let letters: u32 = histogram[65..=90].iter().chain(&histogram[97..=122]).sum();
    let spaces_count = histogram[32];
    let denominator = n
        .wrapping_sub(spaces_count)
        .wrapping_sub(histogram[10])
        .wrapping_sub(histogram[13])
        .wrapping_sub(letters);
    let ratio = (u64::from(letters) * 64)
        .checked_div(u64::from(denominator))
        .unwrap_or(0) as u32;
    let ratio2 = (u64::from(spaces) * 64)
        .checked_div(u64::from(n - spaces_count))
        .unwrap_or(0) as u32;
    let priority = if ratio <= 300 && n >> 6 <= uncommon {
        0
    } else if ratio >= 400 {
        0x0c000000
    } else if ratio >= 200 {
        0x09000000
    } else if ratio >= 40 {
        0x06000000
    } else if ratio2 >= 16 && spaces_count != 0 {
        0x03000000
    } else {
        0
    };
    let rare: u32 = b"JQZjqz".iter().map(|&b| histogram[b as usize]).sum();
    let common: u32 = b"AETaet".iter().map(|&b| histogram[b as usize]).sum();
    if pairs.as_chunks::<2>().0.iter().any(|v| v[1] > v[0])
        || sigma.wrapping_mul(2) <= capacity
        || rare > common >> 2
    {
        Ok(0)
    } else {
        Ok(priority)
    }
}
