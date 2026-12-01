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

#[cfg(test)]
mod record_lookup_tests {
    use super::*;
    // Frozen scalar record transitions from the accepted pre-task source.
    fn scalar_sort_first(row: &mut [u8; 32], mut slot: usize) -> usize {
        while slot > 0 && row[slot + 1] >= row[slot] {
            row.swap(slot, slot + 1);
            row.swap(slot + 12, slot + 13);
            row[26] = row[26].wrapping_sub(1);
            slot -= 1;
        }
        slot
    }
    fn scalar_sort_second(row: &mut [u8; 20], mut slot: usize) -> usize {
        while slot > 0 && row[slot + 1] >= row[slot] {
            row.swap(slot, slot + 1);
            row.swap(slot + 8, slot + 9);
            row[19] = row[19].wrapping_sub(1);
            slot -= 1;
        }
        slot
    }
    fn scalar_update_first(
        row: &mut [u8; 32],
        symbol: u8,
        hint: u8,
        total: u32,
        seed: u8,
    ) -> (usize, bool) {
        let mut slot = if hint != 255 {
            hint as usize
        } else {
            row[13..25].iter().position(|&b| b == symbol).unwrap_or(12)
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
            return (scalar_sort_first(row, slot), false);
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
        (scalar_sort_first(row, slot), true)
    }
    fn scalar_record_globals(m: &mut PpmModel) {
        m.dcg = m.dcg.wrapping_add(2);
        if m.dcg > 2048 {
            m.dcg >>= 1;
            m.c4g >>= 1;
            m.a8g >>= 1;
        }
    }
    fn scalar_replace_first(m: &mut PpmModel, symbol: u8, record: u32) {
        let base = record as usize & 0x7fff;
        let (mut best, mut offset) = (0, 0);
        if m.rec1s[base][0] != 0 {
            let mut current = base;
            loop {
                let count = u32::from(m.rec1s[current][1]) + 1;
                let mut score = m.rec1s[base + best][25] & 63;
                if u32::from(m.rec1s[base + best][1]) > count {
                    score += 1;
                }
                if score > m.rec1s[current][25] & 63 {
                    best = offset;
                }
                offset += 0x8000;
                current += 0x8000;
                if offset >= 0x40000 {
                    break;
                }
                if m.rec1s[current][0] == 0 {
                    best = offset;
                    break;
                }
            }
        }
        if offset < 0x38000 {
            m.rec1s[base + offset + 0x8000][0] = 0;
        }
        let row = &mut m.rec1s[base + best];
        row.fill(0);
        row[0] = 1;
        row[26] = 32;
        row[1] = m.s48.wrapping_add(1);
        row[13] = symbol;
        row[28..].copy_from_slice(&m.c48.to_le_bytes());
        m.c38 = base as u32;
        m.link_tab[m.link_ptr as usize] = row[26];
    }
    fn scalar_first_record(m: &mut PpmModel, symbol: u8, record: u32, hint: u8) {
        if record >= 0x40000 {
            scalar_replace_first(m, symbol, record);
            return;
        }
        let row = &m.rec1s[record as usize];
        let slot = if hint == 255 {
            row[13..25].iter().position(|&b| b == symbol).unwrap_or(12)
        } else {
            hint as usize
        };
        if m.flag3938 != 0 && slot < 12 && row[slot + 1] >> 6 > row[0] {
            m.a8g = m.a8g.wrapping_add(4);
        }
        if m.flag393b != 0 {
            let count = if slot < 12 {
                m.s3e = 0;
                m.byte_state.ring_ran = 0;
                m.flag3943 = 0;
                row[slot + 1]
            } else {
                row[0]
            };
            if let Some(probability) = (u32::from(count) << 14).checked_div(m.c3c)
                && probability < 0x4000
            {
                m.bfc = m.bfc.wrapping_add(m.f154[probability as usize].into());
            }
        }
        let (slot, bump) =
            scalar_update_first(&mut m.rec1s[record as usize], symbol, hint, m.c1c, m.s48);
        if bump {
            m.c4g = m.c4g.wrapping_add(5);
        }
        m.s47 = slot as u8;
        scalar_record_globals(m);
        m.link_tab[m.link_ptr as usize] = m.rec1s[record as usize][26];
    }
    fn scalar_second_record(m: &mut PpmModel, symbol: u8, heavy: bool) {
        let row = &mut m.rec2s[m.c40 as usize];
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
            m.s49 = 0;
        }
        let mut slot = if heavy && m.s49 != 255 {
            m.s49 as usize
        } else {
            row[9..17].iter().position(|&b| b == symbol).unwrap_or(8)
        };
        if heavy && m.s3e != 0 {
            if slot < 8 {
                m.byte_state.ring_ran = 0;
                m.flag3943 = 0;
            }
            let count = row[if slot < 8 { slot + 1 } else { 0 }];
            let probability = ((u32::from(count) << 14).checked_div(m.c4c).unwrap_or(0)) & 0x1ffff;
            if probability < 0x4000 {
                m.bfc = m.bfc.wrapping_add(m.f154[probability as usize].into());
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
                m.c50 = m.c50.wrapping_mul(4).wrapping_sub(m.c50) >> 2;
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
                m.c4g = m.c4g.wrapping_add(5);
            }
            slot = scalar_sort_second(row, slot);
        } else {
            if heavy {
                m.c50 = m.c50.wrapping_add(1);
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
                slot = scalar_sort_second(row, next);
            } else {
                slot = 0;
            }
        }
        m.s49 = slot as u8;
        if heavy {
            scalar_record_globals(m);
        }
    }
    fn new_model() -> PpmModel {
        let mut m = PpmModel {
            rec2s: vec![[0; 20]; 16],
            link_tab: vec![0; 1024],
            f154: super::super::tables::PPMS_F154.to_vec(),
            dcg: u32::MAX - 7,
            c4g: u32::MAX - 11,
            a8g: u32::MAX - 13,
            c50: u32::MAX - 3,
            bfc: u32::MAX - 101,
            ..PpmModel::default()
        };
        m.rec1s.reset().unwrap();
        m
    }
    fn assert_state(a: &PpmModel, b: &PpmModel, step: usize) {
        for base in [0, 1, 16383, 32767] {
            for bank in 0..8 {
                assert_eq!(
                    a.rec1s[base + bank * 32768],
                    b.rec1s[base + bank * 32768],
                    "first row step={step}"
                );
            }
        }
        assert_eq!(a.rec2s, b.rec2s, "all second rows step={step}");
        assert_eq!(a.link_tab, b.link_tab, "links step={step}");
        assert_eq!(
            a.byte_state.ring_ran, b.byte_state.ring_ran,
            "ring state step={step}"
        );
        assert_eq!(a.dcg, b.dcg, "dcg step={step}");
        assert_eq!(a.c4g, b.c4g, "c4g step={step}");
        assert_eq!(a.a8g, b.a8g, "a8g step={step}");
        assert_eq!(a.c38, b.c38, "c38 step={step}");
        assert_eq!(a.c48, b.c48, "c48 step={step}");
        assert_eq!(a.c40, b.c40, "c40 step={step}");
        assert_eq!(a.c1c, b.c1c, "c1c step={step}");
        assert_eq!(a.c3c, b.c3c, "c3c step={step}");
        assert_eq!(a.c4c, b.c4c, "c4c step={step}");
        assert_eq!(a.s48, b.s48, "s48 step={step}");
        assert_eq!(a.s47, b.s47, "s47 step={step}");
        assert_eq!(a.s49, b.s49, "s49 step={step}");
        assert_eq!(a.s3e, b.s3e, "s3e step={step}");
        assert_eq!(a.flag3938, b.flag3938, "flag3938 step={step}");
        assert_eq!(a.flag393b, b.flag393b, "flag393b step={step}");
        assert_eq!(a.flag3943, b.flag3943, "flag3943 step={step}");
        assert_eq!(a.bfc, b.bfc, "bfc step={step}");
        assert_eq!(a.c50, b.c50, "c50 step={step}");
        assert_eq!(a.link_ptr, b.link_ptr, "link_ptr step={step}");
    }
    #[test]
    fn scalar_record_traces_preserve_collisions_replacement_promotion_and_duplicates() {
        let mut actual = new_model();
        let mut expected = new_model();
        let mut random = 0x72ba91f3_u32;
        for step in 0..4096_usize {
            let base = [0, 1, 16383, 32767][(step / 32) % 4];
            let tag = ((step % 16) as u32).wrapping_mul(0x10008004) ^ ((step / 64) % 4) as u32;
            random = random.wrapping_mul(1664525).wrapping_add(1013904223);
            let mut symbol = if step % 4 == 0 {
                (random >> 24) as u8
            } else {
                (step % 13) as u8
            };
            let mut bank = 0;
            while bank < 8
                && actual.rec1s[base + bank * 32768][0] != 0
                && actual.rec1s[base + bank * 32768][28..32] != tag.to_le_bytes()
            {
                bank += 1;
            }
            let mut record = base + bank * 32768;
            if bank < 8 && actual.rec1s[record][0] == 0 {
                record += 0x40000;
            }
            if record < 0x40000 && step % 17 == 0 {
                symbol = actual.rec1s[record][13];
                for model in [&mut actual, &mut expected] {
                    model.rec1s[record][14] = symbol;
                }
            }
            let total = if record < 0x40000 {
                actual.rec1s[record][..13]
                    .iter()
                    .map(|&b| u32::from(b))
                    .sum()
            } else {
                0
            };
            let hint = if record < 0x40000 && step % 5 == 0 {
                actual.rec1s[record][13..25]
                    .iter()
                    .position(|&b| b == symbol)
                    .unwrap_or(12) as u8
            } else {
                255
            };
            for model in [&mut actual, &mut expected] {
                model.c48 = tag;
                model.c38 = base as u32;
                model.c1c = if step % 19 == 0 { u32::MAX } else { total };
                model.c3c = if step % 23 == 0 { 0 } else { total.max(1) };
                model.s48 = [0, 1, 7, 255][step % 4];
                model.flag3938 = (step & 1) as u8;
                model.flag393b = ((step >> 1) & 1) as u8;
                model.s3e = 1;
                model.byte_state.ring_ran = 1;
                model.flag3943 = 1;
                model.link_ptr = (step % 1024) as u32;
            }
            actual.first_record(symbol, record as u32, hint);
            scalar_first_record(&mut expected, symbol, record as u32, hint);
            assert_state(&actual, &expected, step);
            let short = step % 16;
            let heavy = step % 3 != 0;
            if step % 11 == 0 {
                symbol = actual.rec2s[short][9];
                for model in [&mut actual, &mut expected] {
                    model.rec2s[short][10] = symbol;
                }
            }
            let hint = if step % 7 == 0 {
                actual.rec2s[short][9..17]
                    .iter()
                    .position(|&b| b == symbol)
                    .unwrap_or(8) as u8
            } else {
                255
            };
            for model in [&mut actual, &mut expected] {
                model.c40 = short as u32;
                model.s49 = hint;
                model.c4c = if step % 23 == 0 {
                    0
                } else {
                    u32::from(model.rec2s[short][18]).max(1)
                };
                model.s3e = (step & 1) as u8;
                model.byte_state.ring_ran = 1;
                model.flag3943 = 1;
            }
            actual.second_record(symbol, heavy);
            scalar_second_record(&mut expected, symbol, heavy);
            assert_state(&actual, &expected, step);
        }
        // Every other bucket remains untouched; all possible written rows were compared
        // after each transition above, including replacement and promotion.
        for index in 0..0x40000 {
            if ![0, 1, 16383, 32767].contains(&(index & 32767)) {
                assert_eq!(actual.rec1s[index], [0; 32]);
                assert_eq!(expected.rec1s[index], [0; 32]);
            }
        }
    }
}
