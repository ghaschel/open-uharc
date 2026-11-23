//! Second-order record coding and adaptive reweighting.
use super::{coding::Coding, predict::adapt, state::PpmModel, tables::*};
use crate::error::CodecError;
#[derive(Clone, Copy)]
enum Table {
    Primary,
    Secondary,
    Other,
    Escape,
}
impl PpmModel {
    pub(crate) fn second_record_flags(&self, record: usize) -> ([u8; 20], usize, [bool; 8], u32) {
        let row = self.rec2s[record];
        let mut total = u32::from(row[18]);
        let mut active = 1;
        while active < 8 && row[active + 1] != 0 {
            active += 1;
        }
        let mut flags = [true; 8];
        for &symbol in &self.excl[..self.nexcl as usize] {
            for slot in 0..active {
                if flags[slot] && row[9 + slot] == symbol {
                    flags[slot] = false;
                    total = total.wrapping_sub(row[slot + 1].into());
                    break;
                }
            }
        }
        (row, active, flags, total)
    }
    pub(crate) fn reweighted_second(
        &mut self,
        coder: &mut Coding<'_, '_>,
        record: usize,
        selected: usize,
        target: Option<u8>,
    ) -> Result<Option<u8>, CodecError> {
        let (row, active, flags, base_total) = self.second_record_flags(record);
        self.c4c = base_total;
        let primary = if self.a8g >= self.dcg {
            8
        } else {
            usize::from(row[19] & 15)
        };
        let mut weights = row;
        let mut total = base_total;
        let mut adjustments = [(Table::Escape, 0usize, 8usize); 4];
        let mut count_adjust = 0;
        let ctx = self.context();
        let predicted = self.pred_byte[ctx];
        let context_bits = if self.c48 & 192 == 192 { 16 } else { 0 };
        let recent_weight = PPMS_43E0B0[usize::from(row[19] >> 4)];
        let predicted_weight = PPMS_43E070[self.cls_idx[ctx] as usize];
        let difference = base_total.wrapping_sub(row[0].into());
        if active < 8 && difference < 16 {
            let index = (PPMS_43A570[active]
                + (difference & 12)
                + u32::from(u32::from(row[18]) == base_total)) as usize;
            let probability = self.r2_esc[index];
            if let Some(quotient) = (difference << 13).checked_div(probability) {
                adjustments[count_adjust] = (Table::Escape, index, 8);
                count_adjust += 1;
                total = quotient + 1 + u32::from(row[0] / 2);
            }
        }
        for choice in 0..3 {
            let slot = match choice {
                0 => primary,
                1 => selected,
                _ => 0,
            };
            if slot >= 8
                || !flags[slot]
                || weights[slot + 1] == 0
                || choice == 1 && slot == primary
                || choice == 2 && (primary == 0 || selected == 0)
            {
                continue;
            }
            let frequency = u32::from(weights[slot + 1]);
            let symbol = weights[slot + 9];
            let mult = base_total.wrapping_sub(frequency);
            let (table, mut index) = if choice == 0 {
                let augmented = frequency
                    + recent_weight
                    + if symbol == predicted {
                        predicted_weight
                    } else {
                        0
                    };
                let mut index = if symbol == predicted { 128 } else { 0 }
                    | (augmented << 4).checked_div(mult + augmented).unwrap_or(0);
                if primary != 0 {
                    index |= 256;
                }
                if symbol & 192 == 192 {
                    index |= 32;
                }
                if self.byte_state.rec_ok != 0 && symbol == self.byte_state.best_pred {
                    index |= 64;
                }
                if self.win_pos <= self.t46a[symbol as usize] {
                    index |= 512;
                }
                if self.last_ctx == self.last_sym[symbol as usize] {
                    index |= 1024;
                }
                (Table::Primary, index)
            } else if choice == 1 {
                let augmented = frequency + predicted_weight;
                let mut index = (augmented << 4).checked_div(mult + augmented).unwrap_or(0);
                if symbol & 192 == 192 {
                    index |= 32;
                }
                if self.win_pos <= self.t46a[symbol as usize] {
                    index |= 64;
                }
                if self.last_ctx == self.last_sym[symbol as usize] {
                    index |= 128;
                }
                (Table::Secondary, index)
            } else {
                let mut index = (frequency << 4).checked_div(base_total).unwrap_or(0);
                if symbol & 192 == 192 {
                    index |= 32;
                }
                if self.byte_state.rec_ok != 0 && symbol == self.byte_state.best_pred {
                    index |= 64;
                }
                if self.win_pos <= self.t46a[symbol as usize] {
                    index |= 128;
                }
                if self.last_ctx == self.last_sym[symbol as usize] {
                    index |= 256;
                }
                (Table::Other, index)
            };
            index |= context_bits;
            let index = index as usize;
            adjustments[count_adjust] = (table, index, slot);
            count_adjust += 1;
            let probability = match table {
                Table::Primary => self.r2_a[index],
                Table::Secondary => self.r2_b[index],
                Table::Other => self.r2_e[index],
                Table::Escape => unreachable!(),
            };
            let raised = if choice == 2 {
                Some(((base_total.wrapping_mul(probability) >> 13) + 1).min(255))
            } else {
                let denominator = 8192u32.wrapping_sub(probability);
                if denominator == 0 || denominator > 8192 {
                    Some(255)
                } else {
                    let raised = probability.wrapping_mul(mult) / denominator + 1;
                    if raised > frequency {
                        Some(raised.min(255))
                    } else {
                        None
                    }
                }
            };
            if let Some(raised) = raised {
                total = total.wrapping_add(raised).wrapping_sub(frequency);
                weights[slot + 1] = raised as u8;
            }
        }
        let (mut found, mut chosen) = (None, 8);
        if total != 0 {
            let mut expected = 0u32;
            for slot in 0..8 {
                if !flags[slot] {
                    continue;
                }
                let frequency = u32::from(weights[slot + 1]);
                if frequency == 0 || target == Some(weights[slot + 9]) {
                    break;
                }
                expected += frequency;
            }
            let threshold = coder.threshold(total, expected)?;
            let mut cumulative = 0u32;
            let mut high = total;
            for slot in 0..8 {
                if !flags[slot] {
                    continue;
                }
                let frequency = u32::from(weights[slot + 1]);
                if frequency == 0 {
                    break;
                }
                let next = cumulative + frequency;
                if threshold < next {
                    chosen = slot;
                    found = Some(weights[slot + 9]);
                    high = next;
                    break;
                }
                self.exclude(weights[slot + 9])?;
                cumulative = next;
            }
            self.c20 = total;
            self.c24 = cumulative;
            self.c28 = high;
            self.s49 = chosen as u8;
            coder.interval(
                cumulative,
                high.checked_sub(cumulative)
                    .ok_or(CodecError::InvalidData)?,
                total,
            )?;
        }
        for &(table, index, slot) in &adjustments[..count_adjust] {
            let hit = found.is_some() && (slot == 8 || slot == chosen);
            let probability = match table {
                Table::Primary => &mut self.r2_a[index],
                Table::Secondary => &mut self.r2_b[index],
                Table::Other => &mut self.r2_e[index],
                Table::Escape => &mut self.r2_esc[index],
            };
            adapt(probability, hit);
        }
        Ok(found)
    }
}
