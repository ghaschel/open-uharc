//! Text detection and first-match word transformation for PPM encoding.
use super::{encoding_tables::*, tables::*};
use crate::error::CodecError;
pub(crate) fn raw_bytes(input: &[u8]) -> bool {
    let mut histogram = [0u32; 256];
    let mut repeated = [0u32; 5];
    let mut single = [0u32; 5];
    let (mut previous, mut uncommon, mut eligible_e, mut spaces) = (0u8, 0u32, 0u32, 0u32);
    let n = input.len() as u32;
    for (i, &b) in input.iter().enumerate() {
        histogram[b as usize] += 1;
        if BCLASS1[b as usize] != 0 {
            uncommon += 1;
            if uncommon.wrapping_mul(32) > n {
                return true;
            }
        }
        if b == b'e' && BCLASS2[previous as usize] >= 1 {
            eligible_e += 1;
        }
        if let Some(vowel) = b"aeiou".iter().position(|&v| v == b) {
            if previous == b {
                repeated[vowel] += 1;
            } else {
                single[vowel] += 1;
            }
        }
        if i != 0 && b == b' ' && previous == b' ' {
            spaces += 1;
        }
        previous = b;
    }
    let letters: u32 = histogram[65..=90].iter().chain(&histogram[97..=122]).sum();
    let remaining = n - histogram[32] - histogram[10] - histogram[13] - letters;
    let ratio = (letters << 6).checked_div(remaining).unwrap_or(0);
    let ratio2 = (spaces << 6).checked_div(n - histogram[32]).unwrap_or(0);
    if ratio <= 300 && n >> 6 <= uncommon {
        return true;
    }
    if ratio < 40 && !(ratio2 >= 16 && histogram[32] != 0) {
        return true;
    }
    if repeated.iter().zip(single).any(|(&r, s)| r > s)
        || eligible_e * 2 <= histogram[b'e' as usize]
    {
        return true;
    }
    let rare: u32 = b"jqzJQZ".iter().map(|&b| histogram[b as usize]).sum();
    let common: u32 = b"TaetAE".iter().map(|&b| histogram[b as usize]).sum();
    rare > common >> 2
}
pub(crate) fn symbols(
    input: &[u8],
    text_end: usize,
    output: &mut Vec<u8>,
) -> Result<(), CodecError> {
    output.clear();
    output
        .try_reserve(
            input
                .len()
                .checked_mul(2)
                .ok_or(CodecError::AllocationFailed)?,
        )
        .map_err(|_| CodecError::AllocationFailed)?;
    let mut position = 0;
    let mut pending = None;
    while position < input.len() || pending.is_some() {
        let reuse = pending.is_some();
        let byte = pending.take().unwrap_or_else(|| input[position]);
        let count = position + usize::from(!reuse);
        if count > text_end {
            output.push(!byte);
            position += usize::from(!reuse);
            continue;
        }
        let mut selected = None;
        if byte == b' ' {
            if text_end - count >= 32 {
                let spaces = input[position..]
                    .iter()
                    .take(32)
                    .take_while(|&&b| b == b' ')
                    .count();
                if spaces >= 32 {
                    selected = Some(0);
                } else if spaces > 1 {
                    selected = Some(17 - spaces.min(16));
                }
            }
        } else if G_DETR_NB[byte as usize] != 0 {
            if text_end - count >= 4 {
                let offset = position + usize::from(!reuse);
                let start = usize::from(byte - b'a') * 16;
                for &candidate in &G_DETR_CAND[start..start + usize::from(G_DETR_NB[byte as usize])]
                {
                    let candidate = candidate as usize;
                    let length = DetrStrLen[candidate] as usize;
                    let at = DetrStrOff[candidate] as usize;
                    if length >= 1
                        && (1..length)
                            .all(|j| input.get(offset + j - 1) == Some(&!DetrStrData[at + j]))
                    {
                        selected = Some(candidate);
                        break;
                    }
                }
            }
        } else if text_end - count >= 4 {
            if byte == 10
                && input
                    .get(position + 1)
                    .is_some_and(|&b| G_DETR_CASE[b as usize] == 2)
            {
                selected = Some(96);
            } else if byte == 13
                && input.get(position + 1) == Some(&10)
                && position + 2 < input.len()
            {
                let next = input[position + 2];
                if G_DETR_CASE[next as usize] == 2 {
                    selected = Some(97);
                } else if next == 32 && input.get(position + 3).is_some_and(|&b| b != 32) {
                    selected = Some(98);
                }
            } else if G_DETR_CASE[byte as usize] == 1
                && input
                    .get(position + 1)
                    .is_some_and(|&b| G_DETR_CASE[b as usize] == 2)
            {
                selected = Some(99);
            }
        }
        match selected {
            None => {
                if byte >= 128 && G_DETR_ESC2[usize::from(byte - 128)] != 0 {
                    output.push(!G_DETR_ESC1[usize::from(byte - 128)]);
                    output.push(!G_DETR_ESC2[usize::from(byte - 128)]);
                } else {
                    output.push(!byte);
                }
                position += usize::from(!reuse);
            }
            Some(99) => {
                output.push(!G_DETR_DL[99]);
                position += 1;
                pending = Some(byte.wrapping_add(32));
            }
            Some(class) => {
                output.push(!G_DETR_DL[class]);
                let count = (DetrStrLen[class] as usize).max(1);
                position += count - usize::from(reuse);
            }
        }
    }
    Ok(())
}
