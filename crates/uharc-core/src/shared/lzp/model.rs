//! Literal frequencies, exclusions and Fenwick prefix trees owned by one stream.
use super::reset_vec;
use crate::{
    error::CodecError,
    shared::rangecoder::{RangeDecoder, RangeEncoder},
};
const ESCAPE: usize = 318;
#[derive(Default)]
pub(crate) struct LiteralModel {
    frequencies: Vec<[u16; 256]>,
    trees: Vec<[u16; 256]>,
    escapes: Vec<u16>,
}

impl LiteralModel {
    pub fn prepare(&mut self) -> Result<(), CodecError> {
        reset_vec(&mut self.frequencies, 319, [0; 256])?;
        reset_vec(&mut self.trees, 319, [0; 256])?;
        reset_vec(&mut self.escapes, 319, 1)?;
        self.reset();
        Ok(())
    }
    pub fn reset(&mut self) {
        self.frequencies.fill([0; 256]);
        self.trees.fill([0; 256]);
        self.escapes.fill(1);
        self.escapes[ESCAPE] = 0;
        self.frequencies[ESCAPE].fill(8);
        self.trees[ESCAPE][0] = 2048;
        for i in 1usize..256 {
            self.trees[ESCAPE][i] = i.isolate_lowest_one() as u16 * 8;
        }
    }
    fn total(&self, ctx: usize, previous: Option<u8>) -> u32 {
        u32::from(self.trees[ctx][0])
            - previous.map_or(0, |p| u32::from(self.frequencies[ctx][p as usize]))
    }
    fn prefix(&self, ctx: usize, symbol: usize) -> u32 {
        let mut index = symbol;
        let mut total = 0;
        while index != 0 {
            total += u32::from(self.trees[ctx][index]);
            index -= index.isolate_lowest_one();
        }
        total
    }
    fn above(&self, ctx: usize, symbol: usize) -> u32 {
        // The wire order descends. Reuse the maintained prefix tree instead of
        // scanning every frequency above this symbol (including the 255 edge).
        u32::from(self.trees[ctx][0])
            - self.prefix(ctx, symbol)
            - u32::from(self.frequencies[ctx][symbol])
    }
    fn add(&mut self, ctx: usize, symbol: usize, delta: u16) {
        self.frequencies[ctx][symbol] = self.frequencies[ctx][symbol].saturating_add(delta);
        let mut index = (symbol + 1) as u8;
        while index != 0 {
            self.trees[ctx][index as usize] = self.trees[ctx][index as usize].saturating_add(delta);
            index = index.wrapping_add(index.isolate_lowest_one());
        }
        self.trees[ctx][0] = self.trees[ctx][0].saturating_add(delta);
    }
    fn rescale(&mut self, ctx: usize) {
        let mut prefix = [0u32; 257];
        for (i, f) in self.frequencies[ctx].iter_mut().enumerate() {
            *f = ((*f as u32 + 1) >> 1) as u16;
            prefix[i + 1] = prefix[i] + u32::from(*f);
        }
        if ctx < ESCAPE {
            self.escapes[ctx] = (self.escapes[ctx] >> 2) + 1;
        }
        self.trees[ctx][0] = prefix[256].min(65535) as u16;
        for i in 1usize..256 {
            self.trees[ctx][i] = (prefix[i] - prefix[i - i.isolate_lowest_one()]).min(65535) as u16;
        }
    }
    pub fn update(&mut self, ctx: usize, symbol: u8) {
        let symbol = symbol as usize;
        if ctx != ESCAPE && self.frequencies[ctx][symbol] == 0 {
            self.escapes[ctx] += 32;
            self.add(ESCAPE, symbol, 16);
            if self.trees[ESCAPE][0] >= 16384 {
                self.rescale(ESCAPE);
            }
        }
        self.add(ctx, symbol, 32);
        if u32::from(self.trees[ctx][0]) + u32::from(self.escapes[ctx]) >= 16384 {
            self.rescale(ctx);
        }
    }
    pub fn encode(
        &self,
        w: &mut RangeEncoder,
        ctx: usize,
        previous: Option<u8>,
        symbol: u8,
    ) -> Result<(), CodecError> {
        let sym = symbol as usize;
        let prev = previous.map(usize::from);
        let direct = self.total(ctx, previous);
        if ctx == ESCAPE {
            let low = self.prefix(ctx, sym)
                - prev
                    .filter(|&p| p < sym)
                    .map_or(0, |p| u32::from(self.frequencies[ctx][p]));
            return w.encode(low, u32::from(self.frequencies[ctx][sym]), direct);
        }
        if direct != 0 {
            let combined = direct + u32::from(self.escapes[ctx]);
            if prev != Some(sym) && self.frequencies[ctx][sym] != 0 {
                let mut low = self.above(ctx, sym);
                if let Some(p) = prev.filter(|&p| p > sym) {
                    low -= u32::from(self.frequencies[ctx][p]);
                }
                return w.encode(low, u32::from(self.frequencies[ctx][sym]), combined);
            }
            w.encode(direct, combined - direct, combined)?;
        }
        if prev == Some(sym) || self.frequencies[ctx][sym] != 0 {
            return Err(CodecError::InvalidData);
        }
        // Sum the two contiguous ranges separately. This removes the
        // per-frequency comparison with the encoded symbol without caching
        // weights across adaptive model updates.
        let mass = |context: &[u16], fallback: &[u16]| {
            context
                .iter()
                .zip(fallback)
                .map(|(&present, &frequency)| {
                    if present == 0 {
                        u32::from(frequency)
                    } else {
                        0
                    }
                })
                .sum::<u32>()
        };
        let mut above = mass(
            &self.frequencies[ctx][sym + 1..],
            &self.frequencies[ESCAPE][sym + 1..],
        );
        let mut total = above
            + mass(
                &self.frequencies[ctx][..=sym],
                &self.frequencies[ESCAPE][..=sym],
            );
        if let Some(p) = prev.filter(|&p| self.frequencies[ctx][p] == 0) {
            total -= u32::from(self.frequencies[ESCAPE][p]);
            if p > sym {
                above -= u32::from(self.frequencies[ESCAPE][p]);
            }
        }
        w.encode(above, u32::from(self.frequencies[ESCAPE][sym]), total)
    }
    pub fn decode(
        &self,
        r: &mut RangeDecoder<'_>,
        ctx: usize,
        previous: Option<u8>,
    ) -> Result<u8, CodecError> {
        let prev = previous.map(usize::from);
        let direct = self.total(ctx, previous);
        if ctx == ESCAPE {
            let threshold = r.threshold(direct)?;
            let mut low = 0;
            for s in 0..256 {
                if prev == Some(s) {
                    continue;
                }
                let f = u32::from(self.frequencies[ctx][s]);
                if threshold < low + f {
                    r.remove(low, f)?;
                    return Ok(s as u8);
                }
                low += f;
            }
            return Err(CodecError::InvalidData);
        }
        if direct != 0 {
            let combined = direct + u32::from(self.escapes[ctx]);
            let threshold = r.threshold(combined)?;
            if threshold < direct {
                // The wire ordering descends; the Fenwick search ascends.
                let target = direct - 1 - threshold;
                let mut index = 0usize;
                let mut accumulated = 0;
                let previous_index = prev.unwrap_or(4096);
                let excluded = prev.map_or(0, |p| u32::from(self.frequencies[ctx][p]));
                for bit in [128, 64, 32, 16, 8, 4, 2, 1] {
                    let next = index + bit;
                    let value = accumulated + u32::from(self.trees[ctx][next]);
                    if value - if previous_index < next { excluded } else { 0 } <= target {
                        index = next;
                        accumulated = value;
                    }
                }
                let prefix = accumulated - if previous_index < index { excluded } else { 0 };
                let frequency = u32::from(self.frequencies[ctx][index]);
                if prev == Some(index)
                    || frequency == 0
                    || prefix > target
                    || target >= prefix + frequency
                {
                    return Err(CodecError::InvalidData);
                }
                r.remove(direct - prefix - frequency, frequency)?;
                return Ok(index as u8);
            }
            r.remove(direct, combined - direct)?;
        }
        let mut weights = [0u16; 256];
        let mut blocks = [0u32; 16];
        let mut total = 0;
        for (block, sum) in blocks.iter_mut().enumerate() {
            for j in 0..16 {
                let s = block * 16 + j;
                let weight = if self.frequencies[ctx][s] == 0 {
                    self.frequencies[ESCAPE][s]
                } else {
                    0
                };
                weights[s] = weight;
                *sum += u32::from(weight);
            }
            total += *sum;
        }
        if let Some(p) = prev {
            total -= u32::from(weights[p]);
            blocks[p >> 4] -= u32::from(weights[p]);
            weights[p] = 0;
        }
        let threshold = r.threshold(total)?;
        let mut low = 0;
        for block in (0..16).rev() {
            if threshold >= low + blocks[block] {
                low += blocks[block];
                continue;
            }
            for s in (block * 16..block * 16 + 16).rev() {
                let frequency = u32::from(weights[s]);
                if threshold < low + frequency {
                    r.remove(low, frequency)?;
                    return Ok(s as u8);
                }
                low += frequency;
            }
            break;
        }
        Err(CodecError::InvalidData)
    }
}

