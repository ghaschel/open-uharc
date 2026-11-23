//! Block framing and the text-to-byte history transition.
use super::{
    coding::Coding,
    mf::{hash_one, hash_three},
    state::{Detransform, PpmModel},
};
use crate::error::CodecError;
impl PpmModel {
    pub(crate) fn read_header(&mut self, coder: &mut Coding<'_, '_>) -> Result<(), CodecError> {
        self.byte_class = coder.uniform(2, 0)? as u8;
        if self.byte_class != 0 {
            return Ok(());
        }
        let mut total = 0;
        for shift in [0, 11, 22] {
            let chunk = coder.uniform(2048, 0)?;
            if shift == 22 && chunk > 1023 {
                return Err(CodecError::InvalidData);
            }
            total |= chunk << shift;
            if coder.uniform(2, 0)? == 0 {
                self.e0_blk_len = total;
                self.detr_thr2 = total;
                return Ok(());
            }
        }
        Err(CodecError::InvalidData)
    }
    pub(crate) fn read_block(&mut self, coder: &mut Coding<'_, '_>) -> Result<(), CodecError> {
        self.block_reset();
        let class = coder.uniform(10, 0)? as u8;
        self.c20 = 10;
        self.c24 = class.into();
        self.c28 = u32::from(class) + 1;
        self.select_class(class)
    }
    fn quarter_first_records(&mut self) {
        for base in 0..32768 {
            let mut index = base;
            while index < 0x40000 && self.rec1s[index][0] != 0 {
                let mut total = 0u32;
                for count in &mut self.rec1s[index][1..13] {
                    *count >>= 2;
                    total += u32::from(*count);
                }
                if total == 0 {
                    let mut next = index;
                    while next + 32768 < 0x40000 && self.rec1s[next + 32768][0] != 0 {
                        self.rec1s[next] = self.rec1s[next + 32768];
                        next += 32768;
                    }
                    self.rec1s[next][0] = 0;
                } else {
                    let row = &mut self.rec1s[index];
                    row[0] = (row[0] >> 2) + 1;
                    row[25] = (row[25] & 63) >> 1;
                    row[26] &= 15;
                    row[27] = 0;
                    if row[usize::from(row[26]) + 1] == 0 {
                        row[26] = 0;
                    }
                    index += 32768;
                }
            }
        }
    }
    pub(crate) fn promote_bytes(&mut self) -> Result<(), CodecError> {
        let saved_counters = (self.dcg, self.c4g, self.a8g);
        let old = self.win_pos;
        let mut saved = [0; 256];
        for (i, b) in saved.iter_mut().enumerate() {
            *b = self.window[((old + i as u32) & self.win_mask) as usize];
        }
        let start = (old + 0x140) & self.win_mask;
        let half = (self.win_wrap - 0x140) >> 1;
        let mut read = if half > self.last_ctx {
            0
        } else {
            (start + half) & self.win_mask
        };
        let mut write = start;
        let mut transform = Detransform::default();
        let mut expanded = Vec::new();
        expanded
            .try_reserve_exact(32)
            .map_err(|_| CodecError::AllocationFailed)?;
        while read != old {
            expanded.clear();
            transform.emit(
                self.window[read as usize],
                0,
                u32::MAX,
                u32::MAX,
                &mut expanded,
            )?;
            for &b in &expanded {
                self.window[write as usize] = !b;
                write = (write + 1) & self.win_mask;
                if write == read {
                    break;
                }
            }
            if write == read {
                break;
            }
            read = (read + 1) & self.win_mask;
        }
        self.win_pos = write;
        for (i, &b) in saved.iter().enumerate() {
            self.window[((write + i as u32) & self.win_mask) as usize] = b;
        }
        for i in 1..=64 {
            self.window[(start.wrapping_sub(i) & self.win_mask) as usize] = 0;
        }
        self.window.copy_within(..256, self.win_wrap as usize);
        self.quarter_first_records();
        self.rec2s.fill([0; 20]);
        self.ht1_pos.fill(u32::MAX);
        self.ht1_ctx.fill(u32::MAX);
        self.ht2_new.fill(u32::MAX);
        self.ht2_prev.fill(u32::MAX);
        self.len_tab.fill(0);
        self.link_tab.fill(0);
        self.roll_ctx0 = 0;
        self.roll_ctx1 = 0;
        self.roll_ctx2 = 0;
        self.flag393b = 0;
        let mut warm = start;
        let mut stop = if self.win_pos.wrapping_sub(start) & self.win_mask > 32768 {
            self.win_pos.wrapping_sub(32768) & self.win_mask
        } else {
            u32::MAX
        };
        while warm != self.win_pos {
            let h1 = hash_one(self.roll_ctx0);
            let h2 = hash_three(self.roll_ctx0, self.roll_ctx1, self.roll_ctx2);
            self.ht2_prev[h2] = self.ht2_new[h2];
            self.ht2_new[h2] = warm;
            self.ht1_pos[h1] = warm;
            self.ht1_ctx[h1] = self.roll_ctx0;
            if warm == stop {
                stop = u32::MAX;
            }
            if stop == u32::MAX {
                let context = self.roll_ctx0;
                let mut index = ((context >> 13) ^ context) as usize & 32767;
                while index < 0x40000 {
                    if self.rec1s[index][0] == 0 {
                        index += 0x40000;
                        break;
                    }
                    if self.first_tag(index) == context {
                        break;
                    }
                    index += 32768;
                }
                self.c48 = context;
                self.c38 = index as u32;
                if index < 0x40000 {
                    self.c1c = self.rec1s[index][..13].iter().map(|&b| u32::from(b)).sum();
                }
                self.first_record(self.window[warm as usize], index as u32, 255);
            }
            self.roll_ctx2 = (self.roll_ctx2 << 8) | (self.roll_ctx1 >> 24);
            self.roll_ctx1 = (self.roll_ctx1 << 8) | (self.roll_ctx0 >> 24);
            self.roll_ctx0 = (self.roll_ctx0 << 8) | u32::from(self.window[warm as usize]);
            warm = (warm + 1) & self.win_mask;
        }
        (self.dcg, self.c4g, self.a8g) = saved_counters;
        self.seed_probabilities();
        self.e0_blk_len = u32::MAX;
        self.byte_class = 1;
        Ok(())
    }
    pub(crate) fn boundary(
        &self,
        ends: &[u32],
        member: &mut usize,
        previous: usize,
        size: usize,
    ) -> usize {
        let period = 0x40000 >> (self.byte_class * 2);
        let target = (previous + (size - previous).min(period))
            .min(self.e0_blk_len as usize)
            .min(self.detr_thr1 as usize);
        while *member < ends.len() && (ends[*member] as usize) < target {
            *member += 1;
        }
        ends.get(*member).map_or(size, |&end| end as usize)
    }
}
