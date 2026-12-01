//! Literal cost evaluation without mutating the probability model.
use super::state::{PpmModel, SymbolCost};
use crate::{error::CodecError, shared::probability::novel_excluded_mass};
impl PpmModel {
    fn total_excluding(&self, ctx: usize, excluded: &[u8]) -> u32 {
        excluded
            .iter()
            .fold(u32::from(self.cum[ctx][0]), |sum, &s| {
                sum.wrapping_sub(self.freq[ctx][s as usize].into()) & 65535
            })
    }
    fn estimated_total(&self, ctx: usize, remaining: u32) -> u32 {
        if ctx >= 0x301 {
            return remaining;
        }
        let escape = u32::from(self.ent_wt[ctx]);
        if ctx >= 512 || remaining >= 8192 {
            return remaining + escape;
        }
        if remaining + escape == 0 {
            return remaining;
        }
        let index = ((escape << 5) / (remaining + escape)).min(31) as usize;
        let probability = self.sse2[index];
        if probability == 0 {
            return remaining;
        }
        ((remaining << 13) / probability + 1).min(16383)
    }
    fn clamped_cost(&self, key: u32) -> u32 {
        self.f154[key.min(16383) as usize].into()
    }
    fn present_cost(&self, ctx: usize, symbol: u8, excluded: &[u8]) -> u32 {
        let total = self.estimated_total(ctx, self.total_excluding(ctx, excluded));
        if total == 0 {
            return 0;
        }
        self.clamped_cost((u32::from(self.freq[ctx][symbol as usize]) << 14) / total)
    }
    pub(crate) fn evaluate_cost(&self, ctx: usize, symbol: u8) -> Result<SymbolCost, CodecError> {
        let mut result = SymbolCost {
            acc_add: 0,
            sse_idx: -1,
            sse_val: 0,
        };
        let mut excluded = [0; 24];
        let mut count = self.nexcl as usize;
        excluded
            .get_mut(..count)
            .ok_or(CodecError::InvalidData)?
            .copy_from_slice(self.excl.get(..count).ok_or(CodecError::InvalidData)?);
        let total = u32::from(self.cum[ctx][0]);
        let weight = u32::from(self.ent_wt[ctx]).wrapping_mul(self.order0_wt[ctx]);
        if total <= weight {
            result.acc_add = self.present_cost(self.work_ctx as usize, symbol, &excluded[..count]);
            return Ok(result);
        }
        let predicted = self.pred_byte[ctx];
        if ctx < 512 >> self.byte_class && !excluded[..count].contains(&predicted) {
            let frequency = u32::from(self.freq[ctx][predicted as usize]);
            let remaining = self.total_excluding(ctx, &excluded[..count]);
            let w = self.wtab[self.cls_idx[ctx] as usize];
            let escape = u32::from(self.ent_wt[ctx]);
            let mut index = ((w + frequency) << 4) / (w + escape + remaining);
            index |= if frequency > 1536 {
                0
            } else if frequency > 256 {
                48
            } else if frequency > 64 {
                32
            } else {
                16
            };
            if ctx & 192 == 192 {
                index |= 64;
            }
            if predicted & 192 == 192 {
                index |= if predicted == 255 { 256 } else { 128 };
            }
            if self.byte_class != 0 {
                if self.win_pos.wrapping_sub(self.recency[predicted as usize]) <= 64 {
                    index |= 512;
                }
            } else if self.novel[predicted as usize] != 0 {
                index |= 512;
            }
            if self.last_ctx == self.last_sym[predicted as usize] {
                index |= 1024;
            }
            let old = self.sse_prob[index as usize];
            let hit = predicted == symbol;
            // Cost evaluation uses the even-word table directly (no modular mask).
            let cost = if hit {
                old
            } else {
                8192u32.checked_sub(old).ok_or(CodecError::InvalidData)?
            };
            result.acc_add = u32::from(
                *self
                    .f154
                    .get((cost * 2) as usize)
                    .ok_or(CodecError::InvalidData)?,
            );
            result.sse_idx = index as i32;
            result.sse_val = if hit {
                old + ((8192 - old) >> 6)
            } else {
                old - (old >> 6)
            };
            if hit {
                return Ok(result);
            }
            excluded[count] = predicted;
            count += 1;
        }
        if self.freq[ctx][symbol as usize] != 0 {
            result.acc_add =
                result
                    .acc_add
                    .wrapping_add(self.present_cost(ctx, symbol, &excluded[..count]));
            return Ok(result);
        }
        let remaining = self.total_excluding(ctx, &excluded[..count]);
        if remaining != 0 {
            let total = self.estimated_total(ctx, remaining);
            result.acc_add = result
                .acc_add
                .wrapping_add(self.clamped_cost((total.wrapping_sub(remaining) << 14) / total));
        }
        let work = self.work_ctx as usize;
        let excluded_mass =
            novel_excluded_mass(&self.freq[ctx], &self.freq[work], &excluded[..count]);
        let remaining = u32::from(self.cum[work][0]).wrapping_sub(excluded_mass) & 65535;
        let total = self.estimated_total(work, remaining);
        if let Some(probability) =
            (u32::from(self.freq[work][symbol as usize]) << 14).checked_div(total)
        {
            result.acc_add = result.acc_add.wrapping_add(self.clamped_cost(probability));
        }
        Ok(result)
    }
    pub(crate) fn apply_cost(&mut self, cost: SymbolCost) {
        if cost.sse_idx >= 0 {
            self.sse_prob[cost.sse_idx as usize] = cost.sse_val;
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn masked_cost_preserves_wide_mass_duplicates_and_later_wrapping() {
        let context = 512;
        let work = 0x301;
        let mut model = PpmModel {
            freq: vec![[0; 256]; work + 1],
            cum: vec![[0; 256]; work + 1],
            ent_wt: vec![0; work + 1],
            order0_wt: vec![0; work + 1],
            pred_byte: vec![0; work + 1],
            f154: (0..16384).collect(),
            work_ctx: work as i32,
            ..PpmModel::default()
        };
        model.freq[context][0] = 1;
        model.cum[context][0] = 1;
        model.ent_wt[context] = 1;
        model.freq[work].fill(512);
        // The stored 131072 total wraps to zero. Removing 512 or 1024
        // leaves 65024 or 64512; the identity cost table exposes keys 129/130.
        assert_eq!(model.evaluate_cost(context, 1).unwrap().acc_add, 8192 + 129);
        model.excl[..2].copy_from_slice(&[2, 2]);
        model.nexcl = 2;
        assert_eq!(model.evaluate_cost(context, 1).unwrap().acc_add, 8192 + 130);

        model.freq[context].fill(1);
        model.freq[context][1] = 0;
        model.cum[context][0] = 255;
        model.freq[work].fill(65535);
        model.cum[work][0] = 65280;
        for count in [0, 2] {
            model.nexcl = count;
            let cost = model.evaluate_cost(context, 1).unwrap();
            // A 255*65535 excluded mass leaves one maximal weight. The
            // contextual escape key is 64; the fallback key clamps to 16383.
            assert_eq!(cost.acc_add, 64 + 16383);
            assert_eq!(cost.sse_idx, -1);
        }
    }
}