#[cfg(test)]
mod tests {
    use super::{ESCAPE, LiteralModel};
    use crate::shared::rangecoder::{RangeDecoder, RangeEncoder};

    fn check_intervals(model: &LiteralModel) {
        for ctx in [7, ESCAPE] {
            for previous in [None, Some(0), Some(127), Some(255)] {
                let eligible = |s: usize| previous != Some(s as u8);
                let direct: u32 = (0..256)
                    .filter(|&s| eligible(s))
                    .map(|s| u32::from(model.frequencies[ctx][s]))
                    .sum();
                for symbol in (0..256).filter(|&s| eligible(s)) {
                    let escaped = ctx != ESCAPE && model.frequencies[ctx][symbol] == 0;
                    let weights: [u32; 256] = std::array::from_fn(|s| {
                        if !eligible(s) {
                            0
                        } else if escaped {
                            if model.frequencies[ctx][s] == 0 {
                                u32::from(model.frequencies[ESCAPE][s])
                            } else {
                                0
                            }
                        } else {
                            u32::from(model.frequencies[ctx][s])
                        }
                    });
                    let width = weights[symbol];
                    if width == 0 {
                        continue;
                    }
                    // Linear sums form an independent oracle for the Fenwick
                    // lookup and blocked escape search, including both edges.
                    let low = if ctx == ESCAPE {
                        weights[..symbol].iter().sum()
                    } else {
                        weights[symbol + 1..].iter().sum()
                    };
                    let total = weights.iter().sum::<u32>()
                        + if ctx != ESCAPE && !escaped {
                            u32::from(model.escapes[ctx])
                        } else {
                            0
                        };
                    let prefix = |writer: &mut RangeEncoder| {
                        if escaped && direct != 0 {
                            let escape = u32::from(model.escapes[ctx]);
                            writer.encode(direct, escape, direct + escape).unwrap();
                        }
                    };
                    let mut expected = RangeEncoder::new();
                    prefix(&mut expected);
                    expected.encode(low, width, total).unwrap();
                    let mut actual = RangeEncoder::new();
                    model
                        .encode(&mut actual, ctx, previous, symbol as u8)
                        .unwrap();
                    assert_eq!(actual.finish().unwrap(), expected.finish().unwrap());
                    for threshold in [low, low + width - 1] {
                        let mut writer = RangeEncoder::new();
                        prefix(&mut writer);
                        writer.encode(threshold, 1, total).unwrap();
                        let packed = writer.finish().unwrap();
                        let mut reader = RangeDecoder::new(&packed).unwrap();
                        assert_eq!(
                            model.decode(&mut reader, ctx, previous).unwrap(),
                            symbol as u8
                        );
                    }
                }
            }
        }
    }

