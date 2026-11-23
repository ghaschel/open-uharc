//! Owned compact context lists. Links are bounded table indices.
use super::{
    coding::price,
    tables::{T43409C, T43419C},
};
use crate::error::CodecError;
#[derive(Clone, Copy, Default)]
pub(super) struct LongRecord {
    pub escape: u8,
    pub counts: [u8; 13],
    pub symbols: [u8; 13],
    pub confidence: u8,
    pub key: u32,
}
#[derive(Clone, Copy, Default)]
pub(super) struct ShortRecord {
    pub escape: u8,
    pub counts: [u8; 8],
    pub symbols: [u8; 8],
    pub misses: u8,
    pub total: u8,
}
#[derive(Default)]
pub(super) struct Lists {
    pub long: Vec<LongRecord>,
    pub short: Vec<ShortRecord>,
    pub long_index: usize,
    pub short_index: usize,
    pub long_cursor: Option<usize>,
    pub short_cursor: Option<usize>,
    pub key: u32,
    pub novel: u8,
    pub long_total: u32,
    pub long_remaining: u32,
    pub short_remaining: u32,
    pub used_long: bool,
    pub priced_long: bool,
    pub priced_short: bool,
    pub priced_order: bool,
    pub priced_fallback: bool,
    pub price: u32,
    pub observations: u32,
    pub hits: u32,
    pub confidence: u32,
    pub short_misses: u32,
}
fn reset<T: Clone>(data: &mut Vec<T>, size: usize, value: T) -> Result<(), CodecError> {
    data.try_reserve(size.saturating_sub(data.len()))
        .map_err(|_| CodecError::AllocationFailed)?;
    data.resize(size, value.clone());
    data.fill(value);
    Ok(())
}
impl Lists {
    pub fn prepare(&mut self) -> Result<(), CodecError> {
        let long = std::mem::take(&mut self.long);
        let short = std::mem::take(&mut self.short);
        *self = Self {
            long,
            short,
            observations: 1,
            hits: 1,
            confidence: 1,
            ..Default::default()
        };
        reset(&mut self.long, 0x40000, LongRecord::default())?;
        reset(&mut self.short, 0x10000, ShortRecord::default())
    }
    pub fn rescale_short(&mut self) {
        for record in &mut self.short {
            if record.escape == 0 {
                continue;
            }
            let mut sum = 0u8;
            for count in &mut record.counts {
                *count >>= 2;
                sum = sum.wrapping_add(*count);
            }
            record.escape = if sum == 0 {
                0
            } else {
                (record.escape >> 2) + 1
            };
            record.misses >>= 1;
            record.total = sum.wrapping_add(record.escape);
        }
    }
    pub fn rescale_long(&mut self) {
        for slot in 0..0x8000 {
            let mut bank = 0;
            while bank < 8 {
                let index = slot + bank * 0x8000;
                if self.long[index].escape == 0 {
                    break;
                }
                let mut sum = 0u8;
                for count in &mut self.long[index].counts {
                    *count >>= 2;
                    sum = sum.wrapping_add(*count);
                }
                if sum != 0 {
                    self.long[index].escape = (self.long[index].escape >> 2) + 1;
                    self.long[index].confidence >>= 1;
                    bank += 1;
                } else {
                    let mut at = bank;
                    while at + 1 < 8 && self.long[slot + (at + 1) * 0x8000].escape != 0 {
                        self.long[slot + at * 0x8000] = self.long[slot + (at + 1) * 0x8000];
                        at += 1;
                    }
                    self.long[slot + at * 0x8000].escape = 0;
                }
            }
        }
    }
    fn observe(&mut self) {
        self.observations = self.observations.wrapping_add(2);
        if self.observations > 0x800 {
            self.observations >>= 1;
            self.hits >>= 1;
            self.confidence >>= 1;
        }
    }
    pub fn update_long(&mut self, symbol: u8) -> Result<(), CodecError> {
        if self.long_index >= 0x40000 {
            let first = self.long_index & 0x7fff;
            self.long_index = first;
            let mut chosen = 0;
            let mut bank = 0;
            if self.long[first].escape != 0 {
                loop {
                    if self.long[first + chosen * 0x8000].confidence & 63
                        > self.long[first + bank * 0x8000].confidence & 63
                    {
                        chosen = bank;
                    }
                    bank += 1;
                    if bank >= 8 {
                        break;
                    }
                    if self.long[first + bank * 0x8000].escape == 0 {
                        chosen = bank;
                        break;
                    }
                }
            }
            let record = &mut self.long[first + chosen * 0x8000];
            *record = LongRecord {
                escape: 1,
                key: self.key,
                ..Default::default()
            };
            record.counts[0] = self.novel.wrapping_add(1);
            record.symbols[0] = symbol;
            if bank < 7 {
                self.long[first + (chosen + 1) * 0x8000].escape = 0;
            }
            return Ok(());
        }
        let record = &mut self.long[self.long_index];
        let mut cursor = self.long_cursor.unwrap_or_else(|| {
            record
                .symbols
                .iter()
                .position(|&v| v == symbol)
                .unwrap_or(13)
        });
        if cursor > 13 {
            return Err(CodecError::InvalidData);
        }
        if self.used_long && cursor < 13 && record.counts[cursor] >> 6 > record.escape {
            self.confidence = self.confidence.wrapping_add(4);
        }
        if self.priced_long {
            let frequency = if cursor >= 13 {
                record.escape
            } else {
                self.priced_short = false;
                self.priced_order = false;
                self.priced_fallback = false;
                record.counts[cursor]
            };
            self.price = self
                .price
                .wrapping_add(price(frequency.into(), self.long_remaining)?);
        }
        let mut halve = u32::from(T43409C[record.escape as usize]) < self.long_total;
        if cursor < 13 {
            let mut high = record.confidence & 192;
            if u32::from(record.counts[cursor]) + 1 >= u32::from(record.counts[0] >> 1) {
                high = (high >> 1) & 192;
            } else {
                high = high.wrapping_add(64);
                if high == 0 {
                    halve = true;
                }
            }
            record.confidence = (record.confidence & 63) | high;
        }
        if halve {
            record.escape = ((u16::from(record.escape) + 1) >> 1) as u8;
            record.counts = record.counts.map(|v| ((u16::from(v) + 1) >> 1) as u8);
        }
        if cursor < 13 {
            record.counts[cursor] = record.counts[cursor].wrapping_add(2);
            if record.confidence & 63 < 63 {
                record.confidence += 1;
            }
            self.hits = self.hits.wrapping_add(5);
        } else {
            record.escape = record.escape.wrapping_add(2 - u8::from(self.novel != 0));
            cursor = 1;
            while cursor < 12 && record.counts[cursor] != 0 {
                cursor += 1;
            }
            if record.counts[cursor] < 6 {
                record.counts[cursor] = 2 + u8::from(self.novel == 2);
                record.symbols[cursor] = symbol;
            }
            record.confidence = (record.confidence & 192) + ((record.confidence & 63) >> 1);
        }
        while cursor != 0 && record.counts[cursor] >= record.counts[cursor - 1] {
            record.counts.swap(cursor, cursor - 1);
            record.symbols.swap(cursor, cursor - 1);
            cursor -= 1;
        }
        self.long_cursor = Some(cursor);
        self.observe();
        Ok(())
    }
    pub fn update_short(&mut self, symbol: u8) -> Result<(), CodecError> {
        let record = self
            .short
            .get_mut(self.short_index)
            .ok_or(CodecError::InvalidData)?;
        if record.escape == 0 {
            *record = ShortRecord {
                escape: 3,
                total: 6,
                ..Default::default()
            };
            record.counts[0] = 3;
            record.symbols[0] = symbol;
            return Ok(());
        }
        let mut cursor = self.short_cursor.unwrap_or_else(|| {
            record
                .symbols
                .iter()
                .position(|&v| v == symbol)
                .unwrap_or(8)
        });
        if cursor > 8 {
            return Err(CodecError::InvalidData);
        }
        if self.priced_short {
            let frequency = if cursor >= 8 {
                record.escape
            } else {
                self.priced_order = false;
                self.priced_fallback = false;
                record.counts[cursor]
            };
            self.price = self
                .price
                .wrapping_add(price(frequency.into(), self.short_remaining)?);
        }
        if record.total > T43419C[record.escape as usize] {
            record.escape = ((u16::from(record.escape) + 1) >> 1) as u8;
            record.total = record.escape;
            for count in &mut record.counts {
                *count = ((u16::from(*count) + 1) >> 1) as u8;
                record.total = record.total.wrapping_add(*count);
            }
        }
        record.total = record.total.wrapping_add(4);
        if cursor < 8 {
            self.short_misses = self.short_misses.wrapping_mul(3) >> 2;
            record.misses >>= 1;
            record.counts[cursor] = record.counts[cursor].wrapping_add(4);
            self.hits = self.hits.wrapping_add(5);
        } else {
            cursor = 1;
            self.short_misses = self.short_misses.wrapping_add(1);
            record.misses = record.misses.wrapping_add(1);
            record.escape = record.escape.wrapping_add(4);
            while cursor < 7 && record.counts[cursor] != 0 {
                cursor += 1;
            }
            if record.counts[cursor] < 12 {
                record.total = record
                    .total
                    .wrapping_add(4u8.wrapping_sub(record.counts[cursor]));
                record.counts[cursor] = 4;
                record.symbols[cursor] = symbol;
            }
        }
        while cursor != 0 && record.counts[cursor] >= record.counts[cursor - 1] {
            record.counts.swap(cursor, cursor - 1);
            record.symbols.swap(cursor, cursor - 1);
            cursor -= 1;
        }
        self.short_cursor = Some(cursor);
        self.observe();
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn fingerprint(model: &Lists) -> u64 {
        let mut hash = 14695981039346656037u64;
        let mut fold = |bytes: &[u8]| {
            for &b in bytes {
                hash = (hash ^ u64::from(b)).wrapping_mul(1099511628211);
            }
        };
        for r in &model.long {
            fold(&[r.escape]);
            fold(&r.counts);
            fold(&r.symbols);
            fold(&[r.confidence]);
            fold(&r.key.to_le_bytes());
        }
        for r in &model.short {
            fold(&[r.escape]);
            fold(&r.counts);
            fold(&r.symbols);
            fold(&[r.misses, r.total, 0]);
        }
        for word in [
            model.long_index as u32,
            model.short_misses,
            model.observations,
            model.hits,
            model.confidence,
            model.price,
        ] {
            fold(&word.to_le_bytes());
        }
        fold(&[
            u8::from(model.priced_short),
            u8::from(model.priced_order),
            u8::from(model.priced_fallback),
        ]);
        hash
    }
    #[test]
    fn collisions_replacement_prices_decay_and_reordering_match_frozen_c() {
        let expected: Vec<_> =
            include_str!("../../../../../../tests/fixtures/rust-native/legacy04/ppm-records.tsv")
                .lines()
                .map(|line| {
                    let (n, h) = line.split_once('\t').unwrap();
                    (
                        n.parse::<u32>().unwrap(),
                        u64::from_str_radix(h, 16).unwrap(),
                    )
                })
                .collect();
        let mut model = Lists::default();
        model.prepare().unwrap();
        let mut seed = 0x539df2u32;
        for n in 0..32768 {
            let h = n % 16;
            let key = ((h << 28) | (h << 15) | (h << 2)) ^ ((n / 16) % 4);
            let mut index = (((key >> 13) ^ key) & 32767) as usize;
            while index < 0x40000 {
                let record = &model.long[index];
                if record.escape == 0 {
                    index += 0x40000;
                    break;
                }
                if record.key == key {
                    break;
                }
                index += 0x8000;
            }
            model.long_index = index;
            model.key = key;
            model.short_index = (key & 65535) as usize;
            model.long_cursor = None;
            model.short_cursor = None;
            model.novel = (n % 3) as u8;
            model.long_total = if index < 0x40000 {
                u32::from(model.long[index].escape)
                    + model.long[index]
                        .counts
                        .iter()
                        .map(|&v| u32::from(v))
                        .sum::<u32>()
            } else {
                0
            };
            model.long_remaining = model.long_total;
            model.short_remaining = model.short[model.short_index].total.into();
            model.used_long = true;
            model.priced_long = model.long_total != 0;
            model.priced_short = true;
            model.priced_order = true;
            model.priced_fallback = true;
            seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
            let symbol = if n % 4 == 0 { seed >> 24 } else { n % 13 } as u8;
            model.update_long(symbol).unwrap();
            model.update_short(symbol).unwrap();
            if n % 4096 == 4095 {
                model.rescale_long();
                model.rescale_short();
            }
            if let Some(&(_, hash)) = expected.iter().find(|&&(at, _)| at == n + 1) {
                assert_eq!(fingerprint(&model), hash, "after {} symbols", n + 1);
            }
        }
    }
}
