//! First-order record reweighting with stable symbol traversal.
use super::{coding::Coding, predict::adapt, state::PpmModel, tables::*};
use crate::error::CodecError;
#[derive(Clone, Copy)]
enum Table {
    Primary,
    Predicted,
    Second,
    Other,
}
impl PpmModel {
    fn escape_mass_index(
        &self,
        escape: u8,
        total: u32,
        context: u32,
        has_second: bool,
        mature: bool,
    ) -> Option<usize> {
        if total >= 128 {
            return None;
        }
        let mut bits = if self.byte_class != 0 {
            ((context & 192) >> 5) + u32::from(context & 224 == (context >> 8) & 224)
        } else {
            u32::from(context & 255 == 223)
                + u32::from(self.novel[(context & 255) as usize]) * 4
                + u32::from(self.novel[((context >> 8) & 255) as usize]) * 2
        };
        bits += (u32::from(has_second) << 3) + (u32::from(mature) << 4);
        Some(
            (PPMS_43A590[escape as usize] * 256 + PPMS_43A590[(total & 255) as usize] * 32 + bits)
                as usize,
        )
    }
    pub(crate) fn reweighted_first(
        &mut self,
        coder: &mut Coding<'_, '_>,
        first: usize,
        second: usize,
        ctx: usize,
        target: Option<u8>,
    ) -> Result<Option<u8>, CodecError> {
        let row = self.rec1s[first];
        let marker = self.rec2s[second][19];
        let predicted = self.pred_byte[ctx];
        let second_symbol = self.rec2s[second][usize::from(marker & 15) + 9];
        let primary = if self.dcg <= self.a8g {
            12
        } else {
            usize::from(row[26] & 15)
        };
        let (mut predicted_slot, mut second_slot) = (12, 12);
        for slot in 0..12 {
            if slot > 0 && row[slot + 1] == 0 {
                break;
            }
            if row[slot + 13] == predicted {
                predicted_slot = slot;
            }
            if row[slot + 13] == second_symbol {
                second_slot = slot;
            }
        }
        let mut flags = [true; 12];
        let mut base_total = self.c1c;
        if self.nexcl != 0 {
            for slot in 0..12 {
                if slot > 0 && row[slot + 1] == 0 {
                    break;
                }
                if row[slot + 13] == self.excl[0] {
                    flags[slot] = false;
                    base_total = base_total.wrapping_sub(row[slot + 1].into());
                    break;
                }
            }
        }
        let remaining = base_total.wrapping_sub(row[0].into());
        let has_second = self.rec2s[second][7] != 0;
        let mature = self.c54 >= 6;
        let escape_index = self.escape_mass_index(row[0], remaining, self.c48, has_second, mature);
        let mut total = if let Some(index) = escape_index {
            (remaining << 13)
                .checked_div(self.esc_mass[index])
                .ok_or(CodecError::InvalidData)?
                + 1
        } else {
            base_total
        };
        let base = PPMS_43E0F0[usize::from(row[26] >> 4)];
        let second_weight = PPMS_43E0B0[usize::from(marker >> 4)];
        let predicted_weight = PPMS_43E070[self.cls_idx[ctx] as usize];
        let bits = if self.c48 & 192 == 192 { 16 } else { 0 };
        self.c3c = base_total;
        let mut weights = row;
        let mut adjustments = [(Table::Primary, 0usize, 0usize); 4];
        let mut count_adjust = 0;
        for choice in 0..4 {
            let slot = match choice {
                0 => primary,
                1 => predicted_slot,
                2 => second_slot,
                _ => 0,
            };
            if slot >= 12
                || !flags[slot]
                || choice == 1 && slot == primary
                || choice == 2 && (slot == primary || slot == predicted_slot)
                || choice == 3
                    && (primary == 0 || predicted_slot == 0 || second_slot == 0 || weights[1] == 0)
            {
                continue;
            }
            let frequency = u32::from(weights[slot + 1]);
            let symbol = weights[slot + 13];
            let mult = base_total.wrapping_sub(frequency);
            let (table, mut index) = match choice {
                0 => {
                    let mut augmented =
                        base + frequency - u32::from(frequency == 2) + u32::from(weights[27] >> 4);
                    let mut flags = 0;
                    if symbol == second_symbol {
                        augmented += second_weight;
                        flags = 64;
                    }
                    if symbol == predicted {
                        augmented += predicted_weight;
                        flags |= 128;
                    }
                    let mut index =
                        (augmented << 4).checked_div(mult + augmented).unwrap_or(0) | flags;
                    if slot != 0 {
                        index |= 256;
                    }
                    if symbol & 192 == 192 {
                        index |= 32;
                    }
                    if self.win_pos <= self.t46a[symbol as usize] {
                        index |= 512;
                    }
                    if self.last_ctx == self.last_sym[symbol as usize] {
                        index |= 1024;
                    }
                    (Table::Primary, index)
                }
                1 => {
                    let augmented = frequency + predicted_weight;
                    let mut index = (augmented << 4).checked_div(mult + augmented).unwrap_or(0);
                    if predicted & 192 == 192 {
                        index |= 32;
                    }
                    if predicted == second_symbol {
                        index |= 64;
                    }
                    if self.win_pos <= self.t46a[predicted as usize] {
                        index |= 128;
                    }
                    if self.last_ctx == self.last_sym[predicted as usize] {
                        index |= 256;
                    }
                    (Table::Predicted, index)
                }
                2 => {
                    let augmented = frequency + second_weight;
                    let mut index = (augmented << 4).checked_div(mult + augmented).unwrap_or(0);
                    if second_symbol & 192 == 192 {
                        index |= 32;
                    }
                    if self.win_pos <= self.t46a[second_symbol as usize] {
                        index |= 64;
                    }
                    if self.last_ctx == self.last_sym[second_symbol as usize] {
                        index |= 128;
                    }
                    (Table::Second, index)
                }
                _ => {
                    let mut index = (frequency << 4).checked_div(base_total).unwrap_or(0);
                    if symbol & 192 == 192 {
                        index |= 32;
                    }
                    if self.win_pos <= self.t46a[symbol as usize] {
                        index |= 128;
                    }
                    if self.last_ctx == self.last_sym[symbol as usize] {
                        index |= 256;
                    }
                    (Table::Other, index)
                }
            };
            index |= bits;
            let index = index as usize;
            adjustments[count_adjust] = (table, index, slot);
            count_adjust += 1;
            let probability = match table {
                Table::Primary => self.rw_a[index],
                Table::Predicted => self.rw_b[index],
                Table::Second => self.rw_c[index],
                Table::Other => self.rw_e[index],
            };
            let raised = if choice == 3 {
                Some(((base_total.wrapping_mul(probability) >> 13) + 1).min(255))
            } else {
                let denominator = 8192u32
                    .checked_sub(probability)
                    .filter(|&n| n != 0)
                    .ok_or(CodecError::InvalidData)?;
                let value = probability.wrapping_mul(mult) / denominator + 1;
                if value > frequency {
                    Some(value.min(255))
                } else {
                    None
                }
            };
            if let Some(value) = raised {
                total = total.wrapping_add(value).wrapping_sub(frequency);
                weights[slot + 1] = value as u8;
            }
        }
        self.c20 = total;
        let (mut found, mut chosen) = (None, 12);
        if total != 0 {
            let mut expected = 0u32;
            for slot in 0..12 {
                if !flags[slot] {
                    continue;
                }
                let frequency = u32::from(weights[slot + 1]);
                if frequency == 0 || target == Some(weights[slot + 13]) {
                    break;
                }
                expected += frequency;
            }
            let threshold = coder.threshold(total, expected)?;
            let mut cumulative = 0u32;
            let mut high = total;
            for slot in 0..12 {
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
                    found = Some(weights[slot + 13]);
                    high = next;
                    break;
                }
                self.exclude(weights[slot + 13])?;
                cumulative = next;
            }
            self.s47 = chosen as u8;
            self.c24 = cumulative;
            self.c28 = high;
            coder.interval(
                cumulative,
                high.checked_sub(cumulative)
                    .ok_or(CodecError::InvalidData)?,
                total,
            )?;
        }
        for &(table, index, slot) in &adjustments[..count_adjust] {
            let probability = match table {
                Table::Primary => &mut self.rw_a[index],
                Table::Predicted => &mut self.rw_b[index],
                Table::Second => &mut self.rw_c[index],
                Table::Other => &mut self.rw_e[index],
            };
            adapt(probability, found.is_some() && slot == chosen);
        }
        if let Some(index) = escape_index {
            adapt(&mut self.esc_mass[index], found.is_some());
        }
        Ok(found)
    }
}
