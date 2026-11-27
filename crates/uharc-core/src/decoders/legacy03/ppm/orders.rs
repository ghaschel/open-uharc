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

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) struct Selected {
    pub order: usize,
    pub index: usize,
}
pub(super) struct Orders {
    pub tables: [Vec<Entry>; 8],
    pub indices: [usize; 8],
    pub pairs: [BinaryCounts; 32],
    pub selected: Option<Selected>,
    pub pair: Option<usize>,
    pub distance_prediction: bool,
}
impl Default for Orders {
    fn default() -> Self {
        Self {
            tables: std::array::from_fn(|_| Vec::new()),
            indices: [0; 8],
            pairs: [BinaryCounts([1, 1]); 32],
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
                self.pair = if entry.no == 2 && (3..5).contains(&entry.yes) {
                    Some((entry.yes as usize - 3) * 8 + order)
                } else if entry.no == 3 && (4..6).contains(&entry.yes) {
                    Some(16 + (entry.yes as usize - 4) * 8 + order)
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
