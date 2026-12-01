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
        // Repeated rounded halving is a single ceiling division. Widen before
        // adding the bias; after 16 rounds every positive u16 count is one.
        let shift = times.min(16);
        let bias = (1u32 << shift) - 1;
        for value in &mut self.frequencies {
            *value = ((u32::from(*value) + bias) >> shift) as u16;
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

    #[test]
    fn cumulative_updates_preserve_unaligned_guards_tails_and_rescale_thresholds() {
        // Catch missed/extra vector lanes and rescaling before the increment.
        for offset in 0..8 {
            for len in [
                1, 2, 4, 5, 7, 8, 9, 14, 15, 16, 17, 23, 24, 31, 32, 33, 45, 64, 65,
            ] {
                for symbol in 0..len {
                    for total in [0u16, 127, 0x3f7f, 0x3ffe, 0x3fff] {
                        if len == 1 && total != 0 {
                            continue;
                        }
                        for increment in [0u16, 2, 32, 64, 128] {
                            for floor in [0u16, 1, 256] {
                                let mut storage = [0xa55a; 81];
                                let mut weights = vec![0u32; len - 1];
                                for (index, weight) in weights.iter_mut().enumerate() {
                                    *weight = u32::from(total) / (len - 1) as u32
                                        + u32::from(index < usize::from(total) % (len - 1));
                                }
                                storage[offset] = 0;
                                for (index, &weight) in weights.iter().enumerate() {
                                    storage[offset + index + 1] =
                                        storage[offset + index] + weight as u16;
                                }
                                let mut expected = storage;
                                if let Some(weight) = weights.get_mut(symbol) {
                                    *weight += u32::from(increment);
                                }
                                if weights.iter().sum::<u32>() >= 0x4000 {
                                    for weight in &mut weights {
                                        *weight = weight.div_ceil(2).max(u32::from(floor));
                                    }
                                }
                                let mut sum = 0;
                                for (index, weight) in weights.into_iter().enumerate() {
                                    sum += weight;
                                    expected[offset + index + 1] = sum as u16;
                                }
                                update(
                                    &mut storage[offset..offset + len],
                                    symbol,
                                    increment,
                                    floor,
                                );
                                assert_eq!(
                                    storage, expected,
                                    "offset={offset} len={len} symbol={symbol} total={total} increment={increment} floor={floor}"
                                );
                            }
                        }
                    }
                }
            }
        }
    }

    #[test]
    fn cumulative_update_keeps_profile_specific_overflow_and_partial_state() {
        let mut row = [0, 0, 65535, 65535];
        #[cfg(debug_assertions)]
        {
            let result = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
                update(&mut row, 0, 1, 0);
            }));
            assert!(result.is_err());
            assert_eq!(row, [0, 1, 65535, 65535]);
        }
        #[cfg(not(debug_assertions))]
        {
            update(&mut row, 0, 1, 0);
            assert_eq!(row, [0, 1, 0, 0]);
        }
    }

    #[test]
    fn literal_single_updates_match_independent_counts_at_every_group_boundary() {
        for symbol in 0u8..=255 {
            for increment in [0u16, 2, 8, 32, 64, 128] {
                for total in [256u16, 0x3f7f, 0x3f80, 0x3ffe, 0x3fff] {
                    let mut counts = [1u16; 256];
                    counts[usize::from(symbol.wrapping_add(37))] += total - 256;
                    let mut model = LiteralModel {
                        frequencies: counts,
                        suffixes: std::array::from_fn(|g| counts[g * 16..].iter().sum()),
                    };
                    let mut expected = counts.map(u32::from);
                    expected[usize::from(symbol)] += u32::from(increment);
                    if expected.iter().sum::<u32>() >= 0x4000 {
                        expected = expected.map(|count| count.div_ceil(2));
                    }
                    model.add(symbol, increment);
                    assert_eq!(model.frequencies, expected.map(|count| count as u16));
                    for group in 0..16 {
                        assert_eq!(
                            u32::from(model.suffixes[group]),
                            expected[group * 16..].iter().sum::<u32>()
                        );
                    }
                }
            }
        }
    }

    fn frozen_interval(
        model: &LiteralModel,
        point: u32,
        excluded: bool,
    ) -> Result<(u8, u32, u32), CodecError> {
        // Frozen task-8 baseline, independent of subsequent search changes.
        let minimum = if excluded { 8 } else { 0 };
        let group = (minimum..16)
            .rfind(|&i| point < u32::from(model.suffixes[i]))
            .ok_or(CodecError::InvalidData)?;
        let mut high = u32::from(model.suffixes[group]);
        for symbol in group * 16..group * 16 + 16 {
            let low = high - u32::from(model.frequencies[symbol]);
            if point >= low {
                return Ok((symbol as u8, low, high));
            }
            high = low;
        }
        Err(CodecError::InvalidData)
    }

    fn check_all_intervals(model: &LiteralModel) {
        let original = model.clone();
        for excluded in [false, true] {
            let minimum = if excluded { 128 } else { 0 };
            let mut low = 0;
            // Linear wire-order enumeration independently defines every interval.
            for symbol in (minimum..256).rev() {
                let high = low + u32::from(model.frequencies[symbol]);
                for point in low..high {
                    let expected = Ok((symbol as u8, low, high));
                    assert_eq!(model.interval(point, excluded), expected);
                    assert_eq!(frozen_interval(model, point, excluded), expected);
                }
                low = high;
            }
            assert_eq!(model.total(excluded), low);
            for point in [low, low + 1, 65535, 65536, u32::MAX] {
                if point >= low {
                    assert_eq!(
                        model.interval(point, excluded),
                        Err(CodecError::InvalidData)
                    );
                    assert_eq!(
                        frozen_interval(model, point, excluded),
                        Err(CodecError::InvalidData)
                    );
                }
            }
        }
        assert_eq!(*model, original);
    }

    #[test]
    fn interval_all_points_cover_edges_zero_groups_and_excluded_half() {
        check_all_intervals(&LiteralModel::default());
        for pattern in 0..10 {
            let frequencies: [u16; 256] = std::array::from_fn(|symbol| match pattern {
                0 => 0,
                1 if symbol == 0 => 65535,
                2 if symbol == 255 => 65535,
                3 if symbol == 127 => 31,
                4 if symbol == 128 => 31,
                5 if [0, 15, 16, 127, 128, 239, 240, 255].contains(&symbol) => 7,
                6 => (symbol % 13 + 1) as u16,
                7 if symbol < 128 => (symbol % 7 + 1) as u16,
                8 if symbol >= 128 => (symbol % 7 + 1) as u16,
                9 if symbol % 16 == 15 => 17,
                _ => 0,
            });
            let model = LiteralModel {
                frequencies,
                suffixes: std::array::from_fn(|group| frequencies[group * 16..].iter().sum()),
            };
            check_all_intervals(&model);
        }
    }

    #[test]
    fn interval_all_points_match_after_updates_and_repeated_rescaling() {
        let mut model = LiteralModel::default();
        let mut expected = model.clone();
        for (symbol, increment, count) in [
            (0, 128, 129),
            (255, 32, 1024),
            (127, 8, 4096),
            (128, 2, 16384),
        ] {
            model.add_repeated(symbol, increment, count);
            for _ in 0..count {
                scalar_add(&mut expected, symbol, increment);
            }
            assert_eq!(model, expected);
            check_all_intervals(&model);
            for times in [1, 2, 3, 16] {
                let mut rescaled = model.clone();
                rescaled.halve(times);
                let expected_counts = expected.frequencies.map(|count| {
                    let divisor = 1u32 << times;
                    u32::from(count).div_ceil(divisor) as u16
                });
                assert_eq!(rescaled.frequencies, expected_counts);
                check_all_intervals(&rescaled);
            }
        }
    }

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
    #[test]
    #[allow(clippy::manual_div_ceil)] // Keep the widened integer oracle explicit.
    fn rescale_rounding_repeats_and_suffixes_match_integer_oracle() {
        for times in [0, 1, 2, 3, 7, 16, 17] {
            for value in [0u16, 1, 2, 3, 15, 16, 17, 32767, 32768, 65534, 65535] {
                for symbol in 0..256 {
                    let mut model = LiteralModel {
                        frequencies: [0; 256],
                        suffixes: [0; 16],
                    };
                    model.frequencies[symbol] = value;
                    model.halve(times);
                    let divisor = 1u64 << times;
                    let expected = ((u64::from(value) + divisor - 1) / divisor) as u16;
                    for i in 0..256 {
                        assert_eq!(model.frequencies[i], if i == symbol { expected } else { 0 });
                    }
                    for group in 0..16 {
                        assert_eq!(
                            model.suffixes[group],
                            if symbol >= group * 16 { expected } else { 0 }
                        );
                    }
                }
            }
        }
        let mut model = LiteralModel {
            frequencies: std::array::from_fn(|i| i as u16),
            suffixes: [0; 16],
        };
        for pass in 1..=17 {
            model.halve(1);
            let expected: [u16; 256] =
                std::array::from_fn(|i| ((i as u64 + (1u64 << pass) - 1) / (1u64 << pass)) as u16);
            assert_eq!(model.frequencies, expected);
            for g in 0..16 {
                assert_eq!(model.suffixes[g], expected[g * 16..].iter().sum());
            }
        }
    }
}
