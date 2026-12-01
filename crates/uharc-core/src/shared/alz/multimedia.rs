//! Multimedia prediction updates, shared by the owned encoder and decoder.
//! History is fixed-size and belongs to the current stream.
use super::tables::{
    CANDIDATE_BUCKET as AlzCandBucket9, MULTIMEDIA_BANK_C as AlzS7BankC,
    MULTIMEDIA_BANK_D as AlzS7BankD, MULTIMEDIA_COST as AlzMMCost, SELECTOR_BUCKET as AlzSelTab2,
};
use super::{state::AlzState, transitions::*};
fn mm_fold_distance_12bit(v: i32) -> i32 {
    let i: i32 = v & 0xfff;
    if i <= 0x800 { i } else { 0x1000 - i }
}
fn alz_sext8(b: u8) -> i32 {
    if b as i32 & 0x80 != 0 {
        b as i32 - 256
    } else {
        b as i32
    }
}
fn mm_slot_update(st: &mut AlzState, s: i32, out_byte: u8, delta_byte: u8) {
    let mut min_v: i32;
    let mut v: i32;
    let mut i: i32;
    let mut k: i32;
    st.slot_dir[s as usize] = st.side_dir;
    let out_s: i32 = alz_sext8(out_byte);
    let base_val: i32 = alz_sext8((st.mm_prev_score - out_s) as u8) * 16;
    st.mm_acc[s as usize][0usize] += mm_fold_distance_12bit(base_val);
    st.mm_acc[s as usize][1usize] +=
        mm_fold_distance_12bit(base_val - st.mm_hist[s as usize][0usize]);
    st.mm_acc[s as usize][2usize] +=
        mm_fold_distance_12bit(base_val + st.mm_hist[s as usize][0usize]);
    st.mm_acc[s as usize][3usize] +=
        mm_fold_distance_12bit(base_val - st.mm_hist[s as usize][1usize]);
    st.mm_acc[s as usize][4usize] +=
        mm_fold_distance_12bit(base_val + st.mm_hist[s as usize][1usize]);
    st.mm_acc[s as usize][5usize] +=
        mm_fold_distance_12bit(base_val - st.mm_hist[s as usize][2usize]);
    st.mm_acc[s as usize][6usize] +=
        mm_fold_distance_12bit(base_val + st.mm_hist[s as usize][2usize]);
    st.mm_acc[s as usize][7usize] +=
        mm_fold_distance_12bit(base_val - st.mm_hist[s as usize][3usize]);
    st.mm_acc[s as usize][8usize] +=
        mm_fold_distance_12bit(base_val + st.mm_hist[s as usize][3usize]);
    st.mm_acc[s as usize][9usize] += mm_fold_distance_12bit(base_val - st.mm_global);
    st.mm_acc[s as usize][10usize] += mm_fold_distance_12bit(base_val + st.mm_global);
    st.mm_cost5c[s as usize] += AlzMMCost[(st.mm_prev_score - out_s) as u8 as usize] as i32;
    st.mm_cost60[s as usize] += AlzMMCost[(st.mm_last[s as usize] - out_s) as u8 as usize] as i32;
    st.mm_delta[s as usize] = alz_sext8((out_s - st.mm_last[s as usize]) as u8);
    st.mm_global = st.mm_delta[s as usize];
    st.mm_counter[s as usize] = st.mm_counter[s as usize].wrapping_add(1);
    st.mm_last[s as usize] = out_s;
    if st.mm_counter[s as usize] & 0xf_u32 == 0_u32 {
        min_v = st.mm_acc[s as usize][0usize];
        k = 0;
        st.mm_acc[s as usize][0usize] = 0_i32;
        i = 1;
        while i <= 10 {
            v = st.mm_acc[s as usize][i as usize];
            if min_v > v {
                min_v = v;
                k = i;
            }
            st.mm_acc[s as usize][i as usize] = 0_i32;
            i += 1;
        }
        k -= 1;
        match k {
            0 => {
                if st.mm_coef[s as usize][0usize] > -0x20 {
                    st.mm_coef[s as usize][0usize] -= 1;
                }
            }
            1 => {
                if st.mm_coef[s as usize][0usize] < 0x20 {
                    st.mm_coef[s as usize][0usize] += 1;
                }
            }
            2 => {
                if st.mm_coef[s as usize][1usize] > -0x20 {
                    st.mm_coef[s as usize][1usize] -= 1;
                }
            }
            3 => {
                if st.mm_coef[s as usize][1usize] < 0x20 {
                    st.mm_coef[s as usize][1usize] += 1;
                }
            }
            4 => {
                if st.mm_coef[s as usize][2usize] > -0x20 {
                    st.mm_coef[s as usize][2usize] -= 1;
                }
            }
            5 => {
                if st.mm_coef[s as usize][2usize] < 0x20 {
                    st.mm_coef[s as usize][2usize] += 1;
                }
            }
            6 => {
                if st.mm_coef[s as usize][3usize] > -0x20 {
                    st.mm_coef[s as usize][3usize] -= 1;
                }
            }
            7 => {
                if st.mm_coef[s as usize][3usize] < 0x20 {
                    st.mm_coef[s as usize][3usize] += 1;
                }
            }
            8 => {
                if st.mm_coef[s as usize][3usize] > -0x20 {
                    st.mm_coef[s as usize][4usize] -= 1;
                }
            }
            9 if st.mm_coef[s as usize][3usize] < 0x20 => {
                st.mm_coef[s as usize][4usize] += 1;
            }
            _ => {}
        }
        if st.mm_counter[s as usize] & 0xff_u32 == 0_u32 {
            st.mm_cost5c[s as usize] -= st.mm_cost64[s as usize];
            st.mm_cost64[s as usize] = st.mm_cost5c[s as usize];
            st.mm_cost60[s as usize] -= st.mm_cost68[s as usize];
            st.mm_cost68[s as usize] = st.mm_cost60[s as usize];
        }
    }
    if st.escape_selector as i32 == 9 {
        i = st.mm_global;
        st.mm_global = st.mm_global2;
        st.mm_global2 = i;
    }
    st.slot_hash[s as usize] = (st.slot_hash[s as usize] << 8).wrapping_add(delta_byte as u32);
    if st.escape_selector as i32 == 7 {
        st.slot_hash74[s as usize] =
            (st.slot_hash74[s as usize] << 8).wrapping_add(AlzS7BankC[delta_byte as usize] as u32);
        st.slot_hash78[s as usize] =
            (st.slot_hash78[s as usize] << 8).wrapping_add(AlzS7BankD[delta_byte as usize] as u32);
    }
}
fn mm_score(st: &mut AlzState, s: i32) {
    let mut score: i32;
    let h1_old: i32 = st.mm_hist[s as usize][1usize];
    let h2_old: i32 = st.mm_hist[s as usize][2usize];
    let new_h1: i32 = st.mm_delta[s as usize] - st.mm_hist[s as usize][0usize];
    score = st.mm_last[s as usize] * 16
        + st.mm_coef[s as usize][0usize] * st.mm_delta[s as usize]
        + st.mm_coef[s as usize][1usize] * new_h1
        + st.mm_coef[s as usize][2usize] * h1_old
        + st.mm_coef[s as usize][3usize] * h2_old
        + st.mm_coef[s as usize][4usize] * st.mm_global;
    st.mm_hist[s as usize][3usize] = h2_old;
    st.mm_hist[s as usize][2usize] = h1_old;
    st.mm_hist[s as usize][1usize] = new_h1;
    st.mm_hist[s as usize][0usize] = st.mm_delta[s as usize];
    score /= 16;
    st.mm_prev_score = score;
    if st.mm_cost5c[s as usize] > st.mm_cost60[s as usize] {
        st.side_bias = st.mm_last[s as usize] as u8;
    } else {
        st.side_bias = score as u8;
    };
}
fn mm_slot_update6(st: &mut AlzState, out_byte: u8, delta_byte: u8) {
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
    let gcnt: i32 = st.output_pos as i32 - 1;
    let out_s: i32 = alz_sext8(out_byte);
    let ring_delta: i32 = out_s - st.cand_cur;
    let base_val: i32 = alz_sext8((st.cand_score[3usize] - out_s) as u8) * 16;
    st.mm_acc[0usize][0usize] += mm_fold_distance_12bit(base_val);
    st.mm_acc[0usize][1usize] += mm_fold_distance_12bit(base_val - st.mm_hist[0usize][0usize]);
    st.mm_acc[0usize][2usize] += mm_fold_distance_12bit(base_val + st.mm_hist[0usize][0usize]);
    st.mm_acc[0usize][3usize] += mm_fold_distance_12bit(base_val - st.mm_hist[0usize][1usize]);
    st.mm_acc[0usize][4usize] += mm_fold_distance_12bit(base_val + st.mm_hist[0usize][1usize]);
    st.mm_acc[0usize][5usize] += mm_fold_distance_12bit(base_val - st.mm_hist[0usize][2usize]);
    st.mm_acc[0usize][6usize] += mm_fold_distance_12bit(base_val + st.mm_hist[0usize][2usize]);
    st.mm_acc[0usize][7usize] += mm_fold_distance_12bit(base_val - st.mm_hist[0usize][3usize]);
    st.mm_acc[0usize][8usize] += mm_fold_distance_12bit(base_val + st.mm_hist[0usize][3usize]);
    st.mm_acc[0usize][9usize] += mm_fold_distance_12bit(base_val - st.mm_hist[0usize][4usize]);
    st.mm_acc[0usize][10usize] += mm_fold_distance_12bit(base_val + st.mm_hist[0usize][4usize]);
    st.mm_counter[0usize] = st.mm_counter[0usize].wrapping_add(1);
    st.mm_delta[0usize] = alz_sext8((out_s - st.mm_last[0usize]) as u8);
    st.mm_last[0usize] = out_s;
    if st.mm_counter[0usize] & 0xf_u32 == 0_u32 {
        min_v = st.mm_acc[0usize][0usize];
        k = 0;
        st.mm_acc[0usize][0usize] = 0_i32;
        i = 1;
        while i <= 10 {
            v = st.mm_acc[0usize][i as usize];
            if min_v > v {
                min_v = v;
                k = i;
            }
            st.mm_acc[0usize][i as usize] = 0_i32;
            i += 1;
        }
        k -= 1;
        match k {
            0 => {
                if st.mm_coef[0usize][0usize] > -0x20 {
                    st.mm_coef[0usize][0usize] -= 1;
                }
            }
            1 => {
                if st.mm_coef[0usize][0usize] < 0x20 {
                    st.mm_coef[0usize][0usize] += 1;
                }
            }
            2 => {
                if st.mm_coef[0usize][1usize] > -0x20 {
                    st.mm_coef[0usize][1usize] -= 1;
                }
            }
            3 => {
                if st.mm_coef[0usize][1usize] < 0x20 {
                    st.mm_coef[0usize][1usize] += 1;
                }
            }
            4 => {
                if st.mm_coef[0usize][2usize] > -0x20 {
                    st.mm_coef[0usize][2usize] -= 1;
                }
            }
            5 => {
                if st.mm_coef[0usize][2usize] < 0x20 {
                    st.mm_coef[0usize][2usize] += 1;
                }
            }
            6 => {
                if st.mm_coef[0usize][3usize] > -0x20 {
                    st.mm_coef[0usize][3usize] -= 1;
                }
            }
            7 => {
                if st.mm_coef[0usize][3usize] < 0x20 {
                    st.mm_coef[0usize][3usize] += 1;
                }
            }
            8 => {
                if st.mm_coef[0usize][3usize] > -0x20 {
                    st.mm_coef[0usize][4usize] -= 1;
                }
            }
            9 if st.mm_coef[0usize][3usize] < 0x20 => {
                st.mm_coef[0usize][4usize] += 1;
            }
            _ => {}
        }
    }
    st.delta_ring[(gcnt & 0x7f) as usize] = ring_delta;
    if AlzCandMask[st.cand_best0 as usize] & gcnt == 0 {
        st.cand_best1 = 2_i32;
        st.cand_best2 = 2_i32;
        edi_min = 0xffff_i32;
        cnt = gcnt;
        a = 2;
        while a <= 123 {
            d1 = (st.delta_ring[((cnt - 1) & 0x7f) as usize]
                - st.delta_ring[((cnt - 1 - a) & 0x7f) as usize])
                & 0xfff;
            d2 = (st.delta_ring[(cnt & 0x7f) as usize]
                - st.delta_ring[((cnt - a) & 0x7f) as usize])
                & 0xfff;
            d3 = (st.delta_ring[((cnt - 2) & 0x7f) as usize]
                - st.delta_ring[((cnt - 2 - a) & 0x7f) as usize])
                & 0xfff;
            sum = mm_fold_distance_12bit(d1)
                + mm_fold_distance_12bit(d2)
                + mm_fold_distance_12bit(d3);
            st.cand_acc[a as usize] = ((st.cand_acc[a as usize] * 13) >> 4) + sum;
            if st.cand_acc[a as usize] < st.cand_acc[st.cand_best1 as usize] {
                st.cand_best1 = a;
            }
            if sum < edi_min {
                edi_min = sum;
                st.cand_best2 = a;
            }
            a += 1;
        }
    }
    res[0usize] = out_s - st.cand_score[0usize];
    res[1usize] = out_s - st.cand_score[1usize];
    res[2usize] = out_s - st.cand_score[2usize];
    res[3usize] = out_s - st.cand_score[3usize];
    res[4usize] = ring_delta - st.cand_score[4usize];
    res[5usize] = ring_delta - st.cand_score[5usize];
    st.cand_best0 = 0_i32;
    let ring_pos: i32 = gcnt & 0xff;
    k = 0;
    while k <= 5 {
        st.res_bank[k as usize][256usize] -= st.res_bank[k as usize][ring_pos as usize];
        bv = AlzCandBucket9[(res[k as usize] & 0x1ff) as usize];
        st.res_bank[k as usize][ring_pos as usize] = bv;
        st.res_bank[k as usize][256usize] += bv;
        if st.res_bank[k as usize][256usize] < st.res_bank[st.cand_best0 as usize][256usize] {
            st.cand_best0 = k;
        }
        k += 1;
    }
    st.cand_prev = st.cand_cur;
    st.cand_cur = out_s;
    st.slot_hash[0usize] = (st.slot_hash[0usize] << 8).wrapping_add(delta_byte as u32);
    st.slot_hash74[0usize] =
        (st.slot_hash74[0usize] << 8).wrapping_add(AlzCandByteA[delta_byte as usize] as u32);
    st.slot_hash78[0usize] =
        (st.slot_hash78[0usize] << 8).wrapping_add(AlzCandByteB[delta_byte as usize] as u32);
}
fn mm_score6(st: &mut AlzState, sel: i32) {
    let mut base: i32;

    let mut score: i32;
    let mut sb: u8;
    st.cand_score[0usize] = 0_i32;
    st.cand_score[1usize] = st.cand_cur;
    st.cand_score[2usize] = st.cand_cur + st.cand_cur - st.cand_prev;
    let ring_idx1 = (st.output_pos as i32 - st.cand_best1) & 0x7f;
    let ring_v: i32 = st.delta_ring[ring_idx1 as usize];
    let old_h1: i32 = st.mm_hist[0usize][1usize];
    let old_h2: i32 = st.mm_hist[0usize][2usize];
    let new_h1: i32 = st.mm_delta[0usize] - st.mm_hist[0usize][0usize];
    st.mm_hist[0usize][4usize] = ring_v;
    st.mm_hist[0usize][3usize] = old_h2;
    st.mm_hist[0usize][2usize] = old_h1;
    st.mm_hist[0usize][1usize] = new_h1;
    st.mm_hist[0usize][0usize] = st.mm_delta[0usize];
    score = st.mm_last[0usize] * 16
        + st.mm_coef[0usize][0usize] * st.mm_delta[0usize]
        + st.mm_coef[0usize][1usize] * new_h1
        + st.mm_coef[0usize][2usize] * old_h1
        + st.mm_coef[0usize][3usize] * old_h2
        + st.mm_coef[0usize][4usize] * ring_v;
    score /= 16;
    st.cand_score[3usize] = score;
    st.cand_score[4usize] = ring_v;
    let ring_idx2 = (st.output_pos as i32 - st.cand_best2) & 0x7f;
    st.cand_score[5usize] = st.delta_ring[ring_idx2 as usize];
    sb = st.cand_score[st.cand_best0 as usize] as u8;
    if st.cand_best0 >= 4 {
        sb = (sb as i32 + st.cand_cur as u8 as i32) as u8;
    }
    st.side_bias = sb;
    if sel == 5 {
        st.side_bias = (st.side_bias as i32 + 0x80) as u8;
        base = 0x3e1;
    } else {
        base = 0x3e5;
    }
    if st.slot_hash[0usize] == 0_u32 {
        base += 1;
    } else if st.slot_hash74[0usize] == 0_u32 {
        base += 2;
    } else if st.slot_hash78[0usize] == 0_u32 {
        base += 3;
    }
    st.side_secondary = base as u32;
}
pub(super) fn post_update(st: &mut AlzState, output_byte: u8) {
    let mut delta: u8;
    let old_edi: i32;
    let new_edi: i32;
    let mut base7: i32;
    let old_smc: i32;
    let base_idx: i32;
    let ref_b: i32;
    let mut idx_b: i32;
    let stat_idx: i32;
    let pred: i32;
    let confident: i32;
    let active: i32;
    delta = (output_byte as i32 - st.side_bias as i32) as u8;
    if st.side_dir as i32 != 0 {
        delta = -(delta as i32) as u8;
    }
    if delta as i32 >= 0x80 {
        st.side_dir = (if st.side_dir as i32 != 0 { 0 } else { 1 }) as u8;
    }
    if st.escape_selector as i32 >= 1
        && st.escape_selector as i32 <= 4
        && st.escape_selector as i32 != 3
    {
        match st.escape_selector as i32 {
            1 => {
                st.side_secondary = (0x301
                    + ((AlzSelTab16
                        [(st.side_secondary.wrapping_sub(0x301_u32) as i32 & 0xf) as usize]
                        as i32)
                        << 4)
                    + AlzSelTab2[delta as usize] as i32) as u32;
            }
            2 => {
                st.side_secondary = (0x321
                    + ((st.side_mod_count as i32) << 4)
                    + AlzSelTab2[delta as usize] as i32) as u32;
            }
            4 => {
                st.side_secondary = (0x3a1
                    + ((st.side_mod_count as i32) << 4)
                    + AlzSelTab2[delta as usize] as i32) as u32;
            }
            _ => {}
        }
        st.side_mod_count = if st.side_primary != 0 {
            st.output_pos.wrapping_rem(st.side_primary)
        } else {
            0_u32
        };
        st.side_bias = (st.rolling_history >> st.escape_literal_bias as i32) as u8;
        st.mm_out_count = st.mm_out_count.wrapping_add(1);
        return;
    }
    if st.escape_selector as i32 == 5 || st.escape_selector as i32 == 6 {
        if st.escape_selector as i32 == 5 {
            mm_slot_update6(st, (output_byte as i32 ^ 0x80) as u8, delta);
        } else {
            mm_slot_update6(st, output_byte, delta);
        }
        st.mm_out_count = st.mm_out_count.wrapping_add(1);
        st.side_mod_count = if st.side_primary != 0 {
            st.output_pos.wrapping_rem(st.side_primary)
        } else {
            0_u32
        };
        st.side_bias = (st.rolling_history >> st.escape_literal_bias as i32) as u8;
        mm_score6(st, st.escape_selector as i32);
        return;
    }
    if st.escape_selector as i32 == 7 {
        old_edi = st.side_mod_count as i32 & 0xf;
        mm_slot_update(st, old_edi, (output_byte as i32 ^ 0x80) as u8, delta);
        st.mm_out_count = st.mm_out_count.wrapping_add(1);
        new_edi = if st.side_primary != 0 {
            st.output_pos.wrapping_rem(st.side_primary) as i32
        } else {
            0
        };
        st.side_mod_count = new_edi as u32;
        mm_score(st, new_edi);
        st.side_bias = (st.side_bias as i32 + 0x80) as u8;
        base7 = 0x3e9 + new_edi;
        if st.slot_hash[(new_edi & 0xf) as usize] == 0_u32 {
            base7 += 2;
        } else if st.slot_hash74[(new_edi & 0xf) as usize] == 0_u32 {
            base7 += 4;
        } else if st.slot_hash78[(new_edi & 0xf) as usize] == 0_u32 {
            base7 += 6;
        }
        st.side_secondary = base7 as u32;
        st.side_dir = st.slot_dir[(new_edi & 0xf) as usize];
        return;
    }
    if st.escape_selector as i32 == 3 {
        old_smc = st.side_mod_count as i32;
        if st.s3_active as i32 != 0 {
            ref_b = st.rolling_history as i32 >> 24 & 0xff;
            idx_b = (output_byte as i32 - ref_b) & 0xff;
            st.side_dir = st.s3_dir_saved;
            if st.side_dir as i32 != 0 {
                idx_b = -idx_b & 0xff;
            }
            if idx_b >= 0x80 {
                st.side_dir = (if st.side_dir as i32 != 0 { 0 } else { 1 }) as u8;
            }
            base_idx = idx_b;
        } else {
            base_idx = delta as i32;
        }
        if output_byte as i32 == st.s3_pred_tab[st.s3_idx as usize] as i32 {
            st.s3_counter[st.s3_idx as usize] += 1;
        } else {
            st.s3_counter[st.s3_idx as usize] >>= 1;
        }
        st.side_secondary =
            (0x341 + (old_smc << 5) + AlzS3Tab[(base_idx & 0xff) as usize] as i32) as u32;
        st.mm_out_count = st.mm_out_count.wrapping_add(1);
        st.side_mod_count = if st.side_primary != 0 {
            st.output_pos.wrapping_rem(st.side_primary)
        } else {
            0_u32
        };
        st.side_bias = (st.rolling_history >> st.escape_literal_bias as i32) as u8;
        stat_idx = st.output_pos.wrapping_rem(6_u32) as i32;
        st.s3_idx = stat_idx as u8;
        confident = (st.s3_counter[stat_idx as usize] > 8) as i32;
        pred = (st.side_bias as i32 + (st.rolling_history as i32 & 0xff)
            - (st.rolling_history as i32 >> 24 & 0xff))
            & 0xff;
        st.s3_pred_tab[stat_idx as usize] = pred as u8;
        active = (confident != 0 && st.s3_streak < 5) as i32;
        st.s3_active = (if active != 0 { 1 } else { 0 }) as u8;
        if active != 0 {
            st.s3_dir_saved = st.side_dir;
            st.side_secondary = (0x351 + (old_smc << 5)) as u32;
            st.side_bias = st.s3_pred_tab[stat_idx as usize];
            st.side_dir = 0;
        }
        if confident != 0 {
            st.s3_streak += 1;
        } else {
            st.s3_streak = 0_i32;
        }
        return;
    }
    if (st.escape_selector as i32) < 8 {
        return;
    }
    old_edi = st.side_mod_count as i32 & 0xf;
    mm_slot_update(st, old_edi, output_byte, delta);
    st.mm_out_count = st.mm_out_count.wrapping_add(1);
    new_edi = if st.side_primary != 0 {
        st.output_pos.wrapping_rem(st.side_primary) as i32
    } else {
        0
    };
    st.side_mod_count = new_edi as u32;
    mm_score(st, new_edi);
    if st.escape_selector as i32 == 8 {
        if st.slot_hash[(new_edi & 0xf) as usize] != 0_u32 {
            st.side_secondary = AlzSelectorSecondaryBase[8usize].wrapping_add(new_edi as u32);
        } else {
            st.side_secondary = AlzSelectorSecondaryBase[8usize].wrapping_add(2_u32);
        }
    } else if st.slot_hash[(new_edi & 0xf) as usize] != 0_u32 {
        st.side_secondary =
            AlzSelectorSecondaryBase[st.escape_selector as usize].wrapping_add(new_edi as u32);
    } else {
        st.side_secondary =
            AlzSelectorSecondaryBase[st.escape_selector as usize].wrapping_add(4_u32);
    }
    st.side_dir = st.slot_dir[(new_edi & 0xf) as usize];
}

