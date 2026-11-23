//! Rebuild dictionary match contexts when the encoded text prefix ends.
use super::{
    matches::hashes,
    model::{MatchHead, Ppm},
    text::TextOutput,
};
use crate::error::CodecError;
impl Ppm {
    pub fn promote(&mut self, written: usize) -> Result<(), CodecError> {
        let mask = self.dictionary.len() - 1;
        let stop = self.cursor;
        let saved: [u8; 256] = std::array::from_fn(|i| self.dictionary[(stop + i) & mask]);
        let start = (stop + 320) & mask;
        let amount = (self.dictionary.len() - 320) / 2;
        let mut source = if amount > self.history.position as usize {
            0
        } else {
            (start + amount) & mask
        };
        let mut target = start;
        let mut transform = TextOutput::default();
        let mut collision = false;
        while source != stop {
            let mut bytes = [0u8; 32];
            let mut count = 0;
            transform.emit(
                self.dictionary[source],
                &mut bytes,
                &mut count,
                u32::MAX,
                u32::MAX,
            )?;
            for &byte in &bytes[..count] {
                self.dictionary[target] = !byte;
                target = (target + 1) & mask;
                if target == source {
                    collision = true;
                    break;
                }
            }
            if collision || target == source {
                break;
            }
            source = (source + 1) & mask;
        }
        self.text.mode = 0;
        self.cursor = target;
        for (i, &byte) in saved.iter().enumerate() {
            self.dictionary[(target + i) & mask] = byte;
        }
        for i in 1..=64 {
            self.dictionary[start.wrapping_sub(i) & mask] = 0;
        }
        self.lists.rescale_long();
        self.lists.rescale_short();
        self.shallow.fill(MatchHead {
            position: u32::MAX,
            key: u32::MAX,
        });
        self.deep.fill([u32::MAX; 2]);
        self.history.words.fill(0);
        self.lists.used_long = false;
        self.lists.priced_long = false;
        let mut update_start = if target.wrapping_sub(start) & mask > 32768 {
            Some(target.wrapping_sub(32768) & mask)
        } else {
            None
        };
        let saved_counters = (
            self.lists.observations,
            self.lists.hits,
            self.lists.confidence,
        );
        let mut at = start;
        while at != target {
            let (short, long) = hashes(self.history.words);
            self.deep[long] = [at as u32, self.deep[long][0]];
            self.shallow[short] = MatchHead {
                position: at as u32,
                key: self.history.words[0],
            };
            if update_start == Some(at) {
                update_start = None;
            }
            let symbol = self.dictionary[at];
            if update_start.is_none() {
                let key = self.history.words[0];
                self.lists.key = key;
                self.lists.long_index = ((key >> 13) ^ key) as usize & 32767;
                while self.lists.long_index < 0x40000 {
                    let record = &self.lists.long[self.lists.long_index];
                    if record.escape == 0 {
                        self.lists.long_index += 0x40000;
                        break;
                    }
                    if record.key == key {
                        self.lists.long_cursor = None;
                        self.lists.long_total = u32::from(record.escape)
                            + record.counts.iter().map(|&v| u32::from(v)).sum::<u32>();
                        break;
                    }
                    self.lists.long_index += 0x8000;
                }
                self.lists.update_long(symbol)?;
            }
            self.history.shift(symbol);
            at = (at + 1) & mask;
        }
        (
            self.lists.observations,
            self.lists.hits,
            self.lists.confidence,
        ) = saved_counters;
        for plane in &mut self.frequencies.planes[0x2fb..0x2ff] {
            plane.counts.fill(0);
            plane.cumulative.fill(0);
            plane.escape = 1;
        }
        self.boundary = written as u32;
        self.trigger = u32::MAX;
        self.history.raw = true;
        Ok(())
    }
}