    #[test]
    fn fallback_search_preserves_block_edges_exclusions_and_coder_state() {
        let mut model = LiteralModel::default();
        model.prepare().unwrap();
        model.frequencies[7].fill(0);
        model.frequencies[7][42] = 1;
        model.trees[7][0] = 1;
        model.escapes[7] = 1;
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
            model.frequencies[ESCAPE] = fallback;
            for excluded in [
                &[][..],
                &[0][..],
                &[15][..],
                &[16][..],
                &[127][..],
                &[128][..],
                &[240][..],
                &[255][..],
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

                        assert_eq!(
                            model
                                .decode(&mut actual, 7, excluded.first().copied())
                                .unwrap(),
                            symbol as u8
                        );
                        assert_eq!(actual.position(), expected.position());
                        for scale in [7, 251, 16] {
                            assert_eq!(actual.uniform(scale), expected.uniform(scale));
                        }
                        assert_eq!(model.frequencies[ESCAPE], fallback);
                    }
                }
            }
        }
    }
    #[test]
    fn literal_intervals_match_linear_oracle_through_escapes_exclusions_and_rescaling() {
        let mut model = LiteralModel::default();
        model.prepare().unwrap();
        check_intervals(&model);
        let mut rescales = 0;
        for step in 0..20_000 {
            let before = model.trees[7][0];
            // Keep this context sparse while independently changing fallback
            // weights, so absent and present exclusions both occur.
            model.update(7, [0, 3, 127, 128, 255][step % 5]);
            model.update(step % 300 + 8, (step % 256) as u8);
            rescales += usize::from(model.trees[7][0] < before);
            if step == 1000 || step == 19_999 {
                check_intervals(&model);
            }
        }
        assert!(rescales > 1);
        model.reset();
        check_intervals(&model);
    }

    fn check_suffixes(model: &LiteralModel, ctx: usize) {
        let mut expected = 0;
        for symbol in (0..256).rev() {
            assert_eq!(
                model.above(ctx, symbol),
                expected,
                "context {ctx}, symbol {symbol}"
            );
            expected += u32::from(model.frequencies[ctx][symbol]);
        }
        assert_eq!(u32::from(model.trees[ctx][0]), expected);
    }

    #[test]
    fn cumulative_suffixes_match_frequencies_across_updates_rescales_and_reset() {
        let mut model = LiteralModel::default();
        model.prepare().unwrap();
        check_suffixes(&model, 7);
        check_suffixes(&model, ESCAPE);
        let mut seed = 1u32;
        let mut rescales = [0, 0];
        for step in 0..60_000 {
            seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
            let ctx = if step % 2 == 0 {
                7
            } else {
                (seed as usize >> 8) % ESCAPE
            };
            let symbol = match step % 5 {
                0 => 0,
                1 => 255,
                _ => (seed >> 24) as u8,
            };
            let before = [model.trees[7][0], model.trees[ESCAPE][0]];
            model.update(ctx, symbol);
            for (index, context) in [7, ESCAPE].into_iter().enumerate() {
                if model.trees[context][0] < before[index] {
                    rescales[index] += 1;
                    check_suffixes(&model, context);
                }
            }
            if step % 257 == 0 {
                for context in [0, 7, ctx, ESCAPE] {
                    check_suffixes(&model, context);
                }
            }
        }
        assert!(rescales.into_iter().all(|count| count > 1));
        for ctx in 0..=ESCAPE {
            check_suffixes(&model, ctx);
        }
        model.reset();
        for ctx in 0..=ESCAPE {
            check_suffixes(&model, ctx);
        }
    }
    #[test]
    fn rescale_rounding_and_saturated_trees_match_linear_oracle() {
        let values = [0u16, 1, 2, 3, 15, 16, 17, 32767, 32768, 65534, 65535];
        for ctx in [7, ESCAPE] {
            let mut model = LiteralModel::default();
            model.prepare().unwrap();
            let mut expected = std::array::from_fn(|i| values[i % values.len()]);
            model.frequencies[ctx] = expected;
            model.escapes[ctx] = 65535;
            let mut escape = 65535u16;
            for _ in 0..17 {
                expected = expected.map(|x| (x / 2) + (x % 2));
                if ctx < ESCAPE {
                    escape = escape / 4 + 1;
                }
                model.rescale(ctx);
                assert_eq!(model.frequencies[ctx], expected);
                assert_eq!(model.escapes[ctx], escape);
                for i in 0usize..256 {
                    let span = if i == 0 {
                        &expected[..]
                    } else {
                        &expected[i - i.isolate_lowest_one()..i]
                    };
                    assert_eq!(
                        model.trees[ctx][i],
                        span.iter().map(|&x| u32::from(x)).sum::<u32>().min(65535) as u16
                    );
                }
            }
        }
    }
    #[test]
    fn escaped_encoder_totals_and_prefixes_match_wide_linear_oracle() {
        for fallback in [
            [1u16; 256],
            [512; 256],
            [65535; 256],
            std::array::from_fn(|i| (i % 17) as u16),
        ] {
            for symbol in 0..256 {
                let counts = std::array::from_fn(|i| if i % 7 == 0 && i != symbol { 4 } else { 0 });
                let mut model = LiteralModel::default();
                model.prepare().unwrap();
                model.frequencies[7] = counts;
                model.frequencies[ESCAPE] = fallback;
                model.escapes[7] = 7;
                for i in 0usize..256 {
                    let span = if i == 0 {
                        &counts[..]
                    } else {
                        &counts[i - i.isolate_lowest_one()..i]
                    };
                    model.trees[7][i] = span.iter().sum();
                }
                for previous in [
                    None,
                    Some(0),
                    Some(7),
                    Some(127),
                    Some(255),
                    Some(symbol as u8),
                ] {
                    let direct: u32 = (0..256)
                        .filter(|&i| Some(i as u8) != previous)
                        .map(|i| u32::from(counts[i]))
                        .sum();
                    let eligible = |i: usize| counts[i] == 0 && Some(i as u8) != previous;
                    let total = (0..256)
                        .filter(|&i| eligible(i))
                        .map(|i| u64::from(fallback[i]))
                        .sum::<u64>() as u32;
                    let low = (symbol + 1..256)
                        .filter(|&i| eligible(i))
                        .map(|i| u64::from(fallback[i]))
                        .sum::<u64>() as u32;
                    let mut reference = RangeEncoder::new();
                    let expected = (|| {
                        reference.encode(direct, 7, direct + 7)?;
                        if previous == Some(symbol as u8) {
                            return Err(crate::error::CodecError::InvalidData);
                        }
                        reference.encode(low, u32::from(fallback[symbol]), total)
                    })();
                    let mut actual = RangeEncoder::new();
                    assert_eq!(
                        model.encode(&mut actual, 7, previous, symbol as u8),
                        expected
                    );
                    assert_eq!(actual.finish(), reference.finish());
                    assert_eq!(model.frequencies[7], counts);
                    assert_eq!(model.frequencies[ESCAPE], fallback);
                }
            }
        }
    }
}
