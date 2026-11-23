//! History, rank and age maintenance shared by both PPM directions.
use super::state::PpmModel;
impl PpmModel {
    pub(crate) fn ring_recompute(&mut self) {
        let (c0, c1) = (self.roll_ctx0, self.roll_ctx1);
        self.ring_off = [
            ((c0 >> 16) & 0xff00) + (c1 >> 24),
            ((c0 >> 8) & 65535) + 65536,
            ((c0 >> 8) & 0xff00) + 131072 + (c0 & 255),
            ((c0 << 8) & 0xff00) + 196608 + (c1 & 255),
        ];
    }
    pub(crate) fn ring_store(&mut self, symbol: u8) {
        for &offset in &self.ring_off {
            self.ring_buf[offset as usize] = symbol;
        }
    }
    pub(crate) fn last_symbol_predict(&mut self) {
        for &offset in &self.ring_off {
            self.last_sym[self.ring_buf[offset as usize] as usize] = self.last_ctx;
        }
    }
    pub(crate) fn marker(&mut self, symbol: u8) {
        let half = (self.last_ctx & 1) as usize;
        let other = 1 - half;
        self.marker_c[half] = (self.marker_c[half] * 2) & 15;
        self.marker_c[2 + half] = (self.marker_c[2 + half] * 2) & 15;
        self.marker_fl = 0;
        if symbol < 128 {
            return;
        }
        if symbol == 255 {
            self.marker_c[2 + half] += 1;
            if self.marker_c[other] == 15 && self.marker_c[other] == self.marker_c[2 + half] {
                self.marker_fl = 2;
            }
            return;
        }
        if (128..=223).contains(&symbol) || (242..=246).contains(&symbol) {
            self.marker_c[half] += 1;
            if self.marker_c[2 + other] == 15 && self.marker_c[half] == 15 {
                self.marker_fl = 1;
            }
        }
    }
    pub(crate) fn rank(&mut self, symbol: u8) {
        let pos = self.win_pos;
        let mask = self.win_mask;
        if symbol != 0 && symbol != 255 {
            let mut distance = pos.wrapping_sub(self.recency[symbol as usize]) & mask;
            if distance >= 256 {
                distance = pos.wrapping_sub(self.recency[symbol.wrapping_sub(1) as usize]) & mask;
                if distance >= 256 {
                    distance =
                        pos.wrapping_sub(self.recency[symbol.wrapping_add(1) as usize]) & mask;
                }
            }
            if distance != 0 && distance < 256 {
                self.hist[distance as usize] = self.hist[distance as usize].wrapping_add(1);
                let best = self.br18;
                if distance != best {
                    if symbol == self.window[(pos.wrapping_sub(best) & mask) as usize] {
                        self.hist[best as usize] = self.hist[best as usize].wrapping_add(1);
                    } else {
                        self.br10 = self.br10.wrapping_add(2);
                    }
                    if distance == self.br14 {
                        if self.hist[distance as usize] >= self.hist[best as usize] {
                            self.br14 = best;
                            self.br18 = distance;
                            if distance > 1 {
                                self.brf0 = distance;
                            }
                        }
                    } else {
                        self.br14 = distance;
                    }
                }
            }
            self.br10 = self.br10.wrapping_add(1);
            if self.br10 >= 40 {
                for f in &mut self.hist {
                    *f >>= 1;
                }
                let best = self.br18 as usize;
                self.hist[best] += 1;
                self.br10 = 0;
                if best == 1 && self.hist[1] < 4 {
                    self.hist[1] += 1;
                }
            }
            self.recency[symbol as usize] = pos;
        }
        if self.byte_class != 0 {
            self.t46a[symbol as usize] = pos.wrapping_add(64);
        }
    }
    pub(crate) fn age_commit(&mut self, index: usize, cost: u32) {
        self.age_ctr = index as u32;
        self.age = self
            .age
            .wrapping_sub(self.age_ring[index])
            .wrapping_add(cost);
        self.age_ring[index] = cost;
    }
    pub(crate) fn update_predicted_byte(&mut self, ctx: usize, symbol: u8) {
        if self.pred_byte[ctx] == symbol {
            self.cls_idx[ctx] = (self.cls_idx[ctx] + 1).min(15);
        } else {
            self.pred_byte[ctx] = symbol;
            self.cls_idx[ctx] = 0;
        }
    }
    pub(crate) fn update_rolling(&mut self, mut symbol: u8) {
        if self.byte_class == 0 && (4..=6).contains(&symbol) {
            if self.roll_ctx0 & 255 == 223 {
                return;
            }
            symbol = 223;
        }
        self.roll_ctx2 = (self.roll_ctx2 << 8) | (self.roll_ctx1 >> 24);
        self.roll_ctx1 = (self.roll_ctx1 << 8) | (self.roll_ctx0 >> 24);
        self.roll_ctx0 = (self.roll_ctx0 << 8) | u32::from(symbol);
    }
    pub(crate) fn context(&self) -> usize {
        (self.c48 & 255) as usize
            + if self.byte_class == 0 && self.novel[((self.c48 >> 8) & 255) as usize] != 0 {
                256
            } else {
                0
            }
    }
    pub(crate) fn predicted_byte_gate(&self) -> bool {
        self.byte_class != 0
            && self.br18 > 1
            && self.rank_ptr_small <= 0x108
            && self.rank_small[self.rank_ptr_small as usize] != 0
    }
    pub(crate) fn window_predictor_gate(&self) -> bool {
        if self.cls_flag31 != 0 {
            self.rec_a[0].wrapping_mul(31) < self.rec_a[1].wrapping_mul(32)
        } else {
            self.rec_a[0] < self.rec_a[1]
        }
    }
    pub(crate) fn update_rank_pointers(&mut self) {
        if self.br18 <= 1 && !(2..=4).contains(&(self.brf0 & 255)) {
            return;
        }
        let rank = self.brf0;
        if rank == 0 {
            return;
        }
        self.rank_ptr_small = rank;
        self.rank_ptr_large = rank;
        if rank <= 4 {
            self.rank_ptr_small = self.rank_small_base[rank as usize] + self.last_ctx % rank;
        }
        if rank <= 16 {
            self.rank_ptr_large = self.rank_large_base[rank as usize] + self.last_ctx % rank;
        }
    }
}
