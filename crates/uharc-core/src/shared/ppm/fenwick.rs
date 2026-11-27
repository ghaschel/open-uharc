//! Word-accurate PPM frequency updates and context rescaling.
use super::state::PpmModel;
impl PpmModel {
    pub(crate) fn halve(&mut self, ctx: usize, drop_small: bool) -> u32 {
        let mut total = 0u32;
        for frequency in &mut self.freq[ctx] {
            *frequency = if drop_small && self.byte_class != 0 {
                if *frequency > 16 { *frequency >> 1 } else { 0 }
            } else {
                ((u32::from(*frequency) + 1) >> 1) as u16
            };
            total += u32::from(*frequency);
        }
        let row = &mut self.cum[ctx];
        row[1..].copy_from_slice(&self.freq[ctx][..255]);
        row[0] = total as u16;
        let mut step = 2;
        while step <= 128 {
            let mut offset = 512 - 2 * step;
            while offset != 0 {
                row[offset >> 1] = row[offset >> 1].wrapping_add(row[(offset - step) >> 1]);
                offset -= 2 * step;
            }
            step *= 2;
        }
        total
    }
    pub(crate) fn apply_fenwick(&mut self, symbol: u8, order: usize) {
        let ctx = self.work_ctx as usize;
        let step = self.tstep[order];
        self.add_frequency(ctx, symbol, step);
        if self.cum[ctx][0] >= 0x4000 {
            self.halve(ctx, false);
        }
    }
    fn add_frequency(&mut self, ctx: usize, symbol: u8, step: u16) {
        self.freq[ctx][symbol as usize] = self.freq[ctx][symbol as usize].wrapping_add(step);
        let mut at = symbol.wrapping_add(1);
        while at != 0 {
            self.cum[ctx][at as usize] = self.cum[ctx][at as usize].wrapping_add(step);
            at = at.wrapping_add(at.isolate_lowest_one());
        }
        self.cum[ctx][0] = self.cum[ctx][0].wrapping_add(step);
    }
    pub(crate) fn rescale_entry(&mut self, ctx: usize) {
        let total = self.halve(ctx, true);
        if total == 0 {
            return;
        }
        let escape = (u32::from(self.ent_wt[ctx]) + 1) >> 1;
        self.ent_wt[ctx] = escape as u16;
        let budget = escape + total;
        self.budget[ctx] = if ctx >= 0x200 >> self.byte_class {
            budget << 8
        } else {
            budget.wrapping_mul(3) << 5
        };
        if self.flag3934 == 3 && total > escape << 3 {
            self.budget[ctx] <<= 4;
        }
    }
    pub(crate) fn entry_update(&mut self, ctx: usize, symbol: u8) {
        let step = self.tstep2[ctx];
        let frequency = u32::from(self.freq[ctx][symbol as usize]);
        let combined = u32::from(self.ent_wt[ctx]) + frequency;
        let deduction = if symbol == self.pred_byte[ctx] {
            self.cls_idx[ctx] = (self.cls_idx[ctx] + 1).min(15);
            combined << 5
        } else {
            self.pred_byte[ctx] = symbol;
            self.cls_idx[ctx] = 0;
            combined
        };
        self.budget[ctx] = self.budget[ctx].wrapping_sub(deduction);
        if frequency != 0 {
            let weight = self.order0_wt[ctx].wrapping_mul(self.ent_wt[ctx].into());
            if u32::from(self.cum[ctx][0]) <= weight {
                self.apply_fenwick(symbol, ctx);
            }
            self.order0_wt[ctx] >>= 4;
        } else {
            self.apply_fenwick(symbol, ctx);
            self.ent_wt[ctx] = self.ent_wt[ctx].wrapping_add(step);
            self.order0_wt[ctx] = self.order0_wt[ctx].wrapping_add(self.byte_class.into());
        }
        self.add_frequency(ctx, symbol, step);
        if u32::from(self.ent_wt[ctx]) + u32::from(self.cum[ctx][0]) >= 0x4000
            || (self.budget[ctx] as i32) < 0
        {
            self.rescale_entry(ctx);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn rescale_floor_rounding_and_wrapping_trees_match_linear_oracle() {
        let values = [0u16, 1, 2, 3, 15, 16, 17, 32767, 32768, 65534, 65535];
        for byte_class in [0, 1] {
            for drop_small in [false, true] {
                let mut model = PpmModel {
                    byte_class,
                    ..PpmModel::default()
                };
                let mut expected = std::array::from_fn(|i| values[i % values.len()]);
                model.freq.push(expected);
                model.cum.push([0; 256]);
                for _ in 0..17 {
                    expected = expected.map(|x| {
                        if drop_small && byte_class != 0 {
                            if x <= 16 { 0 } else { x / 2 }
                        } else {
                            x / 2 + x % 2
                        }
                    });
                    let total = model.halve(0, drop_small);
                    assert_eq!(total, expected.iter().map(|&x| u32::from(x)).sum());
                    assert_eq!(model.freq[0], expected);
                    for i in 0usize..256 {
                        let span = if i == 0 {
                            &expected[..]
                        } else {
                            &expected[i - i.isolate_lowest_one()..i]
                        };
                        assert_eq!(
                            model.cum[0][i],
                            (span.iter().map(|&x| u32::from(x)).sum::<u32>() % 65536) as u16
                        );
                    }
                }
            }
        }
    }
}
