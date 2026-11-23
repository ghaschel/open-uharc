//! Allocation, initialization and block resets of the owned PPM model.
use super::{state::PpmModel, tables::*};
use crate::{error::CodecError, shared::lzp::reset_vec};
impl PpmModel {
    pub(crate) fn select_class(&mut self, class: u8) -> Result<(), CodecError> {
        if class > 9 {
            return Err(CodecError::InvalidData);
        }
        if class != self.flag3934 {
            self.flag3934 = class;
            self.cls_ctx = CLS_CTXBASE[class as usize];
            self.cls_stride = CLS_STRIDE[class as usize];
            self.cls_shift = CLS_SHIFT[class as usize];
            self.cls_flag31 = u8::from(class == 5 || class == 6);
            if class == 5 || class == 6 {
                super::mm::ppm_mm6_reset(&mut self.mm6);
            }
            if class >= 7 {
                super::mm::ppm_mm7_reset(&mut self.mm7, class);
            }
            self.cls_phase = 0;
            self.cls_neg = 0;
            self.cls_base = 0;
        }
        Ok(())
    }
    pub fn new() -> Self {
        Self::default()
    }
    pub fn prepare(&mut self, order: u8) -> Result<(), CodecError> {
        if !(24..=39).contains(&order) {
            return Err(CodecError::UnsupportedOrder(order));
        }
        self.reset_storage(order)?;
        let levels = std::mem::take(&mut self.byte_state.lvl);
        self.byte_state = super::state::ByteClassState {
            lvl: levels,
            ..Default::default()
        };
        self.byte_state.lvl.fill(0);
        self.ht1_pos.fill(u32::MAX);
        self.ht1_ctx.fill(u32::MAX);
        self.ht2_new.fill(u32::MAX);
        self.ht2_prev.fill(u32::MAX);
        self.novel.copy_from_slice(&PPMS_NOVEL);
        self.f154.copy_from_slice(&PPMS_F154);
        self.wtab.copy_from_slice(&PPMS_WTAB);
        self.rank_small_base = PPMS_RANKBASE_S;
        self.rank_large_base = PPMS_RANKBASE_L;
        self.order0_wt[..=0x300].fill(1);
        self.budget[..=0x300].fill(0x4000);
        self.ent_wt[0x209..=0x300].fill(1);
        self.tstep2[..=0x300].fill(32);
        self.tstep[..=0x300].fill(16);
        self.tstep2[0x2f9..=0x300].fill(10);
        self.tstep[0x2e9..=0x300].fill(8);
        self.tstep[0x200] = 6;
        self.pred_byte[..=0x300].fill(255);
        self.seed_probabilities();
        self.e0_blk_len = u32::MAX;
        self.d4 = u32::MAX;
        self.detr_thr1 = u32::MAX;
        self.dcg = 1;
        self.c4g = 1;
        self.a8g = 1;
        self.ring_off = [0, 65536, 131072, 196608];
        self.cls_ctx = 0x201;
        self.cls_stride = 1;
        Ok(())
    }
    pub(crate) fn seed_probabilities(&mut self) {
        for (row, &sse_seed) in PPMS_43E1F4.iter().enumerate() {
            let flag = (row & 4) as u32;
            let high = if row >= 16 { 8 } else { 0 };
            for (i, &seed) in PPMS_43E130.iter().enumerate() {
                let value = (seed + flag + high) << 7;
                self.r2_e[row * 16 + i] = value;
                self.rw_e[row * 16 + i] = value;
            }
            self.r2_esc[row] = 0x1000;
            self.sse2[row] = sse_seed << 7;
        }
        for row in 0..128 {
            let high = u32::from(row >= 16);
            let mid = if row >= 8 { 4 } else { 0 };
            let upper = if row >= 16 { 4 } else { 0 };
            let bank = if row >= 64 { 4 } else { 0 };
            for (i, &seed) in PPMS_43E170.iter().enumerate() {
                let at = row * 16 + i;
                if row < 16 {
                    self.r2_b[at] = (seed + mid) << 7;
                    self.rw_c[at] = (seed + mid) << 7;
                }
                if row < 32 {
                    self.rw_b[at] = (seed + upper) << 7;
                }
                self.sse_prob[at] = (seed + bank) << 7;
                self.r2_a[at] = (seed + high + bank) << 7;
                self.rw_a[at] = (seed + high + bank) << 7;
            }
        }
        for a in 0..8 {
            for b in 0..8 {
                let adjustment = if b > a {
                    PPMS_43E1B0[b - a]
                } else if a > b {
                    0u32.wrapping_sub(PPMS_43E1B0[a - b])
                } else {
                    0
                };
                self.esc_mass[(a << 8) + b * 32..(a << 8) + (b + 1) * 32]
                    .fill(0x1000u32.wrapping_add(adjustment));
            }
            for i in 0..32 {
                self.entry_prob[a * 32 + i] = PPMS_43E1D0[(i & 1) + a] << 7;
            }
            for i in 0..1024 {
                self.pred_prob[a * 1024 + i] = PPMS_43E1D0[(i & 1) + a] << 7;
            }
            self.len_prob[a * 256..(a + 1) * 256].fill(0x800);
        }
    }
    pub fn reset_block(&mut self, raw_bytes: bool) -> Result<(), CodecError> {
        if self.freq.len() != 1024 {
            return Err(CodecError::InvalidData);
        }
        self.byte_class = u8::from(raw_bytes);
        self.block_reset();
        Ok(())
    }
    pub(crate) fn block_reset(&mut self) {
        self.order0_wt[..=0x208].fill(self.byte_class.into());
        self.budget[..=0x208].fill(0x4000);
        self.pred_byte[..=0x208].fill(255);
        self.cls_idx[..=0x208].fill(0);
        self.cum[..=0x208].fill([0; 256]);
        self.freq[..=0x208].fill([0; 256]);
        for row in 0x301..=0x30e {
            for (i, &seed) in PPMS_ROWSEED.iter().enumerate() {
                self.cum[row][i] = seed << 3;
            }
            self.freq[row].fill(8);
        }
        self.ent_wt[..=0x208].fill(1);
        self.lzp_class_rec.fill([0; 4]);
        for (row, bytes) in self
            .lzp_class_rec
            .iter_mut()
            .zip(PPMS_LZPCLASS_INIT.as_chunks::<8>().0)
        {
            for (word, pair) in row.iter_mut().zip(bytes.as_chunks::<2>().0) {
                *word = u16::from_le_bytes([pair[0], pair[1]]);
            }
        }
        for ctx in 0x209..=0x300 {
            self.rescale_entry(ctx);
        }
        for record in &mut self.rec2s[..0x20000 >> self.byte_class] {
            if record[0] == 0 {
                continue;
            }
            let mut sum = 0u8;
            for byte in &mut record[1..=8] {
                *byte >>= 2;
                sum = sum.wrapping_add(*byte);
            }
            record[0] = if sum == 0 { 0 } else { (record[0] >> 2) + 1 };
            record[0x11] >>= 1;
            record[0x13] &= 15;
            record[0x12] = sum.wrapping_add(record[0]);
            if record[1 + usize::from(record[0x13])] == 0 {
                record[0x13] = 0;
            }
        }
        self.c54 = 0;
        self.c50 = 0;
        self.c44 = 0;
        self.rank_ptr_small = 0;
        self.rank_ptr_large = 0;
        self.c58 = 0x1ff;
        self.flag393c = 0;
        self.rank_small.fill(0);
        self.rank_large.fill(0);
        self.t46a.fill(0);
        self.recency.fill(0);
        self.hist.fill(0);
        self.br10 = 0;
        self.br14 = 0;
        self.br18 = 1;
        self.brf0 = 1;
        self.flag3939 = 0;
        self.age_ring.fill(0x9240);
        self.age_ctr = 255;
        self.rec_a[..2].fill(0);
        self.rec_b[..2].fill(0);
        self.age = 0x91adc0;
        self.wp_a = 0;
        self.wp_b = 0;
        self.wp_acc_add = 0;
        self.wp_pend = 0;
        self.flag393b = 0;
        self.flag3943 = 0;
        self.nexcl = 0;
        self.s41 = 0;
        self.s45 = 0;
        self.s47 = 0;
        self.s48 = 0;
        self.s49 = 0;
        self.s3e = 0;
        self.bec = 0;
        self.bfc = 0;
        self.out_count = 0;
    }
    pub fn context_row(&self, ctx: usize) -> Option<(&[u16; 256], &[u16; 256], [u32; 5])> {
        Some((
            self.freq.get(ctx)?,
            self.cum.get(ctx)?,
            [
                u32::from(self.ent_wt[ctx]),
                self.order0_wt[ctx],
                self.budget[ctx],
                u32::from(self.pred_byte[ctx]),
                u32::from(self.cls_idx[ctx]),
            ],
        ))
    }
    pub fn update_entry(&mut self, ctx: usize, symbol: u8, next: usize) -> Result<(), CodecError> {
        if ctx >= self.freq.len() || next >= self.freq.len() {
            return Err(CodecError::InvalidData);
        }
        self.work_ctx = next as i32;
        self.entry_update(ctx, symbol);
        Ok(())
    }
    fn reset_storage(&mut self, order: u8) -> Result<(), CodecError> {
        let w = 1usize << ((order - 24) + 10);
        self.excl = [0; 23];
        self.nexcl = 0;
        self.work_ctx = 0;
        self.byte_class = 0;
        self.last_ctx = 0;
        self.win_pos = 0;
        self.detr = Default::default();
        self.detr_thr1 = 0;
        self.detr_thr2 = 0;
        self.out_count = 0;
        self.c38 = 0;
        self.c44 = 0;
        self.c48 = 0;
        self.c4c = 0;
        self.c50 = 0;
        self.c54 = 0;
        self.bfc = 0;
        self.bec = 0;
        self.s41 = 0;
        self.s45 = 0;
        self.s47 = 0;
        self.s48 = 0;
        self.s49 = 0;
        self.rank_ptr_small = 0;
        self.rank_ptr_large = 0;
        self.rank_small = [0; 0x109];
        self.rank_large = [0; 0x187];
        self.rank_small_base = [0; 5];
        self.rank_large_base = [0; 0x11];
        self.age = 0;
        self.age_ctr = 0;
        self.age_ring = [0; 256];
        self.rec_a = [0; 4];
        self.rec_b = [0; 4];
        self.roll_ctx0 = 0;
        self.roll_ctx1 = 0;
        self.roll_ctx2 = 0;
        self.win_mask = 0;
        self.win_wrap = 0;
        self.hist = [0; 256];
        self.br10 = 0;
        self.br14 = 0;
        self.br18 = 0;
        self.brf0 = 0;
        self.flag3939 = 0;
        self.marker_c = [0; 4];
        self.marker_fl = 0;
        self.ring_off = [0; 4];
        self.flag3934 = 0;
        self.cls_ctx = 0;
        self.cls_stride = 0;
        self.cls_shift = 0;
        self.mm6 = Default::default();
        self.mm7 = Default::default();
        self.cls_flag31 = 0;
        self.cls_phase = 0;
        self.cls_base = 0;
        self.cls_neg = 0;
        self.cls3_confidence = [0; 6];
        self.cls3_pred = [0; 6];
        self.cls3_index = 0;
        self.cls3_active = 0;
        self.cls3_saved_neg = 0;
        self.cls3_streak = 0;
        self.wp_a = 0;
        self.wp_b = 0;
        self.wp_acc_add = 0;
        self.wp_pend = 0;
        self.wp_class_selected = 0;
        self.wp_armed = 0;
        self.wp_engaged = 0;
        self.wp_kernel_weight = 0;
        self.flag393c = 0;
        self.c58 = 0;
        self.lzp_class_rec = [[0; 4]; 256];
        self.link_ptr = 0;
        self.c1c = 0;
        self.c20 = 0;
        self.c24 = 0;
        self.c28 = 0;
        self.d4 = 0;
        self.d8 = 0;
        self.b8 = 0;
        self.has_cont = 0;
        self.cont_ofs = 0;
        self.c4g = 0;
        self.dcg = 0;
        self.a8g = 0;
        self.e0_blk_len = 0;
        self.blk_len4 = 0;
        self.base46 = 0;
        self.c40 = 0;
        self.c3c = 0;
        self.flag3938 = 0;
        self.flag393b = 0;
        self.flag3943 = 0;
        self.s3e = 0;
        reset_vec(&mut self.cum, 1024, [0; 256])?;
        reset_vec(&mut self.freq, 1024, [0; 256])?;
        reset_vec(&mut self.ent_wt, 1024, 0)?;
        reset_vec(&mut self.order0_wt, 1024, 0)?;
        reset_vec(&mut self.sse_prob, 0x800, 0)?;
        reset_vec(&mut self.sse2, 0x20, 0)?;
        reset_vec(&mut self.pred_byte, 1024, 0)?;
        reset_vec(&mut self.cls_idx, 1024, 0)?;
        reset_vec(&mut self.wtab, 0x10, 0)?;
        reset_vec(&mut self.recency, 0x100, 0)?;
        reset_vec(&mut self.last_sym, 0x100, 0)?;
        reset_vec(&mut self.novel, 0x100, 0)?;
        reset_vec(&mut self.f154, 0x4000, 0)?;
        reset_vec(&mut self.window, w + 0x100, 0)?;
        reset_vec(&mut self.ring_buf, 0x40000, 0)?;
        reset_vec(&mut self.budget, 1024, 0)?;
        reset_vec(&mut self.tstep, 1024, 0)?;
        reset_vec(&mut self.tstep2, 1024, 0)?;
        reset_vec(&mut self.rec1s, 0x40000, [0; 32])?;
        reset_vec(&mut self.rec2s, 0x20000, [0; 20])?;
        reset_vec(&mut self.ht1_pos, 0x40000, 0)?;
        reset_vec(&mut self.ht1_ctx, 0x40000, 0)?;
        reset_vec(&mut self.ht2_new, 0x40000, 0)?;
        reset_vec(&mut self.ht2_prev, 0x40000, 0)?;
        reset_vec(&mut self.len_tab, 0x40000, 0)?;
        reset_vec(&mut self.link_tab, 0x40000, 0)?;
        reset_vec(&mut self.esc_mass, 0x2000, 0)?;
        reset_vec(&mut self.pred_prob, 0x2000, 0)?;
        reset_vec(&mut self.entry_prob, 0x100, 0)?;
        reset_vec(&mut self.len_prob, 0x800, 0)?;
        reset_vec(&mut self.rw_a, 0x800, 0)?;
        reset_vec(&mut self.rw_b, 0x200, 0)?;
        reset_vec(&mut self.rw_c, 0x100, 0)?;
        reset_vec(&mut self.rw_e, 0x200, 0)?;
        reset_vec(&mut self.r2_a, 0x800, 0)?;
        reset_vec(&mut self.r2_b, 0x100, 0)?;
        reset_vec(&mut self.r2_e, 0x200, 0)?;
        reset_vec(&mut self.r2_esc, 0x20, 0)?;
        reset_vec(&mut self.t46a, 0x100, 0)?;
        self.win_wrap = w as u32;
        self.win_mask = w as u32 - 1;
        Ok(())
    }
}
