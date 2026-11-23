//! Eight indexed predictor orders, with explicit slot and counter selection.
use super::coding::{BinaryCounts, price};
use crate::error::CodecError;
#[derive(Clone, Copy, Default)]
pub(super) struct Entry {
    pub yes: u8,
    pub no: u8,
    pub prediction: u8,
    pub streak: u8,
}

#[cfg(test)]
mod tests {
    use super::*;
    fn fingerprint(model: &Orders, price: u32, rank: u32, fallback: bool) -> u64 {
        let mut hash = 14695981039346656037u64;
        let mut fold = |bytes: &[u8]| {
            for &byte in bytes {
                hash = (hash ^ u64::from(byte)).wrapping_mul(1099511628211);
            }
        };
        for table in &model.tables {
            for row in table {
                fold(&[row.yes, row.no, row.prediction, row.streak]);
            }
        }
        for pair in &model.pairs {
            fold(&pair.0);
        }
        for &index in &model.indices {
            fold(&(index as u32).to_le_bytes());
        }
        fold(&price.to_le_bytes());
        fold(&rank.to_le_bytes());
        fold(&[u8::from(model.distance_prediction), u8::from(fallback)]);
        hash
    }
    #[test]
    fn indexed_orders_selection_prices_and_adaptation_match_frozen_c() {
        let expected: Vec<_> =
            include_str!("../../../../../../tests/fixtures/rust-native/legacy04/ppm-orders.tsv")
                .lines()
                .map(|line| {
                    let (n, hash) = line.split_once('\t').unwrap();
                    (
                        n.parse::<u32>().unwrap(),
                        u64::from_str_radix(hash, 16).unwrap(),
                    )
                })
                .collect();
        let mut model = Orders::default();
        model.prepare().unwrap();
        let mut dictionary = [0u8; 1024];
        for (i, byte) in dictionary.iter_mut().enumerate() {
            *byte = (i * 73) as u8;
        }
        let mut history = [0u32; 2];
        let mut seed = 0x539df2u32;
        let mut rank = 512;
        let mut price = 0u32;
        for n in 0..32768 {
            let c = OrderContext {
                history,
                dictionary: &dictionary,
                cursor: n as usize & 1023,
                distance: 1 + (n / 1024) % 16,
                position: n,
                special_distance: 10,
                best_distance_count: 1 + (n / 97) % 4,
            };
            if model.select(&c).unwrap() {
                rank >>= 1;
            }
            let record_price = model.selected.is_some() && n % 3 == 0;
            seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
            let symbol = if n % 8 == 0 {
                (seed >> 24) as u8
            } else {
                [158, 157, 141, 158][n as usize % 4]
            };
            let (cost, clear_fallback) = model.update(symbol, record_price).unwrap();
            price = price.wrapping_add(cost);
            dictionary[n as usize & 1023] = symbol;
            history[1] = (history[1] << 8) | (history[0] >> 24);
            history[0] = (history[0] << 8) | u32::from(symbol);
            if let Some(&(_, hash)) = expected.iter().find(|&&(at, _)| at == n + 1) {
                assert_eq!(
                    fingerprint(&model, price, rank, !clear_fallback),
                    hash,
                    "after {} symbols",
                    n + 1
                );
            }
        }
    }
}
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) struct Selected {
    pub order: usize,
    pub index: usize,
}
pub(super) struct Orders {
    pub tables: [Vec<Entry>; 8],
    pub indices: [usize; 8],
    pub pairs: [BinaryCounts; 64],
    pub selected: Option<Selected>,
    pub pair: Option<usize>,
    pub distance_prediction: bool,
}
impl Default for Orders {
    fn default() -> Self {
        Self {
            tables: std::array::from_fn(|_| Vec::new()),
            indices: [0; 8],
            pairs: [BinaryCounts([1, 1]); 64],
            selected: None,
            pair: None,
            distance_prediction: false,
        }
    }
}
pub(super) struct OrderContext<'a> {
    pub history: [u32; 2],
    pub dictionary: &'a [u8],
    pub cursor: usize,
    pub distance: u32,
    pub position: u32,
    pub special_distance: u8,
    pub best_distance_count: u32,
}
impl Orders {
    pub fn prepare(&mut self) -> Result<(), CodecError> {
        for (table, size) in self.tables.iter_mut().zip([
            0x10000usize,
            0x20000,
            0x20000,
            0x10000,
            0x10000,
            0x10000,
            0x70000,
            0x10000,
        ]) {
            table
                .try_reserve(size.saturating_sub(table.len()))
                .map_err(|_| CodecError::AllocationFailed)?;
            table.resize(size, Entry::default());
            table.fill(Entry::default());
        }
        self.indices.fill(0);
        self.pairs.fill(BinaryCounts([1, 1]));
        self.selected = None;
        self.pair = None;
        self.distance_prediction = false;
        Ok(())
    }
    /// Returns whether an unaccepted context should decay the current rank score.
    pub fn select(&mut self, c: &OrderContext<'_>) -> Result<bool, CodecError> {
        self.selected = None;
        self.pair = None;
        self.distance_prediction = false;
        if c.distance == 0
            || !c.dictionary.len().is_power_of_two()
            || c.cursor >= c.dictionary.len()
        {
            return Err(CodecError::InvalidData);
        }
        let [r0, r1] = c.history;
        let tag = if r0 & 0xffff0000 == 0xffff0000 {
            0x10000
        } else if r0 & 65535 == 65535 {
            0x20000
        } else if r0 & 0xff000000 == 0xff000000 {
            0x30000
        } else if r0 & 0xff0000 == 0xff0000 {
            0x40000
        } else if r0 & 0xff00 == 0xff00 {
            0x50000
        } else if r0 & 255 == 255 {
            0x60000
        } else {
            0
        };
        let extra = if r0 & 255 == 255 { 0x10000 } else { 0 };
        self.indices = [
            ((r1 >> 24) + ((r0 >> 16) & 0xff00)) as usize,
            (((r0 >> 8) & 65535) + extra) as usize,
            (((r0 >> 16) & 65535) + extra) as usize,
            (((r0 >> 8) & 0xff00) + (r0 & 255)) as usize,
            (((r0 >> 16) & 0xff00) + ((r0 >> 8) & 255)) as usize,
            (((r0 >> 16) & 0xff00) + (r0 & 255)) as usize,
            ((r1 & 65535) + tag) as usize,
            0,
        ];
        let mask = c.dictionary.len() - 1;
        let a = c.dictionary[c.cursor.wrapping_sub(c.distance as usize) & mask];
        let b = c.dictionary[c.cursor.wrapping_sub(c.distance.wrapping_mul(2) as usize) & mask];
        let special = u32::from(c.special_distance) == c.distance;
        let skip = special && r0 & 255 == 1;
        let seed = if special {
            u32::from(r0 >> 16 == 0xf6ff)
        } else {
            c.position % c.distance
        };
        self.indices[7] = ((seed << 8) + u32::from(a.wrapping_sub(b))) as usize;
        self.tables[7]
            .get_mut(self.indices[7])
            .ok_or(CodecError::InvalidData)?
            .prediction = a.wrapping_mul(2).wrapping_sub(b);
        let mut best = 0;
        let mut winner = None;
        if !skip {
            for order in 0..8 {
                let entry = self.tables[order]
                    .get(self.indices[order])
                    .ok_or(CodecError::InvalidData)?;
                if entry.no == 0 || entry.streak >= 128 {
                    continue;
                }
                let score =
                    u32::from(entry.streak) * (u32::from(entry.yes) << 8) / u32::from(entry.no);
                if score > best {
                    best = score;
                    winner = Some(order);
                }
            }
        }
        if let Some(order) = winner {
            let entry = self.tables[order][self.indices[order]];
            if entry.yes > entry.no || entry.streak & 127 > 1 {
                self.selected = Some(Selected {
                    order,
                    index: self.indices[order],
                });
                self.distance_prediction = c.distance > 1 && order == 7;
                self.pair = if entry.no == 2 && (3..7).contains(&entry.yes) {
                    Some((entry.yes as usize - 3) * 8 + order)
                } else if entry.no == 3 && (4..8).contains(&entry.yes) {
                    Some(32 + (entry.yes as usize - 4) * 8 + order)
                } else {
                    None
                };
                return Ok(false);
            }
        }
        Ok(c.best_distance_count > 1)
    }
    pub fn update(&mut self, symbol: u8, record_price: bool) -> Result<(u32, bool), CodecError> {
        let mut cost = 0;
        let mut clear_fallback = false;
        for order in 0..8 {
            let entry = self.tables[order]
                .get_mut(self.indices[order])
                .ok_or(CodecError::InvalidData)?;
            if entry.no == 0 {
                *entry = Entry {
                    yes: 2,
                    no: 2,
                    prediction: symbol,
                    streak: 0,
                };
                continue;
            }
            let matched = symbol == entry.prediction;
            if self.selected.is_some_and(|s| s.order == order) {
                if record_price {
                    cost = price(
                        if matched { entry.yes } else { entry.no }.into(),
                        u32::from(entry.yes) + u32::from(entry.no),
                    )?;
                    clear_fallback = matched;
                }
                if let Some(index) = self.pair {
                    self.pairs[index].update(matched);
                }
            }
            entry.streak &= 127;
            let at = if matched { entry.yes } else { entry.no };
            if at >= 254 {
                entry.yes = ((u16::from(entry.yes) + 1) >> 1) as u8;
                entry.no = ((u16::from(entry.no) + 1) >> 1) as u8;
            }
            if matched {
                entry.yes = entry.yes.wrapping_add(1);
                if entry.streak < 127 {
                    entry.streak += 1;
                }
            } else {
                entry.no = entry.no.wrapping_add(1);
                if entry.streak < 2 {
                    entry.prediction = symbol;
                    entry.streak = 128;
                } else {
                    entry.streak = (entry.streak >> 1) + 128;
                }
            }
        }
        Ok((cost, clear_fallback))
    }
}
