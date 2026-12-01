//! Executable address prediction and DOS relocation transposition.
use crate::error::CodecError;
fn le16(b: &[u8], p: usize) -> u16 {
    u16::from_le_bytes([b[p], b[p + 1]])
}
fn le32(b: &[u8], p: usize) -> u32 {
    u32::from_le_bytes([b[p], b[p + 1], b[p + 2], b[p + 3]])
}
fn put16(b: &mut [u8], p: usize, v: u16) {
    b[p..p + 2].copy_from_slice(&v.to_le_bytes());
}
fn put32(b: &mut [u8], p: usize, v: u32) {
    b[p..p + 4].copy_from_slice(&v.to_le_bytes());
}
fn swap(v: u32) -> u32 {
    (v & 0xff00_ff00) | ((v >> 16) & 0xff) | ((v << 16) & 0xff0000)
}
fn signed(v: u16) -> i64 {
    i64::from(v as i16)
}
fn classify(b: &[u8]) -> Option<(bool, usize)> {
    if b.len() < 1024 {
        return None;
    }
    match le16(b, 0) {
        0x5a4d | 0x4d5a | 0x514d => {
            let count = usize::from(le16(b, 6));
            if !(0x10..=0x2000).contains(&count) {
                return Some((false, 8));
            }
            let offset = usize::from(le16(b, 24));
            Some((offset >= 0x1c && offset + count * 4 < b.len(), 0x1a))
        }
        _ => match le32(b, 0) {
            0x464c457f if b[18] == 3 && b[19] == 0 => Some((false, 20)),
            0x564f4246 => Some((false, 0)),
            _ => None,
        },
    }
}
fn relocate(b: &mut [u8], inverse: bool) -> Result<Option<usize>, CodecError> {
    let start = usize::from(le16(b, 24));
    let length = usize::from(le16(b, 6)) * 4;
    if start + length > b.len() - 15 {
        return Ok(None);
    }
    let mut temp = super::zeroed(length)?;
    if inverse {
        let mut j = start;
        for plane in 0..4 {
            for i in (plane..length).step_by(4) {
                temp[i] = b[j];
                j += 1;
            }
        }
        for i in (4..length).step_by(2) {
            let v = le16(&temp, i).wrapping_add(le16(&temp, i - 4));
            put16(&mut temp, i, v);
        }
        b[start..start + length].copy_from_slice(&temp);
    } else {
        temp.copy_from_slice(&b[start..start + length]);
        for i in (4..length).step_by(2).rev() {
            let v = le16(&temp, i).wrapping_sub(le16(&temp, i - 4));
            put16(&mut temp, i, v);
        }
        let mut j = start;
        for plane in 0..4 {
            for i in (plane..length).step_by(4) {
                b[j] = temp[i];
                j += 1;
            }
        }
    }
    Ok(Some(start + length))
}
pub fn forward_executable(b: &mut [u8], ppm_swap: bool) -> Result<bool, CodecError> {
    super::check_size(b.len())?;
    let Some((relocations, mut pos)) = classify(b) else {
        return Ok(false);
    };
    if relocations && let Some(start) = relocate(b, false)? {
        pos = start;
    }
    let limit = b.len() as i64;
    let mut table: [u16; 128] = std::array::from_fn(|i| i as u16);
    while pos < b.len() - 15 {
        if b[pos] != 0xe8 && b[pos] != 0xe9 {
            pos += 1;
            pos += executable_marker(&b[pos..b.len() - 15]);
            if pos == b.len() - 15 {
                break;
            }
        }
        let p = pos + 1;
        let value = le32(b, p);
        if value == 0 {
            pos += 4;
            continue;
        }
        let mut skip = 4;
        let target = i64::from(value as i32) + pos as i64;
        if (0..limit).contains(&target) {
            put32(
                b,
                p,
                if target == 0 {
                    pos as u32
                } else {
                    target as u32
                },
            );
            skip = 5;
        } else if value as i32 > 0 && i64::from(value) < limit {
            put32(b, p, (i64::from(value) - limit) as u32);
            skip = 5;
        } else {
            let high = le16(b, p + 2);
            if high != 0
                && high != ((limit - 1) >> 16) as u16
                && high != ((-(pos as i64)) as u64 >> 16) as u16
            {
                let key = le16(b, p).wrapping_add(pos as u16);
                if let Some(index) = table.iter().position(|&v| v == key) {
                    put16(b, p, 0x8000 | index as u16);
                    if index != 0 {
                        table.copy_within(0..index, 1);
                        table[0] = key;
                    }
                } else {
                    for _ in 0..256 {
                        let current = le16(b, p);
                        if u32::from(current).wrapping_add(0xffff8000) >= 0x80 {
                            break;
                        }
                        let index = usize::from(current - 0x8000);
                        put16(b, p, table[index].wrapping_sub(pos as u16));
                    }
                    if signed(key) >= signed(0x8080) {
                        table.copy_within(0..127, 1);
                        table[0] = key;
                    }
                }
            }
        }
        if ppm_swap {
            let value = le32(b, p);
            let swapped = swap(value);
            if (-(pos as i64)..limit).contains(&i64::from(value as i32))
                || (-(pos as i64)..limit).contains(&i64::from(swapped as i32))
            {
                put32(b, p, swapped);
                skip = 5;
            }
        }
        pos += skip;
    }
    Ok(true)
}
pub fn restore_executable(b: &mut [u8], ppm_swap: bool) -> Result<bool, CodecError> {
    super::check_size(b.len())?;
    let Some((relocations, mut pos)) = classify(b) else {
        return Ok(false);
    };
    if relocations {
        let Some(start) = relocate(b, true)? else {
            return Ok(true);
        };
        pos = start;
    }
    let limit = b.len() as i64;
    let mut table: [u16; 128] = std::array::from_fn(|i| i as u16);
    while pos < b.len() - 15 {
        if b[pos] != 0xe8 && b[pos] != 0xe9 {
            pos += 1;
            pos += executable_marker(&b[pos..b.len() - 15]);
            if pos == b.len() - 15 {
                break;
            }
        }
        let p = pos + 1;
        let mut value = le32(b, p);
        if value == 0 {
            pos += 4;
            continue;
        }
        let mut skip = 4;
        if ppm_swap {
            let swapped = swap(value);
            if (-(pos as i64)..limit).contains(&i64::from(value as i32))
                || (-(pos as i64)..limit).contains(&i64::from(swapped as i32))
            {
                value = swapped;
                put32(b, p, value);
                skip = 5;
            }
        }
        if value as i32 > 0 && i64::from(value) < limit {
            if value as usize == pos {
                value = 0;
            }
            put32(b, p, value.wrapping_sub(pos as u32));
            pos += 5;
            continue;
        }
        if (value as i32) < 0 && i64::from(value as i32) >= -(pos as i64) {
            put32(b, p, (i64::from(value) + limit) as u32);
            pos += 5;
            continue;
        }
        let high = le16(b, p + 2);
        if high == 0
            || high == ((limit - 1) >> 16) as u16
            || high == ((-(pos as i64)) as u64 >> 16) as u16
        {
            pos += skip;
            continue;
        }
        let low = le16(b, p);
        if u32::from(low).wrapping_add(0xffff8000) < 0x80 {
            let index = usize::from(low - 0x8000);
            let value = table[index];
            put16(b, p, (signed(value) - pos as i64) as u16);
            if index != 0 {
                table.copy_within(0..index, 1);
                table[0] = value;
            }
            pos += skip;
            continue;
        }
        let mut key = low.wrapping_add(pos as u16);
        for _ in 0..256 {
            if let Some(index) = table.iter().position(|&v| v == key) {
                put16(b, p, 0x8000 | index as u16);
                key = (0x8000 | index as u16).wrapping_add(pos as u16);
                continue;
            }
            if signed(key) < signed(0x8080) {
                break;
            }
            table.copy_within(0..127, 1);
            table[0] = key;
            break;
        }
        pos += skip;
    }
    Ok(true)
}

// Return only the first candidate. The caller must search again after each
// relocation or skip, since bytes from this chunk may have changed.
fn executable_marker(bytes: &[u8]) -> usize {
    let mut at = 0;
    while bytes.len() - at >= 8 {
        let chunk = &bytes[at..at + 8];
        let word = (u64::from_ne_bytes(chunk.try_into().unwrap()) & 0xfefe_fefe_fefe_fefe)
            ^ 0xe8e8_e8e8_e8e8_e8e8;
        // Existence only: borrow propagation is not a reliable lane mask.
        if word.wrapping_sub(0x0101_0101_0101_0101) & !word & 0x8080_8080_8080_8080 != 0 {
            return at + chunk.iter().position(|&byte| byte & 0xfe == 0xe8).unwrap();
        }
        at += 8;
    }
    at + bytes[at..]
        .iter()
        .position(|&byte| byte & 0xfe == 0xe8)
        .unwrap_or(bytes.len() - at)
}
