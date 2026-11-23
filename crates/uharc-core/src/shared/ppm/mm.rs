//! Owned multimedia predictors; reference arithmetic and update order are preserved.
use super::{
    state::{Multimedia6, Multimedia7},
    tables::*,
};
#[inline]
fn ppm_sext8(b: u8) -> i32 {
    {
        if b as i32 & 0x80_i32 != 0 {
            b as i32 - 256_i32
        } else {
            b as i32
        }
    }
}
fn mm6_fold_distance_12bit(v: i32) -> i32 {
    {
        let i: i32 = v & 0xfff_i32;
        if i <= 0x800_i32 {
            return i;
        }
        0x1000_i32 - i
    }
}
pub fn ppm_mm6_reset(s: &mut Multimedia6) {
    {
        *s = Default::default();
        s.cand_best2 = 2_i32;
        s.slot_hash[0] = 0xffffffff_u32;
        s.slot_hash74[0] = 0xffffffff_u32;
        s.slot_hash78[0] = 0xffffffff_u32;
    }
}
pub fn ppm_mm6_update(s: &mut Multimedia6, out_byte: u8, delta_byte: u8, position: u32) {
    {
        let mut min_v: i32;
        let mut v: i32;
        let mut sum: i32;
        let mut d1: i32;
        let mut d2: i32;
        let mut d3: i32;
        let mut edi_min: i32;
        let mut i: i32;
        let mut k: i32;
        let mut a: i32;
        let cnt: i32;

        let mut bv: i32;

        let mut res: [i32; 6] = [0; 6];
        let gcnt: i32 = position as i32;
        let out_s: i32 = ppm_sext8(out_byte);
        let ring_delta: i32 = out_s - s.cand_cur;
        let base_val: i32 = ppm_sext8((s.cand_score[3] - out_s) as u8) * 16_i32;
        s.mm_acc[0][0] += mm6_fold_distance_12bit(base_val);
        s.mm_acc[0][1] += mm6_fold_distance_12bit(base_val - s.mm_hist[0][0]);
        s.mm_acc[0][2] += mm6_fold_distance_12bit(base_val + s.mm_hist[0][0]);
        s.mm_acc[0][3] += mm6_fold_distance_12bit(base_val - s.mm_hist[0][1]);
        s.mm_acc[0][4] += mm6_fold_distance_12bit(base_val + s.mm_hist[0][1]);
        s.mm_acc[0][5] += mm6_fold_distance_12bit(base_val - s.mm_hist[0][2]);
        s.mm_acc[0][6] += mm6_fold_distance_12bit(base_val + s.mm_hist[0][2]);
        s.mm_acc[0][7] += mm6_fold_distance_12bit(base_val - s.mm_hist[0][3]);
        s.mm_acc[0][8] += mm6_fold_distance_12bit(base_val + s.mm_hist[0][3]);
        s.mm_acc[0][9] += mm6_fold_distance_12bit(base_val - s.mm_hist[0][4]);
        s.mm_acc[0][10] += mm6_fold_distance_12bit(base_val + s.mm_hist[0][4]);
        s.mm_counter[0] = s.mm_counter[0].wrapping_add(1);
        s.mm_delta[0] = ppm_sext8((out_s - s.mm_last[0]) as u8);
        s.mm_last[0] = out_s;
        if s.mm_counter[0] & 0xf_u32 == 0_u32 {
            min_v = s.mm_acc[0][0];
            k = 0_i32;
            s.mm_acc[0][0] = 0_i32;
            i = 1_i32;
            while i <= 10_i32 {
                v = s.mm_acc[0][i as usize];
                if min_v > v {
                    min_v = v;
                    k = i;
                }
                s.mm_acc[0][i as usize] = 0_i32;
                i += 1;
            }
            k -= 1;
            match k {
                0 => {
                    if s.mm_coef[0][0] > -0x20_i32 {
                        s.mm_coef[0][0] -= 1;
                    }
                }
                1 => {
                    if s.mm_coef[0][0] < 0x20_i32 {
                        s.mm_coef[0][0] += 1;
                    }
                }
                2 => {
                    if s.mm_coef[0][1] > -0x20_i32 {
                        s.mm_coef[0][1] -= 1;
                    }
                }
                3 => {
                    if s.mm_coef[0][1] < 0x20_i32 {
                        s.mm_coef[0][1] += 1;
                    }
                }
                4 => {
                    if s.mm_coef[0][2] > -0x20_i32 {
                        s.mm_coef[0][2] -= 1;
                    }
                }
                5 => {
                    if s.mm_coef[0][2] < 0x20_i32 {
                        s.mm_coef[0][2] += 1;
                    }
                }
                6 => {
                    if s.mm_coef[0][3] > -0x20_i32 {
                        s.mm_coef[0][3] -= 1;
                    }
                }
                7 => {
                    if s.mm_coef[0][3] < 0x20_i32 {
                        s.mm_coef[0][3] += 1;
                    }
                }
                8 => {
                    if s.mm_coef[0][3] > -0x20_i32 {
                        s.mm_coef[0][4] -= 1;
                    }
                }
                9 if s.mm_coef[0][3] < 0x20_i32 => {
                    s.mm_coef[0][4] += 1;
                }
                _ => {}
            }
        }
        s.delta_ring[(gcnt & 0x7f_i32) as usize] = ring_delta;
        if AlzCandMask[s.cand_best0 as usize] & gcnt == 0_i32 {
            s.cand_best1 = 2_i32;
            s.cand_best2 = 2_i32;
            edi_min = 0xffff_i32;
            cnt = gcnt;
            a = 2_i32;
            while a <= 123_i32 {
                d1 = (s.delta_ring[((cnt - 1_i32) & 0x7f_i32) as usize]
                    - s.delta_ring[((cnt - 1_i32 - a) & 0x7f_i32) as usize])
                    & 0xfff_i32;
                d2 = (s.delta_ring[(cnt & 0x7f_i32) as usize]
                    - s.delta_ring[((cnt - a) & 0x7f_i32) as usize])
                    & 0xfff_i32;
                d3 = (s.delta_ring[((cnt - 2_i32) & 0x7f_i32) as usize]
                    - s.delta_ring[((cnt - 2_i32 - a) & 0x7f_i32) as usize])
                    & 0xfff_i32;
                sum = mm6_fold_distance_12bit(d1)
                    + mm6_fold_distance_12bit(d2)
                    + mm6_fold_distance_12bit(d3);
                s.cand_acc[a as usize] = ((s.cand_acc[a as usize] * 13_i32) >> 4_i32) + sum;
                if s.cand_acc[a as usize] < s.cand_acc[s.cand_best1 as usize] {
                    s.cand_best1 = a;
                }
                if sum < edi_min {
                    edi_min = sum;
                    s.cand_best2 = a;
                }
                a += 1;
            }
        }
        res[0] = out_s - s.cand_score[0];
        res[1] = out_s - s.cand_score[1];
        res[2] = out_s - s.cand_score[2];
        res[3] = out_s - s.cand_score[3];
        res[4] = ring_delta - s.cand_score[4];
        res[5] = ring_delta - s.cand_score[5];
        s.cand_best0 = 0_i32;
        let ring_pos: i32 = gcnt & 0xff_i32;
        k = 0_i32;
        while k <= 5_i32 {
            s.res_bank[k as usize][256] -= s.res_bank[k as usize][ring_pos as usize];
            bv = PPMS_CandBucket9[(res[k as usize] & 0x1ff_i32) as usize];
            s.res_bank[k as usize][ring_pos as usize] = bv;
            s.res_bank[k as usize][256] += bv;
            if s.res_bank[k as usize][256] < s.res_bank[s.cand_best0 as usize][256] {
                s.cand_best0 = k;
            }
            k += 1;
        }
        s.cand_prev = s.cand_cur;
        s.cand_cur = out_s;
        s.slot_hash[0] = (s.slot_hash[0] << 8_i32).wrapping_add(delta_byte as u32);
        s.slot_hash74[0] =
            (s.slot_hash74[0] << 8_i32).wrapping_add(AlzCandByteA[delta_byte as usize] as u32);
        s.slot_hash78[0] =
            (s.slot_hash78[0] << 8_i32).wrapping_add(AlzCandByteB[delta_byte as usize] as u32);
    }
}
pub fn ppm_mm6_predict(s: &mut Multimedia6, position: u32, base_byte: &mut u8, context: &mut u32) {
    {
        let mut base: i32;

        let mut score: i32;
        let mut sb: u8;
        s.cand_score[0] = 0_i32;
        s.cand_score[1] = s.cand_cur;
        s.cand_score[2] = s.cand_cur + s.cand_cur - s.cand_prev;
        let ring_idx1: i32 = (position as i32 - s.cand_best1) & 0x7f_i32;
        let ring_v: i32 = s.delta_ring[ring_idx1 as usize];
        let old_h1: i32 = s.mm_hist[0][1];
        let old_h2: i32 = s.mm_hist[0][2];
        let new_h1: i32 = s.mm_delta[0] - s.mm_hist[0][0];
        s.mm_hist[0][4] = ring_v;
        s.mm_hist[0][3] = old_h2;
        s.mm_hist[0][2] = old_h1;
        s.mm_hist[0][1] = new_h1;
        s.mm_hist[0][0] = s.mm_delta[0];
        score = s.mm_last[0] * 16_i32
            + s.mm_coef[0][0] * s.mm_delta[0]
            + s.mm_coef[0][1] * new_h1
            + s.mm_coef[0][2] * old_h1
            + s.mm_coef[0][3] * old_h2
            + s.mm_coef[0][4] * ring_v;
        score /= 16_i32;
        s.cand_score[3] = score;
        s.cand_score[4] = ring_v;
        let ring_idx2: i32 = (position as i32 - s.cand_best2) & 0x7f_i32;
        s.cand_score[5] = s.delta_ring[ring_idx2 as usize];
        sb = s.cand_score[s.cand_best0 as usize] as u8;
        if s.cand_best0 >= 4_i32 {
            sb = (sb as i32 + s.cand_cur as u8 as i32) as u8;
        }
        *base_byte = sb;
        base = 0x2ed_i32;
        if s.slot_hash[0] == 0_u32 {
            base += 1;
        } else if s.slot_hash74[0] == 0_u32 {
            base += 2_i32;
        } else if s.slot_hash78[0] == 0_u32 {
            base += 3_i32;
        }
        *context = base as u32;
    }
}
fn mm7_distance(v: i32) -> u32 {
    {
        let mut r: u32 = (v & 0xfff_i32) as u32;
        if r > 0x800_u32 {
            r = 0x1000_u32.wrapping_sub(r);
        }
        r
    }
}
pub fn ppm_mm7_reset(s: &mut Multimedia7, cls: u8) {
    {
        let mut sl: i32;
        *s = Default::default();
        s.sample_class = cls;
        sl = 0_i32;
        while sl <= 3_i32 {
            s.hash[sl as usize] = 0xffffffff_u32;
            s.hash74[sl as usize] = 0xffffffff_u32;
            s.hash78[sl as usize] = 0xffffffff_u32;
            sl += 1;
        }
    }
}
pub fn ppm_mm7_update(s: &mut Multimedia7, slot: u32, out_byte: u8, delta_byte: u8, neg: u8) {
    {
        let mut i: i32;
        let mut k: i32;
        let c: i32;
        let mut bound: i32;

        let mut h: i32;
        let mut min_v: u32;
        let sl: i32 = (slot & 3_u32) as i32;
        s.direction[sl as usize] = neg;
        let out_s: i32 = if s.sample_class as i32 == 7_i32 {
            out_byte as i32 - 0x80_i32
        } else {
            ppm_sext8(out_byte)
        };
        let base_val: i32 = ppm_sext8((s.prev_score - out_s) as u8) * 16_i32;
        s.acc[sl as usize][0] = s.acc[sl as usize][0].wrapping_add(mm7_distance(base_val));
        i = 0_i32;
        while i <= 4_i32 {
            h = if i == 4_i32 {
                s.global_delta
            } else {
                s.hist[sl as usize][i as usize]
            };
            s.acc[sl as usize][(i * 2_i32 + 1_i32) as usize] = s.acc[sl as usize]
                [(i * 2_i32 + 1_i32) as usize]
                .wrapping_add(mm7_distance(base_val - h));
            s.acc[sl as usize][(i * 2_i32 + 2_i32) as usize] = s.acc[sl as usize]
                [(i * 2_i32 + 2_i32) as usize]
                .wrapping_add(mm7_distance(base_val + h));
            i += 1;
        }
        s.cost[sl as usize] =
            s.cost[sl as usize].wrapping_add(PPMS_MMCost[(s.prev_score - out_s) as u8 as usize]);
        s.last_cost[sl as usize] = s.last_cost[sl as usize]
            .wrapping_add(PPMS_MMCost[(s.last[sl as usize] - out_s) as u8 as usize]);
        s.delta[sl as usize] = ppm_sext8((out_s - s.last[sl as usize]) as u8);
        s.global_delta = s.delta[sl as usize];
        s.counter[sl as usize] = s.counter[sl as usize].wrapping_add(1);
        s.last[sl as usize] = out_s;
        if s.counter[sl as usize] & 0xf_u32 == 0_u32 {
            min_v = s.acc[sl as usize][0];
            k = 0_i32;
            s.acc[sl as usize][0] = 0_u32;
            i = 1_i32;
            while i <= 10_i32 {
                if min_v > s.acc[sl as usize][i as usize] {
                    min_v = s.acc[sl as usize][i as usize];
                    k = i;
                }
                s.acc[sl as usize][i as usize] = 0_u32;
                i += 1;
            }
            if k != 0_i32 {
                c = (k - 1_i32) / 2_i32;
                bound = c;
                if c == 4_i32 {
                    bound = 3_i32;
                }
                if k & 1_i32 != 0 {
                    if s.coef[sl as usize][bound as usize] > -0x20_i32 {
                        s.coef[sl as usize][c as usize] -= 1;
                    }
                } else if s.coef[sl as usize][bound as usize] < 0x20_i32 {
                    s.coef[sl as usize][c as usize] += 1;
                }
            }
            if s.counter[sl as usize] & 0xff_u32 == 0_u32 {
                s.cost[sl as usize] = s.cost[sl as usize].wrapping_sub(s.prior_cost[sl as usize]);
                s.prior_cost[sl as usize] = s.cost[sl as usize];
                s.last_cost[sl as usize] =
                    s.last_cost[sl as usize].wrapping_sub(s.prior_last_cost[sl as usize]);
                s.prior_last_cost[sl as usize] = s.last_cost[sl as usize];
            }
        }
        if s.sample_class as i32 == 9_i32 {
            s.global_delta = s.delayed_delta;
            s.delayed_delta = s.delta[sl as usize];
        }
        s.hash[sl as usize] = (s.hash[sl as usize] << 8_i32).wrapping_add(delta_byte as u32);
        if s.sample_class as i32 == 7_i32 {
            s.hash74[sl as usize] = (s.hash74[sl as usize] << 8_i32)
                .wrapping_add(PPMS_S7BankC[delta_byte as usize] as u32);
            s.hash78[sl as usize] = (s.hash78[sl as usize] << 8_i32)
                .wrapping_add(PPMS_S7BankD[delta_byte as usize] as u32);
        }
    }
}
pub fn ppm_mm7_predict(
    s: &mut Multimedia7,
    slot: u32,
    base_byte: &mut u8,
    neg: &mut u8,
    context: &mut u32,
) {
    {
        let sl: i32 = (slot & 3_u32) as i32;
        let h1: i32 = s.hist[sl as usize][1];
        let h2: i32 = s.hist[sl as usize][2];
        let new_h1: i32 = s.delta[sl as usize] - s.hist[sl as usize][0];
        let score: i32 = s.last[sl as usize] * 16_i32
            + s.coef[sl as usize][0] * s.delta[sl as usize]
            + s.coef[sl as usize][1] * new_h1
            + s.coef[sl as usize][2] * h1
            + s.coef[sl as usize][3] * h2
            + s.coef[sl as usize][4] * s.global_delta;
        s.hist[sl as usize][3] = h2;
        s.hist[sl as usize][2] = h1;
        s.hist[sl as usize][1] = new_h1;
        s.hist[sl as usize][0] = s.delta[sl as usize];
        s.prev_score = score / 16_i32;
        if s.cost[sl as usize] > s.last_cost[sl as usize] {
            *base_byte = s.last[sl as usize] as u8;
        } else {
            *base_byte = s.prev_score as u8;
        }
        if s.sample_class as i32 == 7_i32 {
            *base_byte = (*base_byte as i32 + 0x80_i32) as u8;
            *context = 0x2f1_u32.wrapping_add(sl as u32);
            if s.hash[sl as usize] == 0_u32 {
                *context = (*context).wrapping_add(2_u32);
            } else if s.hash74[sl as usize] == 0_u32 {
                *context = (*context).wrapping_add(4_u32);
            } else if s.hash78[sl as usize] == 0_u32 {
                *context = (*context).wrapping_add(6_u32);
            }
        } else if s.sample_class as i32 == 8_i32 {
            *context = 0x2f9_u32.wrapping_add(sl as u32);
            if s.hash[sl as usize] == 0_u32 {
                *context = 0x2fb_u32;
            }
        } else {
            *context = 0x2fc_u32.wrapping_add(sl as u32);
            if s.hash[sl as usize] == 0_u32 {
                *context = 0x300_u32;
            }
        }
        *neg = s.direction[sl as usize];
    }
}
