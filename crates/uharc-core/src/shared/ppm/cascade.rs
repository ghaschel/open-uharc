//! Literal prediction cascade. Scratch values live for one symbol only.
use super::{
    coding::Coding,
    post::{LiteralUpdate, RecordUpdate},
    state::PpmModel,
    tables::*,
};
use crate::error::CodecError;
#[derive(Default)]
struct Scratch {
    weight: u32,
    predicted: u8,
    eligible: bool,
    tried: bool,
    wanted: bool,
    recheck: bool,
    rank_before: u32,
    rank_after: u32,
}
impl PpmModel {
    fn literal_context(&self) -> u32 {
        if self.marker_fl == 2 {
            ((self.roll_ctx0 >> 8) & 255)
                | ((self.roll_ctx0 >> 16) & 0xff00)
                | ((self.roll_ctx1 << 8) & 0xff0000)
                | (self.roll_ctx1 & 0xff000000)
        } else {
            self.roll_ctx0
        }
    }
    fn continuation_exclusion(&mut self) {
        self.nexcl = 0;
        if self.has_cont != 0 {
            self.excl[0] = self.window[self.cont_ofs as usize];
            self.nexcl = 1;
            self.has_cont = 0;
            self.cont_ofs = 0;
        }
    }
    fn first_total(&self, record: usize) -> u32 {
        self.rec1s[record][..13].iter().map(|&n| u32::from(n)).sum()
    }
    pub(super) fn first_tag(&self, record: usize) -> u32 {
        u32::from_le_bytes(self.rec1s[record][28..32].try_into().unwrap())
    }
    fn select_first(&mut self) -> Option<usize> {
        let mut record = (self.c38 & 0x7fff) as usize;
        if self.rec1s[record][0] == 0 {
            if self.c38 < 0x40000 {
                self.c38 += 0x40000;
            }
            return None;
        }
        while self.rec1s.get(record).is_some_and(|row| row[0] != 0)
            && self.first_tag(record) != self.c48
        {
            self.c38 += 0x8000;
            record += 0x8000;
            if self.c38 >= 0x40000 {
                break;
            }
        }
        let row = self.rec1s.get(record)?;
        if row[0] == 0 && self.c38 < 0x40000 {
            self.c38 += 0x40000;
        }
        (row[0] != 0 && self.first_tag(record) == self.c48).then_some(record)
    }
    fn inline_gate(&self, record: usize) -> bool {
        self.c44 != 0
            || self.br18 <= 1
            || self.a8g > self.dcg
            || self.rank_small[self.rank_ptr_small as usize] <= 1022
            || u32::from(self.rec1s[record][26] >> 4) * (u32::from(self.rec1s[record][27]) << 6)
                >= self.rank_large[self.rank_ptr_large as usize]
    }
    fn late_gate(&self, record: usize) -> bool {
        let a = &self.rec1s[record];
        let b = &self.rec2s[self.c40 as usize];
        if (self.byte_class != 0 || b[19] >= 48) && a[25] & 56 == 0 {
            let left =
                (u32::from(a[25] & 4) + u32::from(a[1]) + u32::from(a[26] >> 4)) * u32::from(b[18]);
            let right = (u32::from(b[1]) + u32::from(b[19] >> 4)) * self.c1c;
            if left < right {
                return false;
            }
        }
        !(b[19] >= 96 && (b[19] >> 2) > a[26])
    }
    fn frequency_gate(&mut self, record: usize) -> bool {
        let row = &self.rec1s[record];
        let mut total = self.c1c;
        if self.nexcl != 0 {
            for k in 0..12 {
                if row[k + 13] == self.excl[0] {
                    total = total.wrapping_sub(row[k + 1].into());
                    break;
                }
                if row[k + 2] == 0 {
                    break;
                }
            }
        }
        self.c3c = total;
        u32::from(row[0]) < total
    }
    fn window_class_selected(&self) -> bool {
        if self.byte_class != 0 {
            self.wp_class_selected != 0
        } else {
            self.flag3934 != 0
                && (self.br18 <= 4 || self.rank_small[self.rank_ptr_small as usize] <= 1022)
        }
    }
    fn ring_attempt(
        &mut self,
        coder: &mut Coding<'_, '_>,
        out: &mut Vec<u8>,
        scratch: &mut Scratch,
        target: Option<u8>,
    ) -> Result<(u8, Option<u8>), CodecError> {
        if scratch.tried || self.byte_class == 0 {
            return Ok((0, None));
        }
        self.byte_state.post_armed = 1;
        scratch.tried = true;
        if !scratch.eligible {
            return Ok((0, None));
        }
        self.c44 >>= 2;
        let symbol = self.byte_state.best_pred;
        if self.excluded(symbol) {
            if self.byte_state.best_c0 > 3
                || (self.byte_state.best_c1 >> 6) > self.byte_state.best_c0
            {
                self.byte_state.post_armed = 0;
            }
            return Ok((0, None));
        }
        self.byte_state.ring_ran =
            i32::from(self.window_predictor_gate() && self.window_class_selected());
        if self.byte_state.ring_ran != 0 && self.wp_a < self.wp_b {
            return Ok((0, None));
        }
        let row = self.rec2s[self.c40 as usize];
        let ctx = (self.c48 & 255) as usize;
        let marker = row[19];
        let (miss, hit) = self.byte_ring_masses(
            [
                scratch.weight,
                BC1_WT0B0[usize::from(marker >> 4)],
                BC1_WT070[usize::from(self.byte_state.conf[ctx] & 15)],
            ],
            [
                scratch.predicted,
                row[9 + usize::from(marker & 15)],
                self.byte_state.pred[ctx],
            ],
        );
        let matched = if miss + hit == 0 {
            false
        } else {
            !coder.bit(miss, miss + hit, target != Some(symbol))?
        };
        if matched {
            if self.flag393c != 0 {
                self.rank_small[self.rank_ptr_small as usize] =
                    self.rank_small[self.rank_ptr_small as usize].wrapping_add(self.c58);
                self.rank_large[self.rank_ptr_large as usize] =
                    self.rank_large[self.rank_ptr_large as usize].wrapping_add(self.c58);
                self.c58 = (self.c58 * 2).min(65535);
            }
            self.nexcl = 0;
            self.s45 = 0;
            self.flag3943 = 0;
            self.emit_record(
                symbol,
                out,
                RecordUpdate {
                    light: false,
                    clear_hint: false,
                    decay: false,
                    hint: self.s47,
                    second: self.s41 != 0,
                    second_before: false,
                },
            )?;
            return Ok((1, Some(symbol)));
        }
        if self.flag393c != 0 {
            self.rank_small[self.rank_ptr_small as usize] >>= 1;
            self.rank_large[self.rank_ptr_large as usize] >>= 1;
            self.c58 = (self.c58 >> 1) + 255;
        }
        if self.nexcl < 23 {
            self.exclude(symbol)?;
        }
        Ok((2, None))
    }
    pub(crate) fn literal(
        &mut self,
        coder: &mut Coding<'_, '_>,
        out: &mut Vec<u8>,
        target: Option<u8>,
    ) -> Result<u8, CodecError> {
        let mut scratch = Scratch::default();
        let mut byte_ctx = 0;
        if self.byte_class != 0 {
            self.continuation_exclusion();
            self.s3e = 0;
            self.s41 = 0;
            self.flag393c = 0;
            self.c48 = self.literal_context();
            self.c38 = (self.c48 ^ (self.c48 >> 13)) & 32767;
            self.c40 = self.c48 & 65535;
            self.update_rank_pointers();
            self.last_symbol_predict();
            self.wp_class_selected = i32::from(
                self.flag3934 != 0
                    && (self.br18 <= 4 || self.rank_small[self.rank_ptr_small as usize] <= 1022),
            );
            self.wp_armed = i32::from(self.wp_class_selected != 0 && self.window_predictor_gate());
            self.wp_engaged = i32::from(self.wp_armed != 0 && self.wp_a < self.wp_b);
            self.wp_kernel_weight = 0;
            byte_ctx = self.c48 as u8;
            scratch.rank_before = self.rank_small[self.rank_ptr_small as usize];
            scratch.eligible = self.byte_predecode();
            scratch.rank_after = self.rank_small[self.rank_ptr_small as usize];
            self.flag393c = self.byte_state.fired393c as u8;
            self.s41 = if self.rec2s[self.c40 as usize][19] < 144 {
                u8::from(self.byte_state.ring_flag != 0)
            } else {
                1
            };
            scratch.wanted = self.s41 == 0;
            scratch.recheck = scratch.wanted;
            if !scratch.wanted {
                self.s41 = u8::from(
                    self.c50 == 0
                        || self.rec2s[self.c40 as usize][17] == 0
                        || self.c58 < 65535
                            && self.rank_small[self.rank_ptr_small as usize] <= 1022,
                );
                scratch.wanted = self.s41 == 0;
            }
            if !scratch.wanted {
                scratch.wanted = self.rec2s[self.c40 as usize][0] == 0;
            }
            self.byte_state.ring_ran = 0;
            self.byte_state.post_armed = 0;
        }
        let symbol = self.literal_core(coder, out, &mut scratch, target)?;
        if self.byte_class != 0 {
            if self.byte_state.post_armed != 0 {
                self.byte_post_update(symbol);
            }
            if self.wp_pend != 0 {
                if self.flag3943 != 0 {
                    self.bfc = self.bfc.wrapping_add(self.wp_kernel_weight);
                }
                self.wp_a = (self.wp_a.wrapping_mul(31) >> 5).wrapping_add(self.wp_acc_add);
                self.wp_b = (self.wp_b.wrapping_mul(31) >> 5).wrapping_add(self.bfc);
                self.wp_pend = 0;
            }
            self.byte_finish(byte_ctx, symbol);
        }
        Ok(symbol)
    }
    fn literal_core(
        &mut self,
        coder: &mut Coding<'_, '_>,
        out: &mut Vec<u8>,
        s: &mut Scratch,
        target: Option<u8>,
    ) -> Result<u8, CodecError> {
        if self.byte_class != 0 {
            self.rank_small[self.rank_ptr_small as usize] = s.rank_before;
        }
        self.c48 = self.literal_context();
        self.c38 = (self.c48 ^ (self.c48 >> 13)) & 32767;
        let ctx = self.context();
        if self.byte_class == 0 {
            self.s3e = 0;
            self.s41 = 0;
            self.flag393c = 0;
            self.continuation_exclusion();
            self.update_rank_pointers();
            self.last_symbol_predict();
        }
        self.s45 = 0;
        self.flag3938 = 0;
        self.flag393b = 0;
        self.flag3943 = 0;
        self.s48 = 0;
        self.bfc = 0;
        self.c40 = self.c48 & 65535;
        if self.byte_class == 0 && self.novel[((self.c48 >> 16) & 255) as usize] != 0 {
            self.c40 += 65536;
        }
        let mut predicted_gate = self.predicted_byte_gate();
        let selected = self.select_first();
        let mut predicted = selected.is_some();
        let record = selected.unwrap_or(0);
        if predicted {
            s.weight = BC1_WT0F0[usize::from(self.rec1s[record][26] >> 4)];
            s.predicted = self.rec1s[record][13 + usize::from(self.rec1s[record][26] & 15)];
            self.s47 = 255;
            self.c1c = self.first_total(record);
            if !self.inline_gate(record) || !self.late_gate(record) {
                predicted = false;
            } else {
                self.c54 = self.c54.wrapping_add(1);
                predicted = self.frequency_gate(record);
                if predicted {
                    self.flag3938 = 1;
                }
            }
        }
        if predicted && self.byte_class != 0 {
            self.flag393b = self.wp_armed as u8;
            predicted = self.wp_engaged == 0;
        }
        if predicted && self.rec1s[record][2] != 0 {
            if let Some(symbol) =
                self.reweighted_first(coder, record, self.c40 as usize, ctx, target)?
            {
                let hint = self.s47;
                let second = hint < 12 && self.rec1s[record][hint as usize + 1] < 7;
                self.emit_record(
                    symbol,
                    out,
                    RecordUpdate {
                        light: true,
                        clear_hint: false,
                        decay: false,
                        hint,
                        second,
                        second_before: true,
                    },
                )?;
                self.byte_state.post_armed = 0;
                return Ok(symbol);
            }
            self.s47 = 12;
            if self.byte_class == 0 {
                self.s41 = 1;
            }
            self.s49 = 255;
            predicted = false;
        }
        if predicted {
            if let Some(symbol) = self.predicted_record(coder, record, target)? {
                self.emit_record(
                    symbol,
                    out,
                    RecordUpdate {
                        light: true,
                        clear_hint: true,
                        decay: false,
                        hint: 0,
                        second: self.rec1s[record][1] < 7,
                        second_before: true,
                    },
                )?;
                self.byte_state.post_armed = 0;
                return Ok(symbol);
            }
            self.c1c = self.first_total(record);
            self.s47 = 12;
            self.s49 = 255;
            self.exclude(self.rec1s[record][13])?;
            self.c4c = self.rec2s[self.c40 as usize][0].into();
        }
        if self.byte_class != 0 {
            self.rank_small[self.rank_ptr_small as usize] = s.rank_after;
            predicted_gate = self.predicted_byte_gate();
            self.c54 >>= 3;
            if self.byte_state.rec_ok != 0 {
                self.c44 = self.c44.wrapping_add(2);
            }
        }
        let early_ring = s.wanted && self.byte_class != 0;
        let mut ring_status = 0;
        if early_ring {
            let (status, symbol) = self.ring_attempt(coder, out, s, target)?;
            ring_status = status;
            if let Some(symbol) = symbol {
                return Ok(symbol);
            }
        }
        let mut skip_second = early_ring && ring_status == 0 && !s.eligible;
        if early_ring && s.eligible && !s.recheck {
            skip_second = true;
        }
        if early_ring && s.eligible && s.recheck {
            self.s41 = u8::from(
                self.c50 == 0
                    || self.rec2s[self.c40 as usize][17] == 0
                    || self.c58 < 65535 && self.rank_small[self.rank_ptr_small as usize] <= 1022,
            );
            skip_second = self.s41 == 0 || self.rec2s[self.c40 as usize][0] == 0;
        }
        if !skip_second && self.rec2s[self.c40 as usize][0] != 0 {
            let second = self.c40 as usize;
            let entry_excluded = self.rec2s[second][2] == 0 && self.excluded(self.rec2s[second][9]);
            let (row, _, _, total) = self.second_record_flags(second);
            self.c4c = total;
            self.s49 = 255;
            let mut gate = total.wrapping_mul(4) > u32::from(row[0]) * 5
                && (u32::from(row[17]) * 4 + self.c50) < 16;
            if gate && self.byte_class != 0 {
                self.s3e = self.wp_armed as u8;
                gate = self.wp_engaged == 0;
            }
            if self.rec2s[second][2] != 0 {
                if gate {
                    let predicted = self.pred_byte[self.context()];
                    let mut selector = 8;
                    for slot in 0..8 {
                        if row[9 + slot] == predicted {
                            selector = slot;
                            break;
                        }
                        if slot == 7 || row[2 + slot] == 0 {
                            break;
                        }
                    }
                    if let Some(symbol) = self.reweighted_second(coder, second, selector, target)? {
                        let slot = self.s49 as usize;
                        let total = self.c4c;
                        if slot < 8 && u32::from(self.rec2s[second][slot + 1]) * 4 >= total {
                            self.s48 = if total > 16 { 2 } else { 1 };
                        }
                        self.emit_second(symbol, out)?;
                        if !s.tried {
                            self.byte_state.post_armed = 0;
                        }
                        return Ok(symbol);
                    }
                    if self.byte_class != 0 {
                        for slot in 0..8 {
                            if self.rec2s[second][slot + 1] == 0 {
                                break;
                            }
                            let symbol = self.rec2s[second][9 + slot];
                            if self.nexcl < 23 && !self.excluded(symbol) {
                                self.exclude(symbol)?;
                            }
                        }
                    }
                    self.s41 = 1;
                    if let (_, Some(symbol)) = self.ring_attempt(coder, out, s, target)? {
                        return Ok(symbol);
                    }
                }
            } else if !entry_excluded {
                if gate {
                    let (hit, probability) = self.predicted_entry(coder, second, target)?;
                    if hit {
                        self.s48 = 1;
                        self.s49 = 0;
                        self.s41 = 1;
                        let symbol = self.rec2s[second][9];
                        self.emit_record(
                            symbol,
                            out,
                            RecordUpdate {
                                light: false,
                                clear_hint: false,
                                decay: self.byte_class == 0,
                                hint: self.s47,
                                second: true,
                                second_before: false,
                            },
                        )?;
                        if !s.tried {
                            self.byte_state.post_armed = 0;
                        }
                        return Ok(symbol);
                    }
                    self.exclude(self.rec2s[second][9])?;
                    self.s49 = 8;
                    self.c28 = 8192;
                    self.c24 = probability;
                    if let (_, Some(symbol)) = self.ring_attempt(coder, out, s, target)? {
                        return Ok(symbol);
                    }
                }
            } else {
                self.s41 = 1;
                self.s49 = 255;
            }
            if !gate && let (_, Some(symbol)) = self.ring_attempt(coder, out, s, target)? {
                return Ok(symbol);
            }
        }
        if self.byte_class != 0 {
            self.flag3943 = self.wp_armed as u8;
            predicted_gate = self.predicted_byte_gate();
        } else {
            self.c54 >>= 3;
        }
        self.bec = 0;
        if self.byte_class == 0 || !skip_second {
            self.s41 = 1;
        }
        let back = self.window[(self.win_pos.wrapping_sub(self.br18) & self.win_mask) as usize];
        let normal_ctx = if predicted_gate {
            256 + back as usize
        } else {
            ctx
        };
        let selected = self.window_class_selected();
        let (window_ctx, work) = if selected {
            (self.cls_ctx as usize, 0x304 + self.flag3934 as usize)
        } else {
            let previous =
                self.window[(self.win_pos.wrapping_sub(self.br18 * 2) & self.win_mask) as usize];
            (
                0x201 + PPMS_43B2CC[back.wrapping_sub(previous) as usize] as usize,
                0x304,
            )
        };
        let fired = self.byte_class != 0 && self.window_predictor_gate();
        let base = if selected { self.cls_base } else { back };
        let mirror = selected && self.cls_neg != 0;
        let mut result = if fired {
            self.delta_exclusions(base, mirror);
            self.adaptive_literal(
                coder,
                window_ctx,
                work,
                target.map(|sym| {
                    if mirror {
                        base.wrapping_sub(sym)
                    } else {
                        sym.wrapping_sub(base)
                    }
                }),
            )?
        } else {
            self.adaptive_literal(coder, normal_ctx, 0x301, target)?
        };
        if fired {
            result.sym = i32::from(if mirror {
                base.wrapping_sub(result.sym as u8)
            } else {
                (result.sym as u8).wrapping_add(base)
            });
        }
        let symbol = result.sym as u8;
        let delta = if mirror {
            base.wrapping_sub(symbol)
        } else {
            symbol.wrapping_sub(base)
        };
        self.finish_literal(
            result,
            LiteralUpdate {
                ctx,
                predicted: predicted_gate,
                exact: self.s41 != 0,
                window_ctx,
                delta,
                fired,
                base,
                work,
                mirror,
                armed: fired && selected,
                normal_ctx,
            },
            out,
        )?;
        Ok(symbol)
    }
}

