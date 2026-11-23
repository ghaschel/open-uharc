//! Ordered model updates after a decoded or encoded symbol.
use super::{
    mm::*,
    state::{AdaptiveLiteral, PpmModel, SymbolCost},
    tables::*,
};
use crate::error::CodecError;
#[derive(Clone, Copy)]
pub(crate) struct LiteralUpdate {
    pub ctx: usize,
    pub predicted: bool,
    pub exact: bool,
    pub window_ctx: usize,
    pub delta: u8,
    pub fired: bool,
    pub base: u8,
    pub work: usize,
    pub mirror: bool,
    pub armed: bool,
    pub normal_ctx: usize,
}
#[derive(Clone, Copy)]
pub(crate) struct RecordUpdate {
    pub light: bool,
    pub clear_hint: bool,
    pub decay: bool,
    pub hint: u8,
    pub second: bool,
    pub second_before: bool,
}
fn recency(value: &mut u32, cost: u32) {
    *value = cost.wrapping_add(value.wrapping_mul(31) >> 5);
}
impl PpmModel {
    pub(crate) fn class_delta(&mut self, symbol: u8, scan: bool) {
        if self.flag3934 == 0 {
            return;
        }
        let mut delta = symbol.wrapping_sub(self.cls_base);
        if self.cls_neg != 0 {
            delta = delta.wrapping_neg();
        }
        if !scan && delta >= 128 {
            self.cls_neg = u8::from(self.cls_neg == 0);
        }
        match self.flag3934 {
            1 => {
                self.cls_ctx = 0x209
                    + (u32::from(CLS_T6CC[((self.cls_ctx - 0x209) & 15) as usize]) << 4)
                    + u32::from(CLS_T6DC[delta as usize])
            }
            2 => self.cls_ctx = 0x229 + (self.cls_phase << 4) + u32::from(CLS_T6DC[delta as usize]),
            3 => {
                if self.cls3_active != 0 {
                    delta = symbol.wrapping_sub((self.roll_ctx0 >> 16) as u8);
                    self.cls_neg = self.cls3_saved_neg;
                    if self.cls_neg != 0 {
                        delta = delta.wrapping_neg();
                    }
                    if delta >= 128 {
                        self.cls_neg = u8::from(self.cls_neg == 0);
                    }
                }
                let index = self.cls3_index as usize;
                if symbol == self.cls3_pred[index] {
                    self.cls3_confidence[index] = self.cls3_confidence[index].wrapping_add(1);
                } else {
                    self.cls3_confidence[index] >>= 1;
                }
                self.cls_ctx = 0x249 + (self.cls_phase << 5) + u32::from(CLS_T7DC[delta as usize]);
            }
            4 => self.cls_ctx = 0x2a9 + (self.cls_phase << 4) + u32::from(CLS_T6DC[delta as usize]),
            5 | 6 => ppm_mm6_update(
                &mut self.mm6,
                if self.flag3934 == 5 {
                    symbol ^ 128
                } else {
                    symbol
                },
                delta,
                self.last_ctx,
            ),
            7..=9 => ppm_mm7_update(&mut self.mm7, self.cls_phase, symbol, delta, self.cls_neg),
            _ => {}
        }
    }
    pub(crate) fn class_phase(&mut self) {
        if self.flag3934 == 0 {
            return;
        }
        if self.flag3934 >= 7 {
            self.cls_phase = self.last_ctx % self.cls_stride;
            ppm_mm7_predict(
                &mut self.mm7,
                self.cls_phase,
                &mut self.cls_base,
                &mut self.cls_neg,
                &mut self.cls_ctx,
            );
            return;
        }
        if self.flag3934 == 5 || self.flag3934 == 6 {
            ppm_mm6_predict(
                &mut self.mm6,
                self.last_ctx,
                &mut self.cls_base,
                &mut self.cls_ctx,
            );
            if self.flag3934 == 5 {
                self.cls_base = self.cls_base.wrapping_add(128);
                self.cls_ctx -= 4;
            }
            return;
        }
        let old = self.cls_phase;
        if self.cls_stride != 0 {
            self.cls_phase = self.last_ctx % self.cls_stride;
        }
        self.cls_base = (self.roll_ctx0 >> self.cls_shift) as u8;
        if self.flag3934 == 3 {
            self.cls3_index = (self.last_ctx % 6) as u8;
            let index = self.cls3_index as usize;
            let confident = self.cls3_confidence[index] > 8;
            self.cls3_pred[index] = (self.roll_ctx0 as u8)
                .wrapping_sub((self.roll_ctx0 >> 24) as u8)
                .wrapping_add(self.cls_base);
            self.cls3_active = u8::from(confident && self.cls3_streak < 5);
            if self.cls3_active != 0 {
                self.cls3_saved_neg = self.cls_neg;
                self.cls_ctx = 0x259 + (old << 5);
                self.cls_neg = 0;
                self.cls_base = self.cls3_pred[index];
            }
            self.cls3_streak = if confident {
                self.cls3_streak.wrapping_add(1)
            } else {
                0
            };
        }
    }
    pub(crate) fn post_symbol(&mut self, symbol: u8, marker: bool) {
        self.ring_store(symbol);
        if marker {
            self.marker(symbol);
        }
        self.rank(symbol);
        self.class_delta(symbol, false);
        self.last_ctx = self.last_ctx.wrapping_add(1);
        self.c54 = self.c54.wrapping_add(1);
        self.update_rolling(symbol);
        self.class_phase();
        self.ring_recompute();
    }
    fn put_window(&mut self, symbol: u8) {
        let p = self.win_pos as usize;
        self.window[p] = symbol;
        if p < 256 {
            self.window[p + self.win_wrap as usize] = symbol;
        }
    }
    fn advance_window(&mut self) {
        self.win_pos = (self.win_pos + 1) & self.win_mask;
    }
    fn emit(&mut self, symbol: u8, out: &mut Vec<u8>) -> Result<(), CodecError> {
        self.out_count = out.len() as u32;
        self.detr
            .emit(symbol, self.out_count, self.detr_thr1, self.detr_thr2, out)?;
        self.out_count = out.len() as u32;
        Ok(())
    }
    pub(crate) fn match_maintain(
        &mut self,
        symbol: u8,
        marker: bool,
        out: &mut Vec<u8>,
    ) -> Result<(), CodecError> {
        self.emit(symbol, out)?;
        self.post_symbol(symbol, marker);
        self.put_window(symbol);
        self.advance_window();
        Ok(())
    }
    fn prepare_window_update(&mut self, symbol: u8) -> Result<(), CodecError> {
        if self.byte_class == 0 || self.wp_armed == 0 {
            return Ok(());
        }
        let mut delta = symbol.wrapping_sub(self.cls_base);
        if self.cls_neg != 0 {
            delta = delta.wrapping_neg();
        }
        let (saved_excl, saved_work) = (self.nexcl, self.work_ctx);
        self.nexcl = 0;
        self.work_ctx = 0x304 + i32::from(self.flag3934);
        let result = self.evaluate_cost(self.cls_ctx as usize, delta);
        self.nexcl = saved_excl;
        self.work_ctx = saved_work;
        let cost = result?;
        self.apply_cost(cost);
        self.wp_acc_add = cost.acc_add;
        self.wp_pend = 1;
        Ok(())
    }
    pub(crate) fn emit_record(
        &mut self,
        symbol: u8,
        out: &mut Vec<u8>,
        update: RecordUpdate,
    ) -> Result<(), CodecError> {
        self.put_window(symbol);
        self.emit(symbol, out)?;
        self.update_predicted_byte(self.context(), symbol);
        if update.decay {
            self.c54 >>= 3;
        }
        if update.clear_hint {
            self.s47 = 0;
        }
        if update.second && update.second_before {
            self.second_record(symbol, !update.light);
        }
        self.first_record(symbol, self.c38, update.hint);
        if update.second && !update.second_before {
            self.second_record(symbol, !update.light);
        }
        self.s45 = 255;
        self.prepare_window_update(symbol)?;
        self.post_symbol(symbol, true);
        self.advance_window();
        Ok(())
    }
    pub(crate) fn emit_second(&mut self, symbol: u8, out: &mut Vec<u8>) -> Result<(), CodecError> {
        self.s45 = 255;
        self.s41 = 1;
        self.first_record(symbol, self.c38, self.s47);
        self.second_record(symbol, true);
        self.prepare_window_update(symbol)?;
        self.emit(symbol, out)?;
        self.update_predicted_byte(self.context(), symbol);
        if self.byte_class == 0 {
            self.c54 >>= 3;
        }
        self.post_symbol(symbol, true);
        self.put_window(symbol);
        self.advance_window();
        Ok(())
    }
    fn sse_down(&mut self, index: i32) {
        if index >= 0 {
            let p = &mut self.sse2[index as usize];
            *p -= *p >> 6;
        }
    }
    pub(crate) fn finish_literal(
        &mut self,
        result: AdaptiveLiteral,
        u: LiteralUpdate,
        out: &mut Vec<u8>,
    ) -> Result<(), CodecError> {
        let symbol = result.sym as u8;
        let age_index = ((self.age_ctr + 1) & 255) as usize;
        let (
            flag,
            taken_ctx,
            taken_symbol,
            taken_work,
            shadow_ctx,
            shadow_symbol,
            shadow_work,
            shadow_flag,
        ) = if u.fired {
            (
                0,
                u.window_ctx,
                u.delta,
                u.work,
                u.normal_ctx,
                symbol,
                0x301,
                1,
            )
        } else {
            (1, u.ctx, symbol, 0x301, u.window_ctx, u.delta, u.work, 0)
        };
        let entry_ctx = if u.fired { taken_ctx } else { u.normal_ctx };
        let age = self.age.wrapping_sub(self.age_ring[age_index]);
        let path = if !(0x6d4250..0xfeff01).contains(&age) {
            b'C'
        } else if age < 0x91adc0 {
            b'B'
        } else {
            b'A'
        };
        if result.sse2_up_idx >= 0 {
            let p = &mut self.sse2[result.sse2_up_idx as usize];
            *p += (8192 - *p) >> 6;
        }
        if self.flag3943 != 0 {
            self.wp_kernel_weight = self.wp_kernel_weight.wrapping_add(if path == b'A' {
                0x9240
            } else {
                result.weight
            });
        }
        let empty = SymbolCost {
            sse_idx: -1,
            ..Default::default()
        };
        let mut order_cost = empty;
        let entry_cost;
        let (mut entry_weight, mut order_weight) = (0, 0);
        let mut age_weight = result.weight;
        if path == b'A' || path == b'C' {
            self.work_ctx = taken_work as i32;
            entry_cost = self.evaluate_cost(entry_ctx, taken_symbol)?;
            if path == b'C' {
                self.sse_down(result.sse2_idx);
            }
            self.apply_cost(entry_cost);
            age_weight = if path == b'A' {
                entry_cost.acc_add
            } else {
                result.weight
            };
            self.bec = age_weight;
            recency(&mut self.rec_a[flag], age_weight);
            recency(&mut self.rec_b[flag], age_weight);
        } else if result.kctx as usize == taken_ctx {
            self.work_ctx = taken_work as i32;
            entry_cost = self.evaluate_cost(entry_ctx, taken_symbol)?;
            self.sse_down(result.sse2_idx);
            self.work_ctx = (0x302 + flag) as i32;
            order_cost = self.evaluate_cost(512, taken_symbol)?;
            entry_weight = result.weight;
            order_weight = order_cost.acc_add;
        } else {
            self.work_ctx = (0x302 + flag) as i32;
            order_cost = self.evaluate_cost(512, taken_symbol)?;
            self.sse_down(result.sse2_idx);
            self.work_ctx = taken_work as i32;
            entry_cost = self.evaluate_cost(entry_ctx, taken_symbol)?;
            if self.rec_a[flag] <= self.rec_b[flag] {
                entry_weight = result.weight;
                order_weight = order_cost.acc_add;
            } else {
                entry_weight = entry_cost.acc_add;
                order_weight = result.weight;
            }
        }
        if u.exact {
            self.s45 = 2;
        }
        if path == b'B' {
            if result.kctx as usize == taken_ctx {
                self.bec = order_cost.acc_add;
                self.apply_cost(order_cost);
                self.apply_cost(entry_cost);
            } else {
                self.bec = entry_cost.acc_add;
                self.apply_cost(entry_cost);
                self.apply_cost(order_cost);
            }
            if u.exact && result.kctx as usize == taken_ctx {
                self.bec = result.weight;
            }
            recency(&mut self.rec_a[flag], entry_weight);
            recency(&mut self.rec_b[flag], order_weight);
        }
        self.age_commit(age_index, age_weight);
        if u.fired {
            self.restore_exclusions(u.base, u.mirror);
        }
        if self.byte_class != 0 {
            if !u.fired {
                self.delta_exclusions(u.base, u.mirror);
            }
            self.work_ctx = shadow_work as i32;
            let cost = self.evaluate_cost(shadow_ctx, shadow_symbol)?;
            self.apply_cost(cost);
            self.prepare_window_update(symbol)?;
            self.wp_pend = i32::from(u.armed);
            recency(&mut self.rec_a[shadow_flag], cost.acc_add);
            recency(&mut self.rec_b[shadow_flag], cost.acc_add);
            self.work_ctx = shadow_work as i32;
            self.entry_update(shadow_ctx, shadow_symbol);
            if !u.fired {
                self.restore_exclusions(u.base, u.mirror);
            }
        }
        self.first_record(symbol, self.c38, self.s47);
        if self.byte_class == 0 && !u.exact || self.s41 != 0 {
            let old = self.s49;
            self.second_record(symbol, true);
            if old == 0 {
                self.s49 = 0;
            }
        }
        self.work_ctx = taken_work as i32;
        self.entry_update(entry_ctx, taken_symbol);
        if path == b'B' {
            self.work_ctx = (0x302 + usize::from(taken_work == 0x301)) as i32;
            self.apply_fenwick(taken_symbol, 512);
        }
        if u.exact {
            self.s45 = 255;
        }
        self.put_window(symbol);
        self.emit(symbol, out)?;
        if u.predicted {
            self.update_predicted_byte(u.ctx, symbol);
        }
        self.post_symbol(symbol, true);
        self.advance_window();
        Ok(())
    }
    pub(crate) fn delta_exclusions(&mut self, base: u8, mirror: bool) {
        for symbol in &mut self.excl[..self.nexcl as usize] {
            *symbol = if mirror {
                base.wrapping_sub(*symbol)
            } else {
                symbol.wrapping_sub(base)
            };
        }
    }
    fn restore_exclusions(&mut self, base: u8, mirror: bool) {
        for symbol in &mut self.excl[..self.nexcl as usize] {
            *symbol = if mirror {
                base.wrapping_sub(*symbol)
            } else {
                symbol.wrapping_add(base)
            };
        }
    }
}
