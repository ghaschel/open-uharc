//! PPM record replacement, stable ranking and fixed-width counters.
use super::{
    state::PpmModel,
    tables::{PPMS_REC1THR, PPMS_REC2THR},
};
fn sort_first(row: &mut [u8; 32], mut slot: usize) -> usize {
    while slot > 0 && row[slot + 1] >= row[slot] {
        row.swap(slot, slot + 1);
        row.swap(slot + 12, slot + 13);
        row[26] = row[26].wrapping_sub(1);
        slot -= 1;
    }
    slot
}
fn sort_second(row: &mut [u8; 20], mut slot: usize) -> usize {
    while slot > 0 && row[slot + 1] >= row[slot] {
        row.swap(slot, slot + 1);
        row.swap(slot + 8, slot + 9);
        row[19] = row[19].wrapping_sub(1);
        slot -= 1;
    }
    slot
}
fn update_first(row: &mut [u8; 32], symbol: u8, hint: u8, total: u32, seed: u8) -> (usize, bool) {
    let mut slot = if hint != 255 {
        hint as usize
    } else {
        (0..12).find(|&i| row[13 + i] == symbol).unwrap_or(12)
    };
    let mut halve = u32::from(PPMS_REC1THR[row[0] as usize]) < total;
    if slot >= 12 {
        if halve {
            for f in &mut row[..=12] {
                *f = f.wrapping_add(1) >> 1;
            }
        }
        row[0] = row[0].wrapping_add(2);
        row[27] >>= 1;
        slot = 1;
        while slot < 11 && row[slot + 1] != 0 {
            slot += 1;
        }
        if row[slot + 1] < 6 {
            row[slot + 1] = seed.wrapping_add(2);
            row[slot + 13] = symbol;
            row[26] = slot as u8;
        } else {
            slot = 0;
        }
        row[25] = (row[25] & 192) | ((row[25] & 63) >> 1);
        return (sort_first(row, slot), false);
    }
    let mut flags = row[25] & 192;
    if u32::from(row[slot + 1]) + 1 < u32::from(row[1]) >> 1 {
        if flags == 192 {
            halve = true;
        }
        flags = flags.wrapping_add(64);
    } else {
        flags = (flags >> 1) & 192;
    }
    row[25] = (row[25] & 63) | flags;
    if halve || slot != 0 && row[26] >> 4 >= 4 && usize::from(row[26] & 15) == slot {
        for f in &mut row[..=12] {
            *f = f.wrapping_add(1) >> 1;
        }
    }
    row[slot + 1] = row[slot + 1].wrapping_add(2);
    if row[25] & 63 < 63 {
        row[25] += 1;
    }
    if usize::from(row[26] & 15) == slot {
        if row[26] < 240 {
            row[26] += 16;
        }
        if row[27] < 248 {
            row[27] += 8;
        }
    } else {
        row[26] = slot as u8;
        row[27] >>= 1;
    }
    (sort_first(row, slot), true)
}
impl PpmModel {
    pub(crate) fn record_globals(&mut self) {
        self.dcg = self.dcg.wrapping_add(2);
        if self.dcg > 2048 {
            self.dcg >>= 1;
            self.c4g >>= 1;
            self.a8g >>= 1;
        }
    }
    fn replace_first(&mut self, symbol: u8, record: u32) {
        let base = record as usize & 0x7fff;
        let (mut best, mut offset) = (0, 0);
        if self.rec1s[base][0] != 0 {
            let mut current = base;
            loop {
                let count = u32::from(self.rec1s[current][1]) + 1;
                let mut score = self.rec1s[base + best][25] & 63;
                if u32::from(self.rec1s[base + best][1]) > count {
                    score += 1;
                }
                if score > self.rec1s[current][25] & 63 {
                    best = offset;
                }
                offset += 0x8000;
                current += 0x8000;
                if offset >= 0x40000 {
                    break;
                }
                if self.rec1s[current][0] == 0 {
                    best = offset;
                    break;
                }
            }
        }
        if offset < 0x38000 {
            self.rec1s[base + offset + 0x8000][0] = 0;
        }
        let row = &mut self.rec1s[base + best];
        row.fill(0);
        row[0] = 1;
        row[26] = 32;
        row[1] = self.s48.wrapping_add(1);
        row[13] = symbol;
        row[28..].copy_from_slice(&self.c48.to_le_bytes());
        self.c38 = base as u32;
        self.link_tab[self.link_ptr as usize] = row[26];
    }
    pub(crate) fn first_record(&mut self, symbol: u8, record: u32, hint: u8) {
        if record >= 0x40000 {
            self.replace_first(symbol, record);
            return;
        }
        let row = &self.rec1s[record as usize];
        let slot = if hint == 255 {
            (0..12).find(|&i| row[13 + i] == symbol).unwrap_or(12)
        } else {
            hint as usize
        };
        if self.flag3938 != 0 && slot < 12 && row[slot + 1] >> 6 > row[0] {
            self.a8g = self.a8g.wrapping_add(4);
        }
        if self.flag393b != 0 {
            let count = if slot < 12 {
                self.s3e = 0;
                self.byte_state.ring_ran = 0;
                self.flag3943 = 0;
                row[slot + 1]
            } else {
                row[0]
            };
            if let Some(probability) = (u32::from(count) << 14).checked_div(self.c3c)
                && probability < 0x4000
            {
                self.bfc = self
                    .bfc
                    .wrapping_add(self.f154[probability as usize].into());
            }
        }
        let (slot, bump) = update_first(
            &mut self.rec1s[record as usize],
            symbol,
            hint,
            self.c1c,
            self.s48,
        );
        if bump {
            self.c4g = self.c4g.wrapping_add(5);
        }
        self.s47 = slot as u8;
        self.record_globals();
        self.link_tab[self.link_ptr as usize] = self.rec1s[record as usize][26];
    }
    pub(crate) fn second_record(&mut self, symbol: u8, heavy: bool) {
        let row = &mut self.rec2s[self.c40 as usize];
        let increment = if heavy { 4u8 } else { 1u8 };
        if row[0] == 0 {
            row.fill(0);
            row[0] = if heavy { 3 } else { 2 };
            row[1] = row[0];
            row[18] = row[0] * 2;
            row[9] = symbol;
            return;
        }
        if !heavy {
            self.s49 = 0;
        }
        let mut slot = if heavy && self.s49 != 255 {
            self.s49 as usize
        } else {
            (0..8).find(|&i| row[9 + i] == symbol).unwrap_or(8)
        };
        if heavy && self.s3e != 0 {
            if slot < 8 {
                self.byte_state.ring_ran = 0;
                self.flag3943 = 0;
            }
            let count = row[if slot < 8 { slot + 1 } else { 0 }];
            let probability =
                ((u32::from(count) << 14).checked_div(self.c4c).unwrap_or(0)) & 0x1ffff;
            if probability < 0x4000 {
                self.bfc = self
                    .bfc
                    .wrapping_add(self.f154[probability as usize].into());
            }
        }
        if row[18] > PPMS_REC2THR[row[0] as usize] {
            row[18] = 0;
            for i in (0..=8).rev() {
                row[i] = row[i].wrapping_add(1) >> 1;
                row[18] = row[18].wrapping_add(row[i]);
            }
        }
        row[18] = row[18].wrapping_add(increment);
        if slot < 8 {
            if heavy {
                self.c50 = self.c50.wrapping_mul(4).wrapping_sub(self.c50) >> 2;
                row[17] >>= 1;
            }
            row[slot + 1] = row[slot + 1].wrapping_add(increment);
            if usize::from(row[19] & 15) == slot {
                if row[19] < (if heavy { 240 } else { 64 }) {
                    row[19] += 16;
                }
            } else {
                row[19] = slot as u8;
            }
            if heavy {
                self.c4g = self.c4g.wrapping_add(5);
            }
            slot = sort_second(row, slot);
        } else {
            if heavy {
                self.c50 = self.c50.wrapping_add(1);
            }
            row[17] = row[17].wrapping_add(1);
            row[0] = row[0].wrapping_add(increment);
            let mut next = 1;
            while next < 7 && row[next + 1] != 0 {
                next += 1;
            }
            if row[next + 1] < 12 {
                row[18] = row[18].wrapping_add(increment.wrapping_sub(row[next + 1]));
                row[next + 1] = increment;
                row[next + 9] = symbol;
                row[19] = next as u8;
                slot = sort_second(row, next);
            } else {
                slot = 0;
            }
        }
        self.s49 = slot as u8;
        if heavy {
            self.record_globals();
        }
    }
}