#[cfg(test)]
mod lookup_tests {
    use super::*;
    fn scalar(rows: &[[u8; 32]; 8], start: u32, tag: u32) -> (u32, Option<usize>) {
        let mut cursor = start;
        let base = start as usize & 32767;
        let mut bank = 0;
        if rows[0][0] == 0 {
            if cursor < 0x40000 {
                cursor += 0x40000;
            }
            return (cursor, None);
        }
        loop {
            let Some(row) = rows.get(bank) else {
                return (cursor, None);
            };
            let matches = row[28..32] == tag.to_le_bytes();
            if row[0] == 0 || matches {
                break;
            }
            cursor += 32768;
            bank += 1;
            if cursor >= 0x40000 {
                break;
            }
        }
        let Some(row) = rows.get(bank) else {
            return (cursor, None);
        };
        if row[0] == 0 && cursor < 0x40000 {
            cursor += 0x40000;
        }
        (
            cursor,
            (row[0] != 0 && row[28..32] == tag.to_le_bytes()).then_some(base + bank * 32768),
        )
    }
    fn check(
        model: &mut PpmModel,
        rows: [[u8; 32]; 8],
        start: u32,
        tag: u32,
        expected: (u32, Option<usize>),
    ) {
        let base = start as usize & 32767;
        for (bank, row) in rows.into_iter().enumerate() {
            model.rec1s[base + bank * 32768] = row;
        }
        model.c38 = start;
        model.c48 = tag;
        let selected = model.select_first();
        assert_eq!(
            (model.c38, selected),
            expected,
            "start={start:x} tag={tag:x}"
        );
        assert_eq!(model.c48, tag);
        for (bank, row) in rows.iter().enumerate() {
            assert_eq!(
                &model.rec1s[base + bank * 32768],
                row,
                "lookup modified bank {bank}"
            );
        }
    }
    #[test]
    fn captured_tag_lookups_preserve_indices_and_record_bytes() {
        let raw = include_bytes!(concat!(
            env!("CARGO_MANIFEST_DIR"),
            "/../../tests/fixtures/rust-native/ppm/task25-record-lookups.bin"
        ));
        assert_eq!(raw.len(), 6144 * 272);
        let mut model = PpmModel::new();
        model.rec1s.reset().unwrap();
        for frame in raw.as_chunks::<272>().0 {
            let words: [u32; 4] = std::array::from_fn(|i| {
                u32::from_le_bytes(frame[i * 4..i * 4 + 4].try_into().unwrap())
            });
            let rows = std::array::from_fn(|i| frame[16 + i * 32..48 + i * 32].try_into().unwrap());
            let expected = (
                words[2],
                (words[3] != u32::MAX).then_some(words[3] as usize),
            );
            assert_eq!(scalar(&rows, words[0], words[1]), expected);
            check(&mut model, rows, words[0], words[1], expected);
        }
    }
    #[test]
    fn tag_duplicates_empty_termination_and_full_buckets_preserve_first_hit() {
        let mut model = PpmModel::new();
        model.rec1s.reset().unwrap();
        for tag in [0_u32, 0x12345678, u32::MAX] {
            for empty in 0..=8 {
                for first in 0..=8 {
                    for duplicate in 0..=8 {
                        let mut rows = std::array::from_fn(|i| {
                            let mut row = [(i + 17) as u8; 32];
                            row[28..32]
                                .copy_from_slice(&tag.wrapping_add(i as u32 + 1).to_le_bytes());
                            row
                        });
                        if empty < 8 {
                            rows[empty][0] = 0;
                        }
                        if first < 8 {
                            rows[first][28..32].copy_from_slice(&tag.to_le_bytes());
                        }
                        if duplicate < 8 {
                            rows[duplicate][28..32].copy_from_slice(&tag.to_le_bytes());
                        }
                        for base in [0, 1, 32767] {
                            for initial_bank in 0..=9 {
                                let start = base + initial_bank * 32768;
                                let expected = scalar(&rows, start, tag);
                                check(&mut model, rows, start, tag, expected);
                            }
                        }
                    }
                }
            }
        }
    }
}
