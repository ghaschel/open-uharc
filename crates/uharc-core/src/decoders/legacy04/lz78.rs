//! Legacy 0.2/0.3/0.4 LSB-first dictionary codes and fixed-width run records.
use crate::{error::CodecError, shared::bytes::ByteReader};
#[derive(Clone, Copy, Default)]
struct Entry {
    parent: u16,
    byte: u8,
}
#[derive(Default)]
pub(crate) struct Lz78 {
    entries: Vec<Entry>,
    stack: Vec<u8>,
}
struct Bits<'a> {
    input: ByteReader<'a>,
    value: u32,
    count: u32,
}
impl Bits<'_> {
    fn read(&mut self, count: u32) -> Result<u32, CodecError> {
        while self.count < count {
            self.value |= u32::from(self.input.byte()?) << self.count;
            self.count += 8;
        }
        let result = self.value & ((1 << count) - 1);
        self.value >>= count;
        self.count -= count;
        Ok(result)
    }
    fn code(&mut self, width: u32, limit: u32, used: u32) -> Result<u32, CodecError> {
        let mut value = self.read(width - 1)?;
        if value + 1 >= limit.saturating_sub(used) && self.read(1)? != 0 {
            value = limit - 1 - value;
        }
        Ok(value)
    }
}
impl Lz78 {
    pub fn decode(&mut self, input: &[u8], output: &mut [u8], order: u8) -> Result<(), CodecError> {
        let capacity = 1usize << (order + 8);
        self.entries
            .try_reserve(capacity.saturating_sub(self.entries.len()))
            .map_err(|_| CodecError::AllocationFailed)?;
        self.entries.resize(capacity, Entry::default());
        for (i, e) in self.entries.iter_mut().enumerate() {
            *e = Entry {
                parent: 0,
                byte: i as u8,
            };
        }
        self.stack.clear();
        self.stack
            .try_reserve(capacity)
            .map_err(|_| CodecError::AllocationFailed)?;
        if output.is_empty() {
            return Ok(());
        }
        let mut bits = Bits {
            input: ByteReader::new(input),
            value: 0,
            count: 0,
        };
        let mut width = 9;
        let mut limit = 512;
        let mut next = 258u32;
        let mut used = 258;
        let mut pending = false;
        let mut previous = bits.code(width, limit, used)?;
        output[0] = previous as u8;
        used += 1;
        let mut written = 1;
        while written < output.len() {
            let mut code = bits.code(width, limit, used)?;
            match code {
                256 => {
                    width = 9;
                    limit = 512;
                    next = 258;
                    used = 258;
                    previous = bits.code(width, limit, used)?;
                    used += 1;
                    output[written] = previous as u8;
                    written += 1;
                    continue;
                }
                257 => {
                    let high = bits.read(8)?;
                    let low = bits.read(8)?;
                    let byte = bits.read(8)? as u8;
                    if !pending {
                        output[written] = bits.read(8)? as u8;
                        written += 1;
                        pending = true;
                    }
                    let length = (((high << 8) | low) as usize).min(output.len() - written);
                    output[written..written + length].fill(byte);
                    written += length;
                    continue;
                }
                _ => {}
            }
            let original = code;
            let special = code >= next;
            if special {
                if code != next {
                    return Err(CodecError::InvalidData);
                }
                code = previous;
            }
            self.stack.clear();
            while code >= 258 {
                if self.stack.len() >= capacity {
                    return Err(CodecError::InvalidData);
                }
                let entry = self
                    .entries
                    .get(code as usize)
                    .ok_or(CodecError::InvalidData)?;
                self.stack.push(entry.byte);
                code = u32::from(entry.parent);
            }
            let root = code as u8;
            self.stack.push(root);
            let skip = usize::from(pending);
            pending = false;
            for &byte in self.stack.iter().rev().skip(skip) {
                if written == output.len() {
                    break;
                }
                output[written] = byte;
                written += 1;
            }
            if special && written < output.len() {
                output[written] = root;
                written += 1;
            }
            if let Some(entry) = self.entries.get_mut(next as usize) {
                *entry = Entry {
                    parent: previous as u16,
                    byte: root,
                };
            }
            next = next.checked_add(1).ok_or(CodecError::InvalidData)?;
            if next == limit && width < u32::from(order) + 8 {
                limit <<= 1;
                width += 1;
            }
            previous = original;
            if used < capacity as u32 {
                used += 1;
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod phrase_tests {
    use super::*;

    #[test]
    fn original_payload_all_short_prefixes_and_end_tails_clip_exactly() {
        let packed = include_bytes!(concat!(
            env!("CARGO_MANIFEST_DIR"),
            "/../../tests/fixtures/rust-native/legacy04/lz78_md1.packed"
        ));
        let plain = include_bytes!(concat!(
            env!("CARGO_MANIFEST_DIR"),
            "/../../tests/fixtures/rust-native/legacy04/lz78_md1.plain"
        ));
        let mut decoder = Lz78::default();
        for len in (0..=513).chain([
            1023,
            1024,
            1025,
            32767,
            32768,
            32769,
            plain.len() - 17,
            plain.len() - 16,
            plain.len() - 1,
            plain.len(),
        ]) {
            let mut output = vec![0x69; len + 2];
            decoder.decode(packed, &mut output[1..len + 1], 2).unwrap();
            assert_eq!(&output[1..len + 1], &plain[..len], "prefix {len}");
            assert_eq!(output[0], 0x69);
            assert_eq!(output[len + 1], 0x69);
        }
    }
}
