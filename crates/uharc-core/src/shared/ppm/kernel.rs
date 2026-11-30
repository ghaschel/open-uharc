//! Adaptive literal coding with owned exclusion weights in both profiles.
use super::{
    coding::Coding,
    state::{KernelState, PpmModel},
};
use crate::{error::CodecError, shared::probability::novel_weights};
impl PpmModel {
    pub(crate) fn cost14(&self, key: u32) -> Result<u32, CodecError> {
        self.f154
            .get((key & 0x3fff) as usize)
            .copied()
            .map(u32::from)
            .ok_or(CodecError::InvalidData)
    }
    pub(crate) fn cost13(&self, key: u32) -> Result<u32, CodecError> {
        self.cost14(key.wrapping_mul(2))
    }
    pub(crate) fn excluded(&self, symbol: u8) -> bool {
        self.excl[..self.nexcl as usize].contains(&symbol)
    }
    pub(crate) fn exclude(&mut self, symbol: u8) -> Result<(), CodecError> {
        let at = self.nexcl as usize;
        *self.excl.get_mut(at).ok_or(CodecError::InvalidData)? = symbol;
        self.nexcl += 1;
        Ok(())
    }
    fn remaining(&self, ctx: usize, excluded: &[u8]) -> u32 {
        excluded
            .iter()
            .fold(u32::from(self.cum[ctx][0]), |sum, &byte| {
                sum.wrapping_sub(self.freq[ctx][byte as usize].into()) & 65535
            })
    }
    fn row_low(
        &self,
        ctx: usize,
        total: u32,
        symbol: u8,
        excluded: &[u8],
    ) -> Result<u32, CodecError> {
        if excluded.contains(&symbol) {
            return Err(CodecError::InvalidData);
        }
        let width = u32::from(self.freq[ctx][symbol as usize]);
        if width == 0 {
            return Err(CodecError::InvalidData);
        }
        let mut prefix = 0u32;
        if excluded.is_empty() {
            let mut index = symbol as usize;
            while index != 0 {
                prefix = (prefix + u32::from(self.cum[ctx][index])) & 65535;
                index -= index.isolate_lowest_one();
            }
        } else {
            prefix = self.freq[ctx][..symbol as usize]
                .iter()
                .map(|&f| u32::from(f))
                .sum::<u32>()
                & 65535;
            for (i, &byte) in excluded.iter().enumerate() {
                if byte < symbol && !excluded[..i].contains(&byte) {
                    prefix = prefix.wrapping_sub(self.freq[ctx][byte as usize].into()) & 65535;
                }
            }
        }
        total
            .checked_sub(prefix + width)
            .ok_or(CodecError::InvalidData)
    }
    fn search_row(
        &self,
        ctx: usize,
        total: u32,
        threshold: u32,
        excluded: &[u8],
    ) -> Result<(u8, u32), CodecError> {
        let mut remaining = total.wrapping_sub(threshold) & 65535;
        let mut base = 0;
        let mut step = 128;
        while step != 0 {
            let node = base + step;
            let subtract = excluded
                .iter()
                .filter(|&&b| (b as usize) >= base && (b as usize) < node)
                .map(|&b| u32::from(self.freq[ctx][b as usize]))
                .sum::<u32>()
                & 65535;
            let weight = u32::from(self.cum[ctx][node]);
            if weight < remaining + subtract {
                remaining = remaining.wrapping_sub(weight.wrapping_sub(subtract)) & 65535;
                base = node;
            }
            step >>= 1;
        }
        let high = (remaining + threshold) & 65535;
        let width = u32::from(self.freq[ctx][base]);
        Ok((
            base as u8,
            high.checked_sub(width).ok_or(CodecError::InvalidData)?,
        ))
    }
    #[allow(clippy::too_many_arguments)]
    fn in_row(
        &self,
        coder: &mut Coding<'_, '_>,
        state: &mut KernelState,
        ctx: usize,
        total: u32,
        scale: u32,
        target: Option<u8>,
        excluded: &[u8],
        threshold: Option<u32>,
    ) -> Result<u8, CodecError> {
        let low = target
            .map(|s| self.row_low(ctx, total, s, excluded))
            .transpose()?
            .unwrap_or(0);
        let threshold = match threshold {
            Some(v) => v,
            None => coder.threshold(scale, low)?,
        };
        let (symbol, low) = if let Some(symbol) = target {
            (symbol, low)
        } else {
            self.search_row(ctx, total, threshold, excluded)?
        };
        let width = u32::from(self.freq[ctx][symbol as usize]);
        coder.interval(low, width, scale)?;
        state.last_total = scale;
        state.weight = state
            .weight
            .wrapping_add(self.cost14((width << 14) / scale)?);
        Ok(symbol)
    }
    fn work_context(
        &self,
        coder: &mut Coding<'_, '_>,
        state: &mut KernelState,
        target: Option<u8>,
        excluded: &[u8],
    ) -> Result<u8, CodecError> {
        let ctx = self.work_ctx as usize;
        let total = self.remaining(ctx, excluded);
        if total == 0 {
            return Err(CodecError::InvalidData);
        }
        self.in_row(coder, state, ctx, total, total, target, excluded, None)
    }
    fn remaining_context(
        &self,
        coder: &mut Coding<'_, '_>,
        state: &mut KernelState,
        ctx: usize,
        remaining: u32,
        target: Option<u8>,
        excluded: &[u8],
    ) -> Result<u8, CodecError> {
        if remaining == 0 {
            return self.work_context(coder, state, target, excluded);
        }
        let escape = u32::from(self.ent_wt[ctx]);
        let (total, index) = if ctx >= 512 || remaining >= 8192 {
            (remaining + escape, None)
        } else {
            let index = ((escape << 5) / (remaining + escape)) as usize;
            let prob = *self.sse2.get(index).ok_or(CodecError::InvalidData)?;
            let total = (remaining << 13)
                .checked_div(prob)
                .ok_or(CodecError::InvalidData)?
                .saturating_add(1)
                .min(16383);
            (total, Some(index))
        };
        let expected = match target {
            Some(s) if self.freq[ctx][s as usize] != 0 && !excluded.contains(&s) => {
                self.row_low(ctx, remaining, s, excluded)?
            }
            _ => remaining,
        };
        let threshold = coder.threshold(total, expected)?;
        if threshold & 65535 < remaining {
            let symbol = self.in_row(
                coder,
                state,
                ctx,
                remaining,
                total,
                target,
                excluded,
                Some(threshold),
            )?;
            if let Some(i) = index {
                state.sse2_up_idx = i as i32;
            }
            return Ok(symbol);
        }
        if let Some(i) = index {
            state.sse2_idx = i as i32;
        }
        let width = total
            .checked_sub(remaining)
            .ok_or(CodecError::InvalidData)?;
        state.weight = state
            .weight
            .wrapping_add(self.cost14((width << 14) / total)?);
        coder.interval(remaining, width, total)?;
        let wc = self.work_ctx as usize;
        let (weights, eligible, all) = novel_weights(&self.freq[ctx], &self.freq[wc], excluded);
        let novel_total =
            u32::from(self.cum[wc][0]).wrapping_sub(all.wrapping_sub(eligible) & 65535) & 65535;
        if novel_total == 0 {
            return Err(CodecError::InvalidData);
        }
        let expected = target
            .map(|s| {
                weights[s as usize + 1..]
                    .iter()
                    .map(|&f| u32::from(f))
                    .sum::<u32>()
                    & 65535
            })
            .unwrap_or(0);
        let threshold = coder.threshold(novel_total, expected)?;
        let mut cumulative = 0u32;
        for s in (0..256).rev() {
            let width = u32::from(weights[s]);
            if threshold < cumulative + width {
                coder.interval(cumulative, width, novel_total)?;
                state.last_total = novel_total;
                state.weight = state
                    .weight
                    .wrapping_add(self.cost14((width << 14) / novel_total)?);
                return Ok(s as u8);
            }
            cumulative = (cumulative + width) & 65535;
        }
        Err(CodecError::InvalidData)
    }
    pub(crate) fn kernel(
        &self,
        coder: &mut Coding<'_, '_>,
        ctx: usize,
        target: Option<u8>,
    ) -> Result<(u8, KernelState), CodecError> {
        let mut state = KernelState {
            weight: 0,
            last_total: 0,
            sse2_idx: -1,
            sse2_up_idx: -1,
            kernel_excl: -1,
        };
        let excluded = self
            .excl
            .get(..self.nexcl as usize)
            .ok_or(CodecError::InvalidData)?;
        let total = u32::from(self.cum[ctx][0]);
        let weight = u32::from(self.ent_wt[ctx]).wrapping_mul(self.order0_wt[ctx]);
        if total <= weight {
            return self
                .work_context(coder, &mut state, target, excluded)
                .map(|s| (s, state));
        }
        let mut remaining = self.remaining(ctx, excluded);
        let predicted = self.pred_byte[ctx];
        if ctx >= 512 >> self.byte_class || excluded.contains(&predicted) {
            return self
                .remaining_context(coder, &mut state, ctx, remaining, target, excluded)
                .map(|s| (s, state));
        }
        let frequency = u32::from(self.freq[ctx][predicted as usize]);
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
        let probability = self.sse_prob[index as usize];
        if coder.bit(probability, 8192, target == Some(predicted))? {
            state.weight = state.weight.wrapping_add(self.cost13(probability)?);
            return Ok((predicted, state));
        }
        state.weight = state.weight.wrapping_add(self.cost13(8192 - probability)?);
        state.kernel_excl = predicted.into();
        remaining = remaining.wrapping_sub(frequency) & 65535;
        let mut list = [0u8; 24];
        list[..excluded.len()].copy_from_slice(excluded);
        list[excluded.len()] = predicted;
        let symbol = self.remaining_context(
            coder,
            &mut state,
            ctx,
            remaining,
            target,
            &list[..excluded.len() + 1],
        )?;
        Ok((symbol, state))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::shared::rangecoder::{RangeDecoder, RangeEncoder};

    fn check_row_intervals(model: &PpmModel, ctx: usize) {
        for excluded in [&[][..], &[0][..], &[255][..], &[0, 127, 255, 127][..]] {
            let eligible = |symbol: usize| !excluded.contains(&(symbol as u8));
            let total = (0..256)
                .filter(|&s| eligible(s))
                .map(|s| u32::from(model.freq[ctx][s]))
                .sum::<u32>()
                & 65535;
            for symbol in 0..256 {
                let width = u32::from(model.freq[ctx][symbol]);
                let expected = if !eligible(symbol) || width == 0 {
                    Err(CodecError::InvalidData)
                } else {
                    // Independent linear oracle, including duplicate exclusions
                    // and modular totals near the 16-bit boundary.
                    let prefix = (0..symbol)
                        .filter(|&s| eligible(s))
                        .map(|s| u32::from(model.freq[ctx][s]))
                        .sum::<u32>()
                        & 65535;
                    total
                        .checked_sub(prefix + width)
                        .ok_or(CodecError::InvalidData)
                };
                assert_eq!(model.row_low(ctx, total, symbol as u8, excluded), expected);
            }
        }
    }

    #[test]
    fn fallback_search_preserves_block_edges_exclusions_and_coder_state() {
        let mut model = PpmModel::new();
        model.prepare(24).unwrap();
        model.freq[0x201].fill(0);
        model.freq[0x201][42] = 1;
        model.cum[0x201][0] = 1;
        model.ent_wt[0x201] = 1;
        model.work_ctx = 0x301;
        for fallback in [
            [1u16; 256],
            [255u16; 256],
            std::array::from_fn(|s| {
                if [0, 15, 16, 31, 127, 128, 239, 240, 255].contains(&s) {
                    (s % 7 + 1) as u16
                } else {
                    0
                }
            }),
        ] {
            model.freq[0x301] = fallback;
            model.cum[0x301][0] = fallback.iter().map(|&f| u32::from(f)).sum::<u32>() as u16;
            for excluded in [
                &[][..],
                &[0][..],
                &[15][..],
                &[16][..],
                &[127][..],
                &[128][..],
                &[240][..],
                &[255][..],
                &[0, 15, 16, 255, 15][..],
            ] {
                let weights: [u32; 256] = std::array::from_fn(|s| {
                    if s == 42 || excluded.contains(&(s as u8)) {
                        0
                    } else {
                        u32::from(fallback[s])
                    }
                });
                let total: u32 = weights.iter().sum();
                for symbol in 0..256 {
                    let width = weights[symbol];
                    if width == 0 {
                        continue;
                    }
                    let low: u32 = weights[symbol + 1..].iter().sum();
                    for point in [low, low + width - 1] {
                        let mut writer = RangeEncoder::new();
                        writer.encode(1, 1, 2).unwrap();
                        writer.encode(point, 1, total).unwrap();
                        writer.encode(7, 1, 13).unwrap();
                        let packed = writer.finish().unwrap();
                        let mut actual = RangeDecoder::new(&packed).unwrap();
                        let mut expected = RangeDecoder::new(&packed).unwrap();
                        assert_eq!(expected.threshold(2).unwrap(), 1);
                        expected.remove(1, 1).unwrap();
                        assert_eq!(expected.threshold(total).unwrap(), point);
                        expected.remove(low, width).unwrap();
                        let mut state = KernelState::default();
                        assert_eq!(
                            model
                                .remaining_context(
                                    &mut Coding::Decode(&mut actual),
                                    &mut state,
                                    0x201,
                                    1,
                                    None,
                                    excluded
                                )
                                .unwrap(),
                            symbol as u8
                        );
                        assert_eq!(actual.position(), expected.position());
                        for scale in [7, 251, 16] {
                            assert_eq!(actual.uniform(scale), expected.uniform(scale));
                        }
                        assert_eq!(model.freq[0x301], fallback);
                        assert_eq!(state.last_total, total);
                    }
                }
            }
        }
    }
    #[test]
    fn row_intervals_preserve_exclusions_wrapping_and_rescaling() {
        let mut model = PpmModel::new();
        model.prepare(24).unwrap();
        for frequencies in [
            [0; 256],
            [1; 256],
            [u16::MAX; 256],
            std::array::from_fn(|s| if s % 5 == 0 { s as u16 + 1 } else { 0 }),
        ] {
            model.freq[7] = frequencies;
            model.cum[7][0] = frequencies.iter().map(|&f| u32::from(f)).sum::<u32>() as u16;
            for node in 1usize..256 {
                model.cum[7][node] = frequencies[node - node.isolate_lowest_one()..node]
                    .iter()
                    .map(|&f| u32::from(f))
                    .sum::<u32>() as u16;
            }
            check_row_intervals(&model, 7);
        }
        for raw in [false, true] {
            model.reset_block(raw).unwrap();
            for step in 0..4000 {
                model
                    .update_entry(7, ((step * 137) >> 4) as u8, 0x301)
                    .unwrap();
                if step % 1000 == 0 {
                    check_row_intervals(&model, 7);
                }
            }
            model.halve(7, true);
            check_row_intervals(&model, 7);
        }
    }

    #[test]
    fn frozen_kernel_stream_preserves_exclusion_costs_in_both_directions() {
        let path = concat!(
            env!("CARGO_MANIFEST_DIR"),
            "/../../tests/fixtures/rust-native/ppm/"
        );
        let expected = std::fs::read(format!("{path}kernel.packed")).unwrap();
        let states = std::fs::read_to_string(format!("{path}kernel.tsv")).unwrap();
        for encode in [true, false] {
            let mut model = PpmModel::new();
            model.prepare(24).unwrap();
            model.reset_block(true).unwrap();
            let mut writer = RangeEncoder::new();
            let mut reader = RangeDecoder::new(&expected).unwrap();
            let mut coder = if encode {
                Coding::Encode(&mut writer)
            } else {
                Coding::Decode(&mut reader)
            };
            let mut seed = 0x12345678u32;
            for (i, line) in states.lines().enumerate() {
                seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                let symbol = if i % 7 != 0 {
                    ((i >> 4) & 15) as u8
                } else {
                    (seed >> 24) as u8
                };
                let ctx = if i % 3 != 0 { (i >> 5) & 31 } else { 0x201 };
                model.work_ctx = 0x301;
                model.nexcl = 2;
                model.excl[0] = symbol.wrapping_add(1);
                model.excl[1] = symbol.wrapping_add(17);
                let (actual, state) = model
                    .kernel(&mut coder, ctx, encode.then_some(symbol))
                    .unwrap_or_else(|e| panic!("encode={encode}, step={i}: {e:?}"));
                assert_eq!(actual, symbol, "encode={encode}, step={i}");
                assert_eq!(
                    format!(
                        "{} {} {} {} {}",
                        state.weight,
                        state.last_total,
                        state.sse2_idx,
                        state.sse2_up_idx,
                        state.kernel_excl
                    ),
                    line,
                    "encode={encode}, step={i}"
                );
                model.work_ctx = 0x301;
                model.entry_update(ctx, symbol);
                model.work_ctx = 0x303;
                model.apply_fenwick(symbol, 0x200);
            }
            if encode {
                assert_eq!(writer.finish().unwrap(), expected);
            }
        }
    }
}
