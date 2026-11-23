//! Instance-owned raw-byte prediction history and confidence records.
use super::{state::PpmModel, tables::*};
use crate::{error::CodecError, shared::lzp::reset_vec};
fn record(level: usize, context: u32) -> usize {
    (BC1_LVLOFF[level] + context * 4) as usize
}
impl PpmModel {
    pub(crate) fn byte_block_reset(&mut self) -> Result<(), CodecError> {
        reset_vec(&mut self.byte_state.lvl, 0x400000, 0)?;
        self.byte_state.ring.fill(1);
        self.byte_state.conf.fill(0);
        self.byte_state.pred.fill(255);
        Ok(())
    }
    pub(crate) fn byte_reset(&mut self) -> Result<(), CodecError> {
        self.byte_block_reset()?;
        let s = &mut self.byte_state;
        s.win.fill(0);
        s.wpos = 0x140;
        s.ring_ptr = -1;
        s.best = 8;
        s.last_best = 0;
        s.best_pred = 0;
        s.best_flags = 0;
        Ok(())
    }
    pub(crate) fn byte_predecode(&mut self) -> bool {
        let (r0, r1) = (self.roll_ctx0, self.roll_ctx1);
        let b0 = r0 & 255;
        let b1 = (r0 >> 8) & 255;
        let b2 = (r0 >> 16) & 255;
        let b3 = r0 >> 24;
        let depth = if r0 & 0xffff0000 == 0xffff0000 {
            0x10000
        } else if r0 & 65535 == 65535 {
            0x20000
        } else if r0 & 0xff000000 == 0xff000000 {
            0x30000
        } else if r0 & 0xff0000 == 0xff0000 {
            0x40000
        } else if r0 & 0xff00 == 0xff00 {
            0x50000
        } else if b0 == 255 {
            0x60000
        } else {
            0
        };
        let s = &mut self.byte_state;
        s.ctx = [
            (b3 << 8) + (r1 >> 24),
            (r0 >> 8) & 65535,
            (r0 >> 16) & 65535,
            (b2 << 8) + b0,
            (b3 << 8) + b1,
            (b3 << 8) + b0,
            (r1 & 65535) + depth,
            0,
        ];
        let (a, b, flag) = if self.brf0 != 0 && u32::from(self.flag3939) != self.brf0 {
            (
                self.window[(self.win_pos.wrapping_sub(self.brf0) & self.win_mask) as usize],
                self.window[(self.win_pos.wrapping_sub(2 * self.brf0) & self.win_mask) as usize],
                ((self.last_ctx % self.brf0) << 8) & 65535,
            )
        } else {
            (
                s.win[(s.wpos.wrapping_sub(1) & 4095) as usize],
                s.win[(s.wpos.wrapping_sub(2) & 4095) as usize],
                if r0 >> 16 == 0xf6ff { 256 } else { 0 },
            )
        };
        s.ctx[7] = (flag + u32::from(a.wrapping_sub(b))) & 65535;
        s.f154_pending = 0;
        s.lvl[record(7, s.ctx[7]) + 2] = a.wrapping_mul(2).wrapping_sub(b);
        if b0 == 255 {
            s.ctx[1] += 65536;
            s.ctx[2] += 65536;
        }
        s.ring_ptr = -1;
        s.rec_ok = 0;
        s.fired393c = 0;
        let (mut best, mut level) = (0, 8);
        for k in 0..8 {
            let p = &s.lvl[record(k, s.ctx[k])..];
            if p[0] == 0 || p[3] >= 128 {
                continue;
            }
            let score = ((u32::from(p[1]) << 8) * u32::from(p[3])) / u32::from(p[0]);
            if score > best {
                best = score;
                level = k;
            }
        }
        s.best = level as i32;
        if level == 8 {
            if self.br18 > 1 {
                self.rank_small[self.rank_ptr_small as usize] >>= 1;
            }
            s.ring_flag = 1;
            return false;
        }
        let p = &s.lvl[record(level, s.ctx[level])..];
        let (c0, c1) = (u32::from(p[0]), u32::from(p[1]));
        s.best_pred = p[2];
        s.best_flags = p[3];
        s.best_c0 = p[0];
        s.best_c1 = p[1];
        if c1 <= c0 && s.best_flags & 127 <= 1 {
            if self.br18 > 1 {
                self.rank_small[self.rank_ptr_small as usize] >>= 1;
            }
            s.ring_flag = 1;
            return false;
        }
        s.fired393c = i32::from(self.brf0 > 1 && level == 7);
        s.last_best = level as i32;
        s.rec_ok = 1;
        s.ring_flag = i32::from(!(c0 * 5 <= c1 * 3 || s.best_flags & 127 > 2));
        if c0 == 2 && (3..=6).contains(&c1) {
            s.ring_ptr = (((c1 << 3) - 24 + level as u32) * 2) as i32;
        } else if c0 == 3 && (4..=7).contains(&c1) {
            s.ring_ptr = (((c1 << 3) - 32 + level as u32) * 2 + 64) as i32;
        }
        true
    }
    pub(crate) fn byte_ring_masses(&self, weights: [u32; 3], symbols: [u8; 3]) -> (u32, u32) {
        let s = &self.byte_state;
        let (mut miss, mut hit) = if s.ring_ptr < 0 {
            (u32::from(s.best_c0), u32::from(s.best_c1))
        } else {
            let p = s.ring_ptr as usize;
            (u32::from(s.ring[p]), u32::from(s.ring[p + 1]))
        };
        hit += BC1_WT070[usize::from((s.best_flags >> 3) & 15)];
        for k in 0..3 {
            if s.best_pred == symbols[k] {
                hit += weights[k];
            } else {
                miss += weights[k];
            }
        }
        (miss, hit)
    }
    pub(crate) fn byte_post_update(&mut self, symbol: u8) {
        let s = &mut self.byte_state;
        for level in 0..8 {
            let p = &mut s.lvl[record(level, s.ctx[level])..][..4];
            if p[0] == 0 {
                p.copy_from_slice(&[2, 2, symbol, 0]);
                continue;
            }
            let (mut c0, mut c1, c2) = (p[0], p[1], p[2]);
            if level as i32 == s.last_best {
                if s.ring_ran != 0 {
                    let numerator = if symbol == c2 {
                        self.flag3943 = 0;
                        c1
                    } else {
                        c0
                    };
                    s.f154_key = (u32::from(numerator) << 14) / (u32::from(c0) + u32::from(c1));
                    s.f154_pending = 1;
                    if s.f154_key < 0x4000 {
                        self.bfc = self
                            .bfc
                            .wrapping_add(u32::from(self.f154[s.f154_key as usize]));
                    }
                }
                if s.ring_ptr >= 0 {
                    let rp = s.ring_ptr as usize;
                    s.ring[rp + usize::from(symbol == c2)] += 1;
                    if s.ring[rp] >= 254 || s.ring[rp + 1] >= 254 {
                        s.ring[rp] = ((u16::from(s.ring[rp]) + 1) >> 1) as u8;
                        s.ring[rp + 1] = ((u16::from(s.ring[rp + 1]) + 1) >> 1) as u8;
                    }
                }
            }
            let c3 = p[3] & 127;
            if symbol == c2 {
                if c1 >= 254 {
                    c0 = ((u16::from(c0) + 1) >> 1) as u8;
                    c1 = ((u16::from(c1) + 1) >> 1) as u8;
                }
                c1 += 1;
                p[3] = c3.saturating_add(1).min(127);
            } else {
                if c0 >= 254 {
                    c0 = ((u16::from(c0) + 1) >> 1) as u8;
                    c1 = ((u16::from(c1) + 1) >> 1) as u8;
                }
                c0 += 1;
                if c3 < 2 {
                    p[2] = symbol;
                    p[3] = 128;
                } else {
                    p[3] = (c3 >> 1) + 128;
                }
            }
            p[0] = c0;
            p[1] = c1;
        }
    }
    pub(crate) fn byte_finish(&mut self, ctx: u8, symbol: u8) {
        let s = &mut self.byte_state;
        let i = ctx as usize;
        if symbol == s.pred[i] {
            s.conf[i] = (s.conf[i] + 1).min(15);
        } else {
            s.pred[i] = symbol;
            s.conf[i] = 0;
        }
        s.win[(s.wpos & 4095) as usize] = symbol;
        s.wpos = s.wpos.wrapping_add(1);
    }
}
