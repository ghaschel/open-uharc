//! Count operations shared by the 0.2/0.3 combined models, independent of wire coders.
use crate::error::CodecError;
#[derive(Clone)]
#[cfg_attr(test, derive(Debug, PartialEq, Eq))]
pub(super) struct LiteralModel {
    frequencies: [u16; 256],
    suffixes: [u16; 16],
}
impl Default for LiteralModel {
    fn default() -> Self {
        Self {
            frequencies: [1; 256],
            suffixes: std::array::from_fn(|i| (256 - 16 * i) as u16),
        }
    }
}
impl LiteralModel {
    pub(super) fn halve(&mut self, times: u32) {
        for value in &mut self.frequencies {
            for _ in 0..times {
                *value = value.div_ceil(2);
            }
        }
        let mut sum = 0;
        for group in (0..16).rev() {
            sum += self.frequencies[group * 16..group * 16 + 16]
                .iter()
                .sum::<u16>();
            self.suffixes[group] = sum;
        }
    }
    pub(super) fn add(&mut self, symbol: u8, increment: u16) {
        self.frequencies[symbol as usize] += increment;
        for total in &mut self.suffixes[..=usize::from(symbol) / 16] {
            *total += increment;
        }
        if self.suffixes[0] >= 0x4000 {
            self.halve(1);
        }
    }
    // Repeated updates to one stable context. Stop at every rescale so each
    // frequency retains the same round-up as individual additions.
    pub(super) fn add_repeated(&mut self, symbol: u8, increment: u16, mut count: usize) {
        debug_assert!(matches!(increment, 2 | 8 | 32 | 128));
        while count != 0 {
            let until_rescale = usize::from((0x4000 - self.suffixes[0]).div_ceil(increment));
            let batch = count.min(until_rescale);
            self.add(symbol, increment * batch as u16);
            count -= batch;
        }
    }
    pub(super) fn total(&self, excluded: bool) -> u32 {
        u32::from(self.suffixes[if excluded { 8 } else { 0 }])
    }
    pub(super) fn interval(
        &self,
        point: u32,
        excluded: bool,
    ) -> Result<(u8, u32, u32), CodecError> {
        let minimum = if excluded { 8 } else { 0 };
        let group = (minimum..16)
            .rfind(|&i| point < u32::from(self.suffixes[i]))
            .ok_or(CodecError::InvalidData)?;
        let mut high = u32::from(self.suffixes[group]);
        for symbol in group * 16..group * 16 + 16 {
            let low = high - u32::from(self.frequencies[symbol]);
            if point >= low {
                return Ok((symbol as u8, low, high));
            }
            high = low;
        }
        Err(CodecError::InvalidData)
    }
}

pub(super) fn rescale(cumulative: &mut [u16], floor: u16) {
    for i in (1..cumulative.len()).rev() {
        cumulative[i] = (cumulative[i] - cumulative[i - 1]).div_ceil(2).max(floor);
    }
    for i in 1..cumulative.len() {
        cumulative[i] += cumulative[i - 1];
    }
}
pub(super) fn update(cumulative: &mut [u16], symbol: usize, increment: u16, floor: u16) {
    for value in &mut cumulative[symbol + 1..] {
        *value += increment;
    }
    if cumulative[cumulative.len() - 1] >= 0x4000 {
        rescale(cumulative, floor);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn scalar_add(model: &mut LiteralModel, symbol: u8, increment: u16) {
        // Frozen pre-batch update and rescale, including rounding per symbol.
        model.frequencies[symbol as usize] += increment;
        for total in &mut model.suffixes[..=usize::from(symbol) / 16] {
            *total += increment;
        }
        if model.suffixes[0] >= 0x4000 {
            for frequency in &mut model.frequencies {
                *frequency = frequency.div_ceil(2);
            }
            for group in 0..16 {
                model.suffixes[group] = model.frequencies[group * 16..].iter().sum();
            }
        }
    }

    fn repeated(model: &mut LiteralModel, symbol: u8, increment: u16, count: usize) {
        model.add_repeated(symbol, increment, count);
    }

    #[test]
    fn repeated_counts_match_scalar_at_every_rescale_boundary() {
        for symbol in 0u8..=255 {
            for increment in [2, 8, 32, 128] {
                for initial_total in [256, 0x3f7f, 0x3f80, 0x3ffe, 0x3fff] {
                    let mut initial = LiteralModel::default();
                    scalar_add(&mut initial, symbol.wrapping_add(37), initial_total - 256);
                    let until = usize::from((0x4000 - initial_total).div_ceil(increment));
                    for count in [0, 1, until - 1, until, until + 1, until + 137] {
                        let mut expected = initial.clone();
                        let mut actual = initial.clone();
                        for _ in 0..count {
                            scalar_add(&mut expected, symbol, increment);
                        }
                        repeated(&mut actual, symbol, increment, count);
                        assert_eq!(
                            actual, expected,
                            "symbol={symbol} increment={increment} total={initial_total} count={count}"
                        );
                    }
                }
            }
        }
    }

    #[test]
    fn repeated_counts_match_scalar_across_multiple_rescales_and_symbols() {
        let mut actual = LiteralModel::default();
        let mut expected = actual.clone();
        for (symbol, increment, count) in [
            (255, 128, 131_072),
            (0, 2, 100_003),
            (127, 8, 16_777),
            (128, 32, 65_537),
            (17, 128, 255),
        ] {
            repeated(&mut actual, symbol, increment, count);
            for _ in 0..count {
                scalar_add(&mut expected, symbol, increment);
            }
            assert_eq!(actual, expected);
            for excluded in [false, true] {
                for point in 0..actual.total(excluded) {
                    assert_eq!(
                        actual.interval(point, excluded),
                        expected.interval(point, excluded)
                    );
                }
            }
        }
    }
}
