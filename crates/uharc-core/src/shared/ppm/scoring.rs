//! Owned class-cost arena and distance predictor snapshots.
use super::{encoding_tables::*, state::PpmModel, tables::*};
use crate::{error::CodecError, shared::lzp::reset_vec};
pub(super) const CLASS_CONTEXTS: [usize; 10] = [8, 32, 32, 96, 64, 4, 4, 8, 3, 5];
fn score(frequency: u32, total: u32) -> u32 {
    let key = (frequency << 14)
        .checked_div(total)
        .unwrap_or(16384)
        .min(16384);
    if key == 16384 {
        0
    } else {
        u32::from(PPMS_F154[key as usize])
    }
}
pub(crate) struct CostArena {
    pub freq: Vec<[u16; 256]>,
    total: Vec<u16>,
    escape: Vec<u16>,
    prior: [u16; 256],
    prior_total: u32,
}
impl Default for CostArena {
    fn default() -> Self {
        Self {
            freq: Vec::new(),
            total: Vec::new(),
            escape: Vec::new(),
            prior: [0; 256],
            prior_total: 0,
        }
    }
}
impl CostArena {
    pub fn prepare(&mut self) -> Result<(), CodecError> {
        reset_vec(&mut self.freq, 256, [0; 256])?;
        reset_vec(&mut self.total, 256, 0)?;
        reset_vec(&mut self.escape, 256, 0)?;
        self.prior.fill(0);
        self.prior_total = 0;
        Ok(())
    }
    fn flat(&mut self) {
        self.freq.fill([0; 256]);
        self.total.fill(1);
        self.escape.fill(1);
        self.prior_total = 0;
    }
    pub fn load(&mut self, model: &PpmModel, class: usize) {
        let base = CLS_CTXBASE[class] as usize;
        let count = CLASS_CONTEXTS[class];
        self.freq[..count].copy_from_slice(&model.freq[base..base + count]);
        for row in 0..count {
            self.escape[row] = model.ent_wt[base + row];
            self.total[row] = self.escape[row].wrapping_add(model.cum[base + row][0]);
        }
        self.prior = model.freq[772 + class];
        self.prior_total = model.cum[772 + class][0].into();
    }
    pub fn cost(&self, row: usize, symbol: u8, overridden: bool) -> u32 {
        if overridden {
            return 2048;
        }
        let row = row.min(255);
        let frequency = u32::from(self.freq[row][symbol as usize]);
        let total = u32::from(self.total[row]);
        if frequency != 0 {
            score(frequency, total)
        } else {
            score(
                if self.prior_total != 0 {
                    self.prior[symbol as usize].into()
                } else {
                    8
                },
                if self.prior_total != 0 {
                    self.prior_total
                } else {
                    2048
                },
            ) + score(self.escape[row].into(), total)
        }
    }
    fn feed_escape(&mut self, row: usize, step: u16) {
        self.escape[row] = self.escape[row].wrapping_add(step);
        self.total[row] = self.total[row].wrapping_add(step);
    }
    pub fn feed(&mut self, row: usize, symbol: u8, step: u16) {
        let row = row.min(255);
        let frequency = self.freq[row][symbol as usize];
        let mut total = u32::from(self.total[row]) + u32::from(step);
        self.freq[row][symbol as usize] = frequency.wrapping_add(step);
        if frequency == 0 {
            total += u32::from(step);
            self.escape[row] = self.escape[row].wrapping_add(step);
        }
        self.total[row] = total as u16;
        if total >= 16384 {
            let mut sum = 0u32;
            for f in &mut self.freq[row] {
                *f = ((u32::from(*f) + 1) >> 1) as u16;
                sum += u32::from(*f);
            }
            self.escape[row] = (self.escape[row] >> 2) + 1;
            self.total[row] = (sum + u32::from(self.escape[row])) as u16;
        }
    }
}
#[derive(Clone)]
struct DistanceModel {
    last: [u32; 256],
    counts: [u32; 256],
    age: u32,
    alternate: u32,
    distance: u32,
}
impl Default for DistanceModel {
    fn default() -> Self {
        Self {
            last: [0x80000000; 256],
            counts: [0; 256],
            age: 0,
            alternate: 0,
            distance: 1,
        }
    }
}
impl DistanceModel {
    fn from_model(model: &PpmModel, start: u32) -> Self {
        let mut last = [0; 256];
        for (i, value) in last.iter_mut().enumerate() {
            *value =
                start.wrapping_sub(model.win_pos.wrapping_sub(model.recency[i]) & model.win_mask);
        }
        Self {
            last,
            counts: model.hist,
            age: model.br10,
            alternate: model.br14,
            distance: model.br18,
        }
    }
    fn step(&mut self, data: &ScoreInput<'_>, position: usize, estimate: bool, mask: u32) {
        let symbol = !data.raw[position];
        if symbol == 0 || symbol == 255 {
            return;
        }
        let mut distance = 0;
        for candidate in [symbol, symbol.wrapping_sub(1), symbol.wrapping_add(1)] {
            let d = (position as u32).wrapping_sub(self.last[candidate as usize]) & mask;
            if d < 256 {
                distance = d;
                break;
            }
        }
        if distance != 0 {
            self.counts[distance as usize] += 1;
            if distance != self.distance {
                let at = if estimate && (position - data.start) >= self.distance as usize {
                    data.entry_base() as i64 + (position - data.start) as i64
                        - i64::from(self.distance)
                } else {
                    position as i64 - i64::from(self.distance)
                };
                if !data.read(at) == symbol {
                    self.counts[self.distance as usize] += 1;
                } else {
                    self.age += 2;
                }
                if distance != self.alternate {
                    self.alternate = distance;
                } else if self.counts[self.alternate as usize]
                    >= self.counts[self.distance as usize]
                {
                    self.alternate = self.distance;
                    self.distance = distance;
                }
            }
        }
        self.age += 1;
        if self.age >= 40 {
            for count in &mut self.counts {
                *count >>= 1;
            }
            self.counts[self.distance as usize] += 1;
            if self.distance == 1 && self.counts[1] < 4 {
                self.counts[1] += 1;
            }
            self.age = 0;
        }
        self.last[symbol as usize] = position as u32;
    }
}
pub(crate) struct ScoreInput<'a> {
    pub raw: &'a [u8],
    pub start: usize,
    pub length: usize,
    pub payload: Option<&'a [u8]>,
    pub initial_context: u32,
    pub previous_context: u32,
    pub direction: bool,
    pub model: Option<&'a PpmModel>,
}
impl ScoreInput<'_> {
    fn entry_base(&self) -> usize {
        if self.payload.is_some() {
            (self.start + 256).min(self.raw.len())
        } else {
            self.start + 256
        }
    }
    fn read(&self, position: i64) -> u8 {
        if position < 0 {
            return 255;
        }
        let position = position as usize;
        if let Some(payload) = self.payload
            && position >= self.raw.len()
        {
            return position
                .checked_sub(self.raw.len() + 5)
                .and_then(|p| payload.get(p))
                .copied()
                .unwrap_or(0);
        }
        self.raw.get(position).copied().unwrap_or(255)
    }
    fn complemented_history(&self, position: i64) -> u8 {
        if position < 0 || position as usize >= self.start + self.length {
            255
        } else {
            !self.raw[position as usize]
        }
    }
}
#[derive(Default)]
pub(crate) struct ClassScorer {
    pub arena: CostArena,
    errors: Vec<u8>,
    deltas: Vec<u8>,
    distances: Vec<u32>,
}
impl ClassScorer {
    pub fn prepare(&mut self) -> Result<(), CodecError> {
        self.arena.prepare()?;
        self.errors.clear();
        self.deltas.clear();
        self.distances.clear();
        Ok(())
    }
    pub fn candidate(
        &mut self,
        input: &ScoreInput<'_>,
        class: usize,
        budget: u64,
        flat: bool,
    ) -> Result<u64, CodecError> {
        reset_vec(&mut self.errors, input.length, 0)?;
        let mut direction = input.direction;
        if class == 0 {
            reset_vec(&mut self.deltas, input.length, 0)?;
            reset_vec(&mut self.distances, input.length, 0)?;
            let mut distance = if let Some(model) = input.model {
                DistanceModel::from_model(model, input.start as u32)
            } else {
                let mut state = DistanceModel::default();
                for position in 0..input.start {
                    state.step(input, position, false, 65535);
                }
                state
            };
            for i in 0..input.length {
                self.distances[i] = distance.distance;
                distance.step(
                    input,
                    input.start + i,
                    true,
                    input.model.map_or(65535, |m| m.win_mask),
                );
            }
            for i in 0..input.length {
                let d = self.distances[i].max(1) as usize;
                let lookup = |back: usize| -> u8 {
                    if input.payload.is_some() {
                        if i < back {
                            input.complemented_history((input.start + i) as i64 - back as i64)
                        } else {
                            !input.read(input.entry_base() as i64 + i as i64 - back as i64)
                        }
                    } else if i >= back {
                        !input.read((input.start + i - back + 256) as i64)
                    } else {
                        0
                    }
                };
                let first = lookup(d);
                let second = lookup(d * 2);
                self.deltas[i] = first.wrapping_sub(second);
                self.errors[i] = (!input.raw[input.start + i]).wrapping_sub(first);
            }
        } else {
            let shift = [0, 0, 8, 16, 24][class];
            let mut context = input.previous_context;
            for i in 0..input.length {
                let byte = !input.raw[input.start + i];
                let predicted = (context >> shift) as u8;
                let error = if direction {
                    predicted.wrapping_sub(byte)
                } else {
                    byte.wrapping_sub(predicted)
                };
                if error >= 128 {
                    direction = !direction;
                }
                self.errors[i] = error;
                context = (context << 8) | u32::from(byte);
            }
        }
        if flat {
            self.arena.flat();
        }
        let (mut sum, mut accumulator, mut order, mut context) =
            (0u64, 0u32, 0u32, input.initial_context);
        for i in 0..input.length {
            let error = self.errors[i];
            let mut override_cost = 0;
            let row;
            if class == 0 {
                let delta = self.deltas[i];
                let d = self.distances[i].max(1);
                row = PPM_T2CC[delta as usize];
                context = row;
                if d == 4 {
                    accumulator = (u32::from((delta as i8).unsigned_abs()) + accumulator) >> 1;
                    if accumulator <= 3 {
                        override_cost = (accumulator << 10) + 2048;
                    }
                } else if d > 4 {
                    order = if delta == 0 { order + 3 } else { order >> 1 };
                    if order >= 6 {
                        override_cost = 2048;
                    }
                }
            } else {
                row = context;
                let band = (input.start + i) as u32;
                context = match class {
                    1 => PPM_T6DC[error as usize] + (PPM_T6CC[(context & 15) as usize] << 4),
                    2 => PPM_T6DC[error as usize] + ((band & 1) << 4),
                    3 => PPM_T7DC[error as usize] + ((band % 3) << 5),
                    _ => PPM_T6DC[error as usize] + ((band & 3) << 4),
                };
            }
            let row = (row & 255) as usize;
            sum += u64::from(if override_cost != 0 {
                override_cost
            } else {
                self.arena.cost(row, error, false)
            });
            if sum > budget {
                if self.arena.freq[row][error as usize] == 0 {
                    self.arena.feed_escape(row, 32);
                }
                return Ok(sum);
            }
            self.arena.feed(row, error, 32);
        }
        Ok(sum)
    }
    pub fn select(
        &mut self,
        raw: &[u8],
        length: usize,
        seed: usize,
    ) -> Result<(usize, u64), CodecError> {
        if length == 0 {
            return Ok((0, 0));
        }
        let first = PPM_SEED[seed & 15] as usize;
        let (mut best, mut cost) = (first, u64::from(u32::MAX));
        for class in std::iter::once(first).chain((0..5).filter(|&c| c != first)) {
            let candidate = self.candidate(
                &ScoreInput {
                    raw,
                    start: 0,
                    length,
                    payload: None,
                    initial_context: 0,
                    previous_context: 0,
                    direction: false,
                    model: None,
                },
                class,
                cost,
                true,
            )?;
            if candidate < cost {
                best = class;
                cost = candidate;
            }
        }
        Ok((best, cost))
    }
}
