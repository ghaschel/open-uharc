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
        1 if !inverse => forward_channels::<1>(bytes),
        1 => transform_channels::<1>(bytes, inverse),
        2 if !inverse => forward_channels::<2>(bytes),
        2 => transform_channels::<2>(bytes, inverse),
        3 if !inverse => forward_channels::<3>(bytes),
        3 if inverse => inverse_channels::<3>(bytes),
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

// Direction is an affine Boolean recurrence: zero deltas hold it, 0x80 toggles
// it, and other deltas reset it to their sign. Compose that recurrence per channel.
#[inline(always)]
fn prefix_direction(states: &mut [u8; 16], propagate: &mut [u8; 16], distance: usize) {
    let previous_states = *states;
    let previous_propagate = *propagate;
    for i in distance..16 {
        states[i] = previous_states[i] ^ (previous_propagate[i] & previous_states[i - distance]);
        propagate[i] = previous_propagate[i] & previous_propagate[i - distance];
    }
}

fn forward_channels<const STRIDE: usize>(bytes: &mut [u8]) {
    let mut raw_carry = [0_u8; 16];
    let mut direction_carry = [0_u8; 16];
    let (blocks, tail) = bytes[36..].as_chunks_mut::<16>();
    for block in blocks {
        let raw = *block;
        let delta = std::array::from_fn::<_, 16, _>(|i| {
            raw[i].wrapping_sub(if i < STRIDE {
                raw_carry[16 - STRIDE + i]
            } else {
                raw[i - STRIDE]
            })
        });
        let mut states = delta.map(|value| ((value as i8) >> 7) as u8);
        let mut propagate = delta.map(|value| u8::from(value & 127 == 0).wrapping_neg());
        for (i, state) in states[..STRIDE].iter_mut().enumerate() {
            *state ^= propagate[i] & direction_carry[16 - STRIDE + i];
        }
        prefix_direction(&mut states, &mut propagate, STRIDE);
        if STRIDE * 2 < 16 {
            prefix_direction(&mut states, &mut propagate, STRIDE * 2);
        }
        if STRIDE * 4 < 16 {
            prefix_direction(&mut states, &mut propagate, STRIDE * 4);
        }
        if STRIDE * 8 < 16 {
            prefix_direction(&mut states, &mut propagate, STRIDE * 8);
        }
        *block = std::array::from_fn(|i| {
            let mask = if i < STRIDE {
                direction_carry[16 - STRIDE + i]
            } else {
                states[i - STRIDE]
            };
            (delta[i] ^ mask).wrapping_sub(mask)
        });
        raw_carry = raw;
        direction_carry = states;
    }
    // The last STRIDE entries rotate into the next block's channel order. This
    // also preserves stride-three phase across sixteen-byte blocks and the tail.
    let mut previous = [0_u8; 4];
    let mut direction = [0_u8; 4];
    previous[..STRIDE].copy_from_slice(&raw_carry[16 - STRIDE..]);
    direction[..STRIDE].copy_from_slice(&direction_carry[16 - STRIDE..]);
    for (i, byte) in tail.iter_mut().enumerate() {
        let lane = i % STRIDE;
        let raw = *byte;
        let delta = raw.wrapping_sub(previous[lane]);
        *byte = (delta ^ direction[lane]).wrapping_sub(direction[lane]);
        if *byte >= 128 {
            direction[lane] ^= 255;
        }
        previous[lane] = raw;
    }
}

// Encoded signs toggle direction independently of reconstructed bytes. Compose
// their XOR prefix before summing the signed deltas along each channel.
#[inline(always)]
fn inverse_sign_prefix(values: &mut [u8; 16], distance: usize) {
    let previous = *values;
    for i in distance..16 {
        values[i] ^= previous[i - distance];
    }
}

#[inline(always)]
fn inverse_byte_prefix(values: &mut [u8; 16], distance: usize) {
    let previous = *values;
    for i in distance..16 {
        values[i] = values[i].wrapping_add(previous[i - distance]);
    }
}

fn inverse_channels<const STRIDE: usize>(bytes: &mut [u8]) {
    let mut byte_carry = [0_u8; 16];
    let mut direction_carry = [0_u8; 16];
    let (blocks, tail) = bytes[36..].as_chunks_mut::<16>();
    for block in blocks {
        let encoded = *block;
        let mut signs = encoded.map(|value| ((value as i8) >> 7) as u8);
        for (i, state) in signs[..STRIDE].iter_mut().enumerate() {
            *state ^= direction_carry[16 - STRIDE + i];
        }
        inverse_sign_prefix(&mut signs, STRIDE);
        if STRIDE * 2 < 16 {
            inverse_sign_prefix(&mut signs, STRIDE * 2);
        }
        if STRIDE * 4 < 16 {
            inverse_sign_prefix(&mut signs, STRIDE * 4);
        }
        if STRIDE * 8 < 16 {
            inverse_sign_prefix(&mut signs, STRIDE * 8);
        }
        let mut restored = std::array::from_fn(|i| {
            let direction = if i < STRIDE {
                direction_carry[16 - STRIDE + i]
            } else {
                signs[i - STRIDE]
            };
            (encoded[i] ^ direction).wrapping_sub(direction)
        });
        for (i, byte) in restored[..STRIDE].iter_mut().enumerate() {
            *byte = byte.wrapping_add(byte_carry[16 - STRIDE + i]);
        }
        inverse_byte_prefix(&mut restored, STRIDE);
        if STRIDE * 2 < 16 {
            inverse_byte_prefix(&mut restored, STRIDE * 2);
        }
        if STRIDE * 4 < 16 {
            inverse_byte_prefix(&mut restored, STRIDE * 4);
        }
        if STRIDE * 8 < 16 {
            inverse_byte_prefix(&mut restored, STRIDE * 8);
        }
        *block = restored;
        byte_carry = restored;
        direction_carry = signs;
    }
    // Last channel entries are already in the next block's order, including
    // the rotating stride-three phase. Continue that order through the tail.
    let mut previous = [0_u8; 4];
    let mut direction = [0_u8; 4];
    previous[..STRIDE].copy_from_slice(&byte_carry[16 - STRIDE..]);
    direction[..STRIDE].copy_from_slice(&direction_carry[16 - STRIDE..]);
    for (i, byte) in tail.iter_mut().enumerate() {
        let lane = i % STRIDE;
        let encoded = *byte;
        let delta = (encoded ^ direction[lane]).wrapping_sub(direction[lane]);
        direction[lane] ^= ((encoded as i8) >> 7) as u8;
        *byte = previous[lane].wrapping_add(delta);
        previous[lane] = *byte;
    }
}
