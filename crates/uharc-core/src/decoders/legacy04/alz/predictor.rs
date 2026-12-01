//! Independent channel predictors and adaptive period/cost histories.
use super::tables::*;
#[derive(Clone, Copy, Default)]
struct Channel {
    differences: [i32; 5],
    coefficients: [i32; 5],
    last: i32,
    delta: i32,
    errors: [u32; 11],
    costs: [u32; 2],
    decay: [u32; 2],
    count: u32,
    history: [u32; 3],
}
impl Channel {
    fn reset(&mut self) {
        *self = Self {
            history: [u32::MAX; 3],
            ..Self::default()
        };
    }
    fn measure(&mut self, error: i32, extra: i32) {
        self.errors[0] = self.errors[0].wrapping_add(fold(error));
        for i in 0..5 {
            let delta = if i == 4 { extra } else { self.differences[i] };
            self.errors[1 + i * 2] =
                self.errors[1 + i * 2].wrapping_add(fold(error.wrapping_sub(delta)));
            self.errors[2 + i * 2] =
                self.errors[2 + i * 2].wrapping_add(fold(error.wrapping_add(delta)));
        }
    }
    fn adapt(&mut self) {
        let mut choice = 0;
        for i in 1..11 {
            if self.errors[i] < self.errors[choice] {
                choice = i;
            }
        }
        self.errors.fill(0);
        if choice != 0 {
            let index = (choice - 1) / 2;
            let bound = if index == 4 {
                self.coefficients[3]
            } else {
                self.coefficients[index]
            };
            if choice & 1 == 1 {
                if bound > -32 {
                    self.coefficients[index] = self.coefficients[index].wrapping_sub(1);
                }
            } else if bound < 32 {
                self.coefficients[index] = self.coefficients[index].wrapping_add(1);
            }
        }
        if self.count & 255 == 0 {
            for i in 0..2 {
                self.costs[i] = self.costs[i].wrapping_sub(self.decay[i]);
                self.decay[i] = self.costs[i];
            }
        }
    }
    fn predict(&mut self, extra: i32) -> i32 {
        self.differences[3] = self.differences[2];
        self.differences[2] = self.differences[1];
        self.differences[1] = self.delta.wrapping_sub(self.differences[0]);
        self.differences[0] = self.delta;
        let mut sum = self.last.wrapping_mul(16);
        for i in 0..4 {
            sum = sum.wrapping_add(self.differences[i].wrapping_mul(self.coefficients[i]));
        }
        sum = sum.wrapping_add(extra.wrapping_mul(self.coefficients[4]));
        sum / 16
    }
}
fn fold(value: i32) -> u32 {
    let value = value as u32 & 4095;
    if value & 2048 != 0 {
        4096 - value
    } else {
        value
    }
}
fn signed_delta(a: i32, b: i32) -> i32 {
    (a as u8).wrapping_sub(b as u8) as i8 as i32
}
pub(in crate::decoders::legacy04) struct Predictor {
    channels: [Channel; 4],
    predictions: [i32; 6],
    deltas: [i32; 128],
    period_cost: [u32; 124],
    cost_windows: Vec<[i32; 257]>,
    order: usize,
    stable_period: usize,
    quick_period: usize,
    last: i32,
    previous: i32,
    inter_delta: i32,
    saved_delta: i32,
    directions: [bool; 4],
}
impl Default for Predictor {
    fn default() -> Self {
        Self {
            channels: [Channel::default(); 4],
            predictions: [0; 6],
            deltas: [0; 128],
            period_cost: [0; 124],
            cost_windows: Vec::new(),
            order: 0,
            stable_period: 0,
            quick_period: 2,
            last: 0,
            previous: 0,
            inter_delta: 0,
            saved_delta: 0,
            directions: [false; 4],
        }
    }
}
impl Predictor {
    pub fn reset(&mut self) -> Result<(), crate::error::CodecError> {
        self.cost_windows
            .try_reserve(6usize.saturating_sub(self.cost_windows.len()))
            .map_err(|_| crate::error::CodecError::AllocationFailed)?;
        self.cost_windows.resize(6, [0; 257]);
        self.cost_windows.fill([0; 257]);
        for channel in &mut self.channels {
            channel.reset();
        }
        self.predictions.fill(0);
        self.deltas.fill(0);
        self.period_cost.fill(0);
        self.order = 0;
        self.stable_period = 0;
        self.quick_period = 2;
        self.last = 0;
        self.previous = 0;
        self.inter_delta = 0;
        self.saved_delta = 0;
        self.directions.fill(false);
        Ok(())
    }
    pub fn train(
        &mut self,
        group: usize,
        phase: usize,
        position: u32,
        symbol: u8,
        delta: u8,
        negative: bool,
    ) {
        let biased = if group == 5 || group == 7 {
            i32::from(symbol) - 128
        } else {
            symbol as i8 as i32
        };
        if group >= 7 {
            let channel = &mut self.channels[phase];
            self.directions[phase] = negative;
            let error = signed_delta(self.predictions[0], biased) * 16;
            channel.measure(error, self.inter_delta);
            channel.costs[0] = channel.costs[0].wrapping_add(u32::from(
                T433140[(self.predictions[0] as u8).wrapping_sub(biased as u8) as usize],
            ));
            channel.costs[1] = channel.costs[1].wrapping_add(u32::from(
                T433140[(channel.last as u8).wrapping_sub(biased as u8) as usize],
            ));
            channel.delta = signed_delta(biased, channel.last);
            self.inter_delta = channel.delta;
            channel.count = channel.count.wrapping_add(1);
            channel.last = biased;
            if channel.count & 15 == 0 {
                channel.adapt();
            }
            if group == 9 {
                std::mem::swap(&mut self.inter_delta, &mut self.saved_delta);
            }
            channel.history[0] = (channel.history[0] << 8).wrapping_add(u32::from(delta));
            if group == 7 {
                channel.history[1] =
                    (channel.history[1] << 8).wrapping_add(u32::from(T432540[delta as usize]));
                channel.history[2] =
                    (channel.history[2] << 8).wrapping_add(u32::from(T432D40[delta as usize]));
            }
            return;
        }
        let next = biased.wrapping_sub(self.last);
        let channel = &mut self.channels[0];
        let error = signed_delta(self.predictions[3], biased) * 16;
        channel.measure(error, channel.differences[4]);
        channel.delta = signed_delta(biased, channel.last);
        channel.count = channel.count.wrapping_add(1);
        channel.last = biased;
        if channel.count & 15 == 0 {
            channel.adapt();
        }
        let position = position as usize;
        self.deltas[position & 127] = next;
        if position & [127, 127, 127, 127, 7, 3][self.order] == 0 {
            let mut best = 65535;
            self.stable_period = 2;
            self.quick_period = 2;
            for period in 2..124 {
                let mut cost = 0u32;
                for back in 0..3 {
                    let a = position.wrapping_sub(back);
                    cost += fold(
                        self.deltas[a & 127]
                            .wrapping_sub(self.deltas[a.wrapping_sub(period) & 127]),
                    );
                }
                self.period_cost[period] = cost.wrapping_add((13 * self.period_cost[period]) >> 4);
                if self.period_cost[period] < self.period_cost[self.stable_period] {
                    self.stable_period = period;
                }
                if cost < best {
                    best = cost;
                    self.quick_period = period;
                }
            }
        }
        self.order = 0;
        for order in 0..6 {
            let difference =
                if order < 4 { biased } else { next }.wrapping_sub(self.predictions[order]);
            let row = &mut self.cost_windows[order];
            row[256] = row[256].wrapping_sub(row[position & 255]);
            let cost = i32::from(T431940[difference as usize & 511]);
            row[position & 255] = cost;
            row[256] = row[256].wrapping_add(cost);
            if row[256] < self.cost_windows[self.order][256] {
                self.order = order;
            }
        }
        self.previous = self.last;
        self.last = biased;
        let channel = &mut self.channels[0];
        channel.history[0] = (channel.history[0] << 8).wrapping_add(u32::from(delta));
        channel.history[1] =
            (channel.history[1] << 8).wrapping_add(u32::from(T432140[delta as usize]));
        channel.history[2] =
            (channel.history[2] << 8).wrapping_add(u32::from(T432940[delta as usize]));
    }
    pub fn predict(
        &mut self,
        group: usize,
        phase: usize,
        position: u32,
    ) -> (u8, usize, Option<bool>) {
        if group >= 7 {
            let channel = &mut self.channels[phase];
            let predicted = channel.predict(self.inter_delta);
            self.predictions[0] = predicted;
            let mut byte = if channel.costs[0] <= channel.costs[1] {
                predicted
            } else {
                channel.last
            } as u8;
            let context = if group == 7 {
                byte = byte.wrapping_add(128);
                phase
                    + 1001
                    + if channel.history[0] == 0 {
                        2
                    } else if channel.history[1] == 0 {
                        4
                    } else if channel.history[2] == 0 {
                        6
                    } else {
                        0
                    }
            } else if group == 8 {
                1009 + if channel.history[0] != 0 { phase } else { 2 }
            } else {
                1012 + if channel.history[0] != 0 { phase } else { 4 }
            };
            return (byte, context, Some(self.directions[phase]));
        }
        let channel = &mut self.channels[0];
        let position = position as usize;
        let delta = self.deltas[position.wrapping_sub(self.stable_period) & 127];
        self.predictions[0] = 0;
        self.predictions[1] = self.last;
        self.predictions[2] = self.last.wrapping_mul(2).wrapping_sub(self.previous);
        channel.differences[4] = delta;
        self.predictions[3] = channel.predict(delta);
        self.predictions[4] = delta;
        self.predictions[5] = self.deltas[position.wrapping_sub(self.quick_period) & 127];
        let mut byte = self.predictions[self.order] as u8;
        if self.order >= 4 {
            byte = byte.wrapping_add(self.last as u8);
        }
        if group == 5 {
            byte = byte.wrapping_add(128);
        }
        let context = if group == 5 { 993 } else { 997 }
            + if channel.history[0] == 0 {
                1
            } else if channel.history[1] == 0 {
                2
            } else if channel.history[2] == 0 {
                3
            } else {
                0
            };
        (byte, context, None)
    }
}