#[cfg(test)]
mod prediction_arithmetic_tests {
    use super::*;

    fn sample(i: usize) -> i32 {
        [-128, 127, -255, 255, -1, 0, 1, -17, 16, 31, -32][i % 11]
    }
    fn score(last: i32, delta: i32, old: [i32; 5], coef: [i32; 5], extra: i32) -> (i32, [i32; 4]) {
        let history = [delta, delta - old[0], old[1], old[2]];
        let terms = [history[0], history[1], history[2], history[3], extra];
        let wide = i64::from(last) * 16
            + terms
                .iter()
                .zip(coef)
                .map(|(&x, c)| i64::from(x) * i64::from(c))
                .sum::<i64>();
        (i32::try_from(wide / 16).unwrap(), history)
    }

    #[test]
    fn both_alz_predictors_preserve_complete_state_per_symbol() {
        let mut state = AlzState::new();
        state.mm_acc = [[17; 11]; 10];
        state.recent_distance = [123; 12];
        for step in 0..4096 {
            let slot = step % 4;
            state.mm_last[slot] = sample(step) as i8 as i32;
            state.mm_delta[slot] = sample(step * 7);
            state.mm_global = sample(step * 3);
            state.mm_coef[slot] = std::array::from_fn(|i| (step as i32 + i as i32 * 13) % 65 - 32);
            state.mm_cost5c[slot] = (step % 17) as i32;
            state.mm_cost60[slot] = (step % 19) as i32;
            let mut expected = state;
            let (predicted, history) = score(
                state.mm_last[slot],
                state.mm_delta[slot],
                state.mm_hist[slot],
                state.mm_coef[slot],
                state.mm_global,
            );
            expected.mm_hist[slot][..4].copy_from_slice(&history);
            expected.mm_prev_score = predicted;
            expected.side_bias = if state.mm_cost5c[slot] > state.mm_cost60[slot] {
                state.mm_last[slot]
            } else {
                predicted
            } as u8;
            mm_score(&mut state, slot as i32);
            assert_eq!(state, expected, "slot predictor step={step}");

            state.output_pos = step as u32 + 128;
            state.cand_best0 = (step % 6) as i32;
            state.cand_best1 = (step % 122 + 2) as i32;
            state.cand_best2 = ((step * 3) % 122 + 2) as i32;
            state.cand_cur = sample(step * 5) as i8 as i32;
            state.cand_prev = sample(step * 9) as i8 as i32;
            state.delta_ring[step % 128] = sample(step * 11 + 1);
            state.slot_hash[0] = if step % 4 == 0 { 0 } else { u32::MAX };
            state.slot_hash74[0] = if step % 4 == 1 { 0 } else { u32::MAX };
            state.slot_hash78[0] = if step % 4 == 2 { 0 } else { u32::MAX };
            let selector = if step % 2 == 0 { 5 } else { 6 };
            let mut expected = state;
            let ring =
                state.delta_ring[((state.output_pos as i32 - state.cand_best1) & 127) as usize];
            let (predicted, history) = score(
                state.mm_last[0],
                state.mm_delta[0],
                state.mm_hist[0],
                state.mm_coef[0],
                ring,
            );
            expected.mm_hist[0][..4].copy_from_slice(&history);
            expected.mm_hist[0][4] = ring;
            expected.cand_score = [
                0,
                state.cand_cur,
                2 * state.cand_cur - state.cand_prev,
                predicted,
                ring,
                state.delta_ring[((state.output_pos as i32 - state.cand_best2) & 127) as usize],
            ];
            let mut byte = expected.cand_score[state.cand_best0 as usize] as u8;
            if state.cand_best0 >= 4 {
                byte = byte.wrapping_add(state.cand_cur as u8);
            }
            if selector == 5 {
                byte = byte.wrapping_add(128);
            }
            expected.side_bias = byte;
            expected.side_secondary = if selector == 5 { 993 } else { 997 }
                + if state.slot_hash[0] == 0 {
                    1
                } else if state.slot_hash74[0] == 0 {
                    2
                } else if state.slot_hash78[0] == 0 {
                    3
                } else {
                    0
                };
            mm_score6(&mut state, selector);
            assert_eq!(state, expected, "six-way predictor step={step}");
        }
    }
}

