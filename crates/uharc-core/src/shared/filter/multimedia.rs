//! Audio/image delta prediction with per-channel direction changes.
const HEADERS: [[u8; 36]; 3] = [
    [
        0x42, 0x4d, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f,
        0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 1, 0, 24, 0, 0, 0, 0, 0,
        0x3f, 0x3f,
    ],
    [
        0x52, 0x49, 0x46, 0x46, 0x3f, 0x3f, 0x3f, 0x3f, 0x57, 0x41, 0x56, 0x45, 0x66, 0x6d, 0x74,
        0x20, 0x3f, 0x3f, 0x3f, 0x3f, 1, 0, 0x3f, 0, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f,
        0x3f, 0x3f, 0x3f, 0x3f, 0,
    ],
    [
        0x43, 0x72, 0x65, 0x61, 0x74, 0x69, 0x76, 0x65, 0x20, 0x56, 0x6f, 0x69, 0x63, 0x65, 0x20,
        0x46, 0x69, 0x6c, 0x65, 0x1a, 0x1a, 0, 0x0a, 1, 0x29, 0x11, 1, 0x3f, 0x3f, 0x3f, 0x3f, 0,
        0x3f, 0x3f, 0x3f, 0x3f,
    ],
];
fn stride(bytes: &[u8]) -> Option<usize> {
    if bytes.len() < 1024 {
        return None;
    }
    let kind = HEADERS
        .iter()
        .rposition(|h| h.iter().zip(bytes).all(|(&a, &b)| a == 0x3f || a == b))?;
    match kind {
        0 => Some(3),
        2 => Some(1),
        _ => {
            let channels = usize::from(bytes[22]);
            if channels != 1 && channels != 2 {
                return None;
            }
            match bytes[34] {
                8 => Some(channels),
                16 => Some(channels * 2),
                _ => None,
            }
        }
    }
}
pub fn forward_multimedia(bytes: &mut [u8]) -> bool {
    transform(bytes, false)
}
pub fn restore_multimedia(bytes: &mut [u8]) -> bool {
    transform(bytes, true)
}
fn transform(bytes: &mut [u8], inverse: bool) -> bool {
    let Some(stride) = stride(bytes) else {
        return false;
    };
    match stride {
        1 => transform_channels::<1>(bytes, inverse),
        2 => transform_channels::<2>(bytes, inverse),
        3 => transform_channels::<3>(bytes, inverse),
        4 => transform_channels::<4>(bytes, inverse),
        _ => unreachable!("validated channel stride"),
    }
    true
}
fn transform_channels<const STRIDE: usize>(bytes: &mut [u8], inverse: bool) {
    let mut direction = [false; 4];
    let mut history = 0u32;
    let shift = STRIDE * 8 - 8;
    for (i, byte) in bytes.iter_mut().enumerate().skip(36) {
        let phase = i % STRIDE;
        let raw = *byte;
        let previous = (history >> shift) as u8;
        if inverse {
            let delta = if direction[phase] {
                raw.wrapping_neg()
            } else {
                raw
            };
            if raw >= 0x80 {
                direction[phase] = !direction[phase];
            }
            *byte = delta.wrapping_add(previous);
            history = history.wrapping_shl(8) | u32::from(*byte);
        } else {
            let delta = raw.wrapping_sub(previous);
            let out = if direction[phase] {
                delta.wrapping_neg()
            } else {
                delta
            };
            *byte = out;
            if out >= 0x80 {
                direction[phase] = !direction[phase];
            }
            history = history.wrapping_shl(8) | u32::from(raw);
        }
    }
}