#[cfg(test)]
mod prediction_arithmetic_tests {
    use super::*;
    #[test]
    fn channel_prediction_wraps_and_preserves_complete_state_per_symbol() {
        let mut channels = [Channel::default(); 4];
        let mut random = 0x9e3779b9_u32;
        let mut next = || {
            random ^= random << 13;
            random ^= random >> 17;
            random ^= random << 5;
            random as i32
        };
        for step in 0..8192 {
            let channel = &mut channels[step % 4];
            channel.last = if step % 7 == 0 { i32::MIN } else { next() };
            channel.delta = if step % 11 == 0 { i32::MAX } else { next() };
            channel.coefficients = std::array::from_fn(|_| next());
            channel.errors = [step as u32; 11];
            channel.count = (step as u32).wrapping_sub(4096);
            let extra = next();
            let mut expected = *channel;
            expected.differences = [
                channel.delta,
                (i64::from(channel.delta) - i64::from(channel.differences[0])) as i32,
                channel.differences[1],
                channel.differences[2],
                channel.differences[4],
            ];
            let terms = [
                expected.differences[0],
                expected.differences[1],
                expected.differences[2],
                expected.differences[3],
                extra,
            ];
            let wide = i128::from(channel.last) * 16
                + terms
                    .iter()
                    .zip(channel.coefficients)
                    .map(|(&x, c)| i128::from(x) * i128::from(c))
                    .sum::<i128>();
            assert_eq!(channel.predict(extra), (wide as i32) / 16, "step={step}");
            assert_eq!(
                channel.differences, expected.differences,
                "differences step={step}"
            );
            assert_eq!(
                channel.coefficients, expected.coefficients,
                "coefficients step={step}"
            );
            assert_eq!(channel.last, expected.last, "last step={step}");
            assert_eq!(channel.delta, expected.delta, "delta step={step}");
            assert_eq!(channel.errors, expected.errors, "errors step={step}");
            assert_eq!(channel.costs, expected.costs, "costs step={step}");
            assert_eq!(channel.decay, expected.decay, "decay step={step}");
            assert_eq!(channel.count, expected.count, "count step={step}");
            assert_eq!(channel.history, expected.history, "history step={step}");
        }
    }
}