#[cfg(test)]
mod error_accumulation_tests {
    use super::*;
    // The frozen scalar caller preserves the complete baseline transition. Its
    // fold oracle uses wide Euclidean distance independently of the packed candidate.
    fn oracle_fold(v: i32) -> i32 {
        let x = i64::from(v).rem_euclid(4096);
        x.min(4096 - x) as i32
    }
    fn scalar_mm_slot_update(st: &mut AlzState, s: i32, out_byte: u8, delta_byte: u8) {
        let mut min_v: i32;
        let mut v: i32;
        let mut i: i32;
        let mut k: i32;
        st.slot_dir[s as usize] = st.side_dir;
        let out_s: i32 = alz_sext8(out_byte);
        let base_val: i32 = alz_sext8((st.mm_prev_score - out_s) as u8) * 16;
        st.mm_acc[s as usize][0usize] += oracle_fold(base_val);
        st.mm_acc[s as usize][1usize] += oracle_fold(base_val - st.mm_hist[s as usize][0usize]);
        st.mm_acc[s as usize][2usize] += oracle_fold(base_val + st.mm_hist[s as usize][0usize]);
        st.mm_acc[s as usize][3usize] += oracle_fold(base_val - st.mm_hist[s as usize][1usize]);
        st.mm_acc[s as usize][4usize] += oracle_fold(base_val + st.mm_hist[s as usize][1usize]);
        st.mm_acc[s as usize][5usize] += oracle_fold(base_val - st.mm_hist[s as usize][2usize]);
        st.mm_acc[s as usize][6usize] += oracle_fold(base_val + st.mm_hist[s as usize][2usize]);
        st.mm_acc[s as usize][7usize] += oracle_fold(base_val - st.mm_hist[s as usize][3usize]);
        st.mm_acc[s as usize][8usize] += oracle_fold(base_val + st.mm_hist[s as usize][3usize]);
        st.mm_acc[s as usize][9usize] += oracle_fold(base_val - st.mm_global);
        st.mm_acc[s as usize][10usize] += oracle_fold(base_val + st.mm_global);
        st.mm_cost5c[s as usize] += AlzMMCost[(st.mm_prev_score - out_s) as u8 as usize] as i32;
        st.mm_cost60[s as usize] +=
            AlzMMCost[(st.mm_last[s as usize] - out_s) as u8 as usize] as i32;
        st.mm_delta[s as usize] = alz_sext8((out_s - st.mm_last[s as usize]) as u8);
        st.mm_global = st.mm_delta[s as usize];
        st.mm_counter[s as usize] = st.mm_counter[s as usize].wrapping_add(1);
        st.mm_last[s as usize] = out_s;
        if st.mm_counter[s as usize] & 0xf_u32 == 0_u32 {
            min_v = st.mm_acc[s as usize][0usize];
            k = 0;
            st.mm_acc[s as usize][0usize] = 0_i32;
            i = 1;
            while i <= 10 {
                v = st.mm_acc[s as usize][i as usize];
                if min_v > v {
                    min_v = v;
                    k = i;
                }
                st.mm_acc[s as usize][i as usize] = 0_i32;
                i += 1;
            }
            k -= 1;
            match k {
                0 => {
                    if st.mm_coef[s as usize][0usize] > -0x20 {
                        st.mm_coef[s as usize][0usize] -= 1;
                    }
                }
                1 => {
                    if st.mm_coef[s as usize][0usize] < 0x20 {
                        st.mm_coef[s as usize][0usize] += 1;
                    }
                }
                2 => {
                    if st.mm_coef[s as usize][1usize] > -0x20 {
                        st.mm_coef[s as usize][1usize] -= 1;
                    }
                }
                3 => {
                    if st.mm_coef[s as usize][1usize] < 0x20 {
                        st.mm_coef[s as usize][1usize] += 1;
                    }
                }
                4 => {
                    if st.mm_coef[s as usize][2usize] > -0x20 {
                        st.mm_coef[s as usize][2usize] -= 1;
                    }
                }
                5 => {
                    if st.mm_coef[s as usize][2usize] < 0x20 {
                        st.mm_coef[s as usize][2usize] += 1;
                    }
                }
                6 => {
                    if st.mm_coef[s as usize][3usize] > -0x20 {
                        st.mm_coef[s as usize][3usize] -= 1;
                    }
                }
                7 => {
                    if st.mm_coef[s as usize][3usize] < 0x20 {
                        st.mm_coef[s as usize][3usize] += 1;
                    }
                }
                8 => {
                    if st.mm_coef[s as usize][3usize] > -0x20 {
                        st.mm_coef[s as usize][4usize] -= 1;
                    }
                }
                9 if st.mm_coef[s as usize][3usize] < 0x20 => {
                    st.mm_coef[s as usize][4usize] += 1;
                }
                _ => {}
            }
            if st.mm_counter[s as usize] & 0xff_u32 == 0_u32 {
                st.mm_cost5c[s as usize] -= st.mm_cost64[s as usize];
                st.mm_cost64[s as usize] = st.mm_cost5c[s as usize];
                st.mm_cost60[s as usize] -= st.mm_cost68[s as usize];
                st.mm_cost68[s as usize] = st.mm_cost60[s as usize];
            }
        }
        if st.escape_selector as i32 == 9 {
            i = st.mm_global;
            st.mm_global = st.mm_global2;
            st.mm_global2 = i;
        }
        st.slot_hash[s as usize] = (st.slot_hash[s as usize] << 8).wrapping_add(delta_byte as u32);
        if st.escape_selector as i32 == 7 {
            st.slot_hash74[s as usize] = (st.slot_hash74[s as usize] << 8)
                .wrapping_add(AlzS7BankC[delta_byte as usize] as u32);
            st.slot_hash78[s as usize] = (st.slot_hash78[s as usize] << 8)
                .wrapping_add(AlzS7BankD[delta_byte as usize] as u32);
        }
    }
    fn scalar_mm_slot_update6(st: &mut AlzState, out_byte: u8, delta_byte: u8) {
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
        let gcnt: i32 = st.output_pos as i32 - 1;
        let out_s: i32 = alz_sext8(out_byte);
        let ring_delta: i32 = out_s - st.cand_cur;
        let base_val: i32 = alz_sext8((st.cand_score[3usize] - out_s) as u8) * 16;
        st.mm_acc[0usize][0usize] += oracle_fold(base_val);
        st.mm_acc[0usize][1usize] += oracle_fold(base_val - st.mm_hist[0usize][0usize]);
        st.mm_acc[0usize][2usize] += oracle_fold(base_val + st.mm_hist[0usize][0usize]);
        st.mm_acc[0usize][3usize] += oracle_fold(base_val - st.mm_hist[0usize][1usize]);
        st.mm_acc[0usize][4usize] += oracle_fold(base_val + st.mm_hist[0usize][1usize]);
        st.mm_acc[0usize][5usize] += oracle_fold(base_val - st.mm_hist[0usize][2usize]);
        st.mm_acc[0usize][6usize] += oracle_fold(base_val + st.mm_hist[0usize][2usize]);
        st.mm_acc[0usize][7usize] += oracle_fold(base_val - st.mm_hist[0usize][3usize]);
        st.mm_acc[0usize][8usize] += oracle_fold(base_val + st.mm_hist[0usize][3usize]);
        st.mm_acc[0usize][9usize] += oracle_fold(base_val - st.mm_hist[0usize][4usize]);
        st.mm_acc[0usize][10usize] += oracle_fold(base_val + st.mm_hist[0usize][4usize]);
        st.mm_counter[0usize] = st.mm_counter[0usize].wrapping_add(1);
        st.mm_delta[0usize] = alz_sext8((out_s - st.mm_last[0usize]) as u8);
        st.mm_last[0usize] = out_s;
        if st.mm_counter[0usize] & 0xf_u32 == 0_u32 {
            min_v = st.mm_acc[0usize][0usize];
            k = 0;
            st.mm_acc[0usize][0usize] = 0_i32;
            i = 1;
            while i <= 10 {
                v = st.mm_acc[0usize][i as usize];
                if min_v > v {
                    min_v = v;
                    k = i;
                }
                st.mm_acc[0usize][i as usize] = 0_i32;
                i += 1;
            }
            k -= 1;
            match k {
                0 => {
                    if st.mm_coef[0usize][0usize] > -0x20 {
                        st.mm_coef[0usize][0usize] -= 1;
                    }
                }
                1 => {
                    if st.mm_coef[0usize][0usize] < 0x20 {
                        st.mm_coef[0usize][0usize] += 1;
                    }
                }
                2 => {
                    if st.mm_coef[0usize][1usize] > -0x20 {
                        st.mm_coef[0usize][1usize] -= 1;
                    }
                }
                3 => {
                    if st.mm_coef[0usize][1usize] < 0x20 {
                        st.mm_coef[0usize][1usize] += 1;
                    }
                }
                4 => {
                    if st.mm_coef[0usize][2usize] > -0x20 {
                        st.mm_coef[0usize][2usize] -= 1;
                    }
                }
                5 => {
                    if st.mm_coef[0usize][2usize] < 0x20 {
                        st.mm_coef[0usize][2usize] += 1;
                    }
                }
                6 => {
                    if st.mm_coef[0usize][3usize] > -0x20 {
                        st.mm_coef[0usize][3usize] -= 1;
                    }
                }
                7 => {
                    if st.mm_coef[0usize][3usize] < 0x20 {
                        st.mm_coef[0usize][3usize] += 1;
                    }
                }
                8 => {
                    if st.mm_coef[0usize][3usize] > -0x20 {
                        st.mm_coef[0usize][4usize] -= 1;
                    }
                }
                9 if st.mm_coef[0usize][3usize] < 0x20 => {
                    st.mm_coef[0usize][4usize] += 1;
                }
                _ => {}
            }
        }
        st.delta_ring[(gcnt & 0x7f) as usize] = ring_delta;
        if AlzCandMask[st.cand_best0 as usize] & gcnt == 0 {
            st.cand_best1 = 2_i32;
            st.cand_best2 = 2_i32;
            edi_min = 0xffff_i32;
            cnt = gcnt;
            a = 2;
            while a <= 123 {
                d1 = (st.delta_ring[((cnt - 1) & 0x7f) as usize]
                    - st.delta_ring[((cnt - 1 - a) & 0x7f) as usize])
                    & 0xfff;
                d2 = (st.delta_ring[(cnt & 0x7f) as usize]
                    - st.delta_ring[((cnt - a) & 0x7f) as usize])
                    & 0xfff;
                d3 = (st.delta_ring[((cnt - 2) & 0x7f) as usize]
                    - st.delta_ring[((cnt - 2 - a) & 0x7f) as usize])
                    & 0xfff;
                sum = oracle_fold(d1) + oracle_fold(d2) + oracle_fold(d3);
                st.cand_acc[a as usize] = ((st.cand_acc[a as usize] * 13) >> 4) + sum;
                if st.cand_acc[a as usize] < st.cand_acc[st.cand_best1 as usize] {
                    st.cand_best1 = a;
                }
                if sum < edi_min {
                    edi_min = sum;
                    st.cand_best2 = a;
                }
                a += 1;
            }
        }
        res[0usize] = out_s - st.cand_score[0usize];
        res[1usize] = out_s - st.cand_score[1usize];
        res[2usize] = out_s - st.cand_score[2usize];
        res[3usize] = out_s - st.cand_score[3usize];
        res[4usize] = ring_delta - st.cand_score[4usize];
        res[5usize] = ring_delta - st.cand_score[5usize];
        st.cand_best0 = 0_i32;
        let ring_pos: i32 = gcnt & 0xff;
        k = 0;
        while k <= 5 {
            st.res_bank[k as usize][256usize] -= st.res_bank[k as usize][ring_pos as usize];
            bv = AlzCandBucket9[(res[k as usize] & 0x1ff) as usize];
            st.res_bank[k as usize][ring_pos as usize] = bv;
            st.res_bank[k as usize][256usize] += bv;
            if st.res_bank[k as usize][256usize] < st.res_bank[st.cand_best0 as usize][256usize] {
                st.cand_best0 = k;
            }
            k += 1;
        }
        st.cand_prev = st.cand_cur;
        st.cand_cur = out_s;
        st.slot_hash[0usize] = (st.slot_hash[0usize] << 8).wrapping_add(delta_byte as u32);
        st.slot_hash74[0usize] =
            (st.slot_hash74[0usize] << 8).wrapping_add(AlzCandByteA[delta_byte as usize] as u32);
        st.slot_hash78[0usize] =
            (st.slot_hash78[0usize] << 8).wrapping_add(AlzCandByteB[delta_byte as usize] as u32);
    }
    #[test]
    fn complete_alz_error_state_matches_scalar_across_adaptation() {
        let mut actual = AlzState::new();
        actual.mm_counter = [u32::MAX - 31; 10];
        actual.mm_coef = [[-32, 32, -1, 1, 0]; 10];
        let mut six = actual;
        for step in 0..4096_usize {
            let slot = step & 3;
            let byte = (step.wrapping_mul(197) ^ step.rotate_right(3)) as u8;
            actual.escape_selector = (7 + step % 3) as u8;
            actual.mm_prev_score = step.wrapping_mul(37) as u8 as i8 as i32;
            actual.mm_hist[slot] =
                std::array::from_fn(|i| byte.wrapping_add(i as u8 * 43) as i8 as i32);
            if step % 256 == 15 {
                actual.mm_hist[slot] = [0; 5];
                actual.mm_global = 0;
                actual.mm_acc[slot] = [17; 11];
            }
            let mut expected = actual;
            scalar_mm_slot_update(&mut expected, slot as i32, byte, byte.wrapping_add(31));
            mm_slot_update(&mut actual, slot as i32, byte, byte.wrapping_add(31));
            assert_eq!(actual, expected, "slot step={step}");
            six.output_pos = step as u32 + 1;
            six.mm_hist[0] = std::array::from_fn(|i| byte.wrapping_add(i as u8 * 43) as i8 as i32);
            six.cand_score =
                std::array::from_fn(|i| (byte.wrapping_add(i as u8 * 17) as i8) as i32);
            let mut expected = six;
            scalar_mm_slot_update6(&mut expected, byte, byte.wrapping_add(11));
            mm_slot_update6(&mut six, byte, byte.wrapping_add(11));
            assert_eq!(six, expected, "six step={step}");
        }
    }
}