#[cfg(test)]
mod error_accumulation_tests {
    use super::*;
    fn distance(v: i64) -> u32 {
        let x = v.rem_euclid(4096);
        x.min(4096 - x) as u32
    }
    #[test]
    fn complete_legacy_error_state_preserves_wrap_and_first_minimum() {
        let mut actual = Channel {
            count: u32::MAX - 31,
            errors: [u32::MAX - 1023; 11],
            costs: [u32::MAX - 31; 2],
            decay: [31337; 2],
            ..Default::default()
        };
        let mut random = 0x9e3779b9_u32;
        for step in 0..8192 {
            random ^= random << 13;
            random ^= random >> 17;
            random ^= random << 5;
            actual.differences = std::array::from_fn(|i| random.rotate_left(i as u32 * 5) as i32);
            let extra = random.rotate_right(13) as i32;
            let error = random as i32;
            let mut expected = actual;
            expected.errors[0] = ((u64::from(expected.errors[0])
                + u64::from(distance(i64::from(error))))
                & 0xffff_ffff) as u32;
            for i in 0..5 {
                let h = if i == 4 { extra } else { actual.differences[i] };
                for (j, term) in [
                    (i * 2 + 1, i64::from(error) - i64::from(h)),
                    (i * 2 + 2, i64::from(error) + i64::from(h)),
                ] {
                    expected.errors[j] = ((u64::from(expected.errors[j])
                        + u64::from(distance(term)))
                        & 0xffff_ffff) as u32;
                }
            }
            actual.measure(error, extra);
            assert_eq!(
                actual.differences, expected.differences,
                "differences step={step}"
            );
            assert_eq!(
                actual.coefficients, expected.coefficients,
                "coefficients step={step}"
            );
            assert_eq!(actual.last, expected.last, "last step={step}");
            assert_eq!(actual.delta, expected.delta, "delta step={step}");
            assert_eq!(actual.errors, expected.errors, "errors step={step}");
            assert_eq!(actual.costs, expected.costs, "costs step={step}");
            assert_eq!(actual.decay, expected.decay, "decay step={step}");
            assert_eq!(actual.count, expected.count, "count step={step}");
            assert_eq!(actual.history, expected.history, "history step={step}");
            actual.count = actual.count.wrapping_add(1);
            expected.count = actual.count;
            if actual.count & 15 == 0 {
                if step % 256 == 31 {
                    actual.errors = [7; 11];
                    expected.errors = [7; 11];
                }
                let choice = expected
                    .errors
                    .iter()
                    .enumerate()
                    .min_by_key(|&(i, v)| (*v, i))
                    .unwrap()
                    .0;
                if choice != 0 {
                    let index = (choice - 1) / 2;
                    let bound = expected.coefficients[if index == 4 { 3 } else { index }];
                    if choice % 2 == 1 && bound > -32 {
                        expected.coefficients[index] =
                            (i64::from(expected.coefficients[index]) - 1) as i32;
                    } else if choice % 2 == 0 && bound < 32 {
                        expected.coefficients[index] =
                            (i64::from(expected.coefficients[index]) + 1) as i32;
                    }
                }
                expected.errors = [0; 11];
                if expected.count & 255 == 0 {
                    for i in 0..2 {
                        expected.costs[i] =
                            (i64::from(expected.costs[i]) - i64::from(expected.decay[i])) as u32;
                        expected.decay[i] = expected.costs[i];
                    }
                }
                actual.adapt();
                assert_eq!(
                    actual.differences, expected.differences,
                    "differences step={step}"
                );
                assert_eq!(
                    actual.coefficients, expected.coefficients,
                    "coefficients step={step}"
                );
                assert_eq!(actual.last, expected.last, "last step={step}");
                assert_eq!(actual.delta, expected.delta, "delta step={step}");
                assert_eq!(actual.errors, expected.errors, "errors step={step}");
                assert_eq!(actual.costs, expected.costs, "costs step={step}");
                assert_eq!(actual.decay, expected.decay, "decay step={step}");
                assert_eq!(actual.count, expected.count, "count step={step}");
                assert_eq!(actual.history, expected.history, "history step={step}");
            }
        }
    }
}
