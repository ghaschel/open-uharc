//! Symbol history, adaptive distances and byte-group prediction.
use super::{predictor::Predictor, tables::*};
use crate::error::CodecError;
pub(super) struct History {
    pub words: [u32; 3],
    pub position: u32,
    pub group: u8,
    pub phase: usize,
    pub prediction: u8,
    pub negative: bool,
    pub context: usize,
    pub raw: bool,
    pub alternate: u8,
    pub distance: u32,
    pub best_distance: u32,
    previous_distance: [u8; 256],
    next_distance: [u8; 256],
    pub distance_sum: u32,
    pub distances: [u32; 256],
    pub last_seen: [u32; 256],
    parity_classes: [u8; 2],
    parity_ff: [u8; 2],
    predictor: Predictor,
    rgb_hot: bool,
    rgb_slot: usize,
    rgb_saved_negative: bool,
    rgb_streak: u32,
    rgb_predictions: [u8; 6],
    rgb_counts: [u32; 6],
}
impl Default for History {
    fn default() -> Self {
        Self {
            words: [0; 3],
            position: 0,
            group: 0,
            phase: 0,
            prediction: 0,
            negative: false,
            context: 0,
            raw: false,
            alternate: 0,
            distance: 1,
            best_distance: 1,
            previous_distance: [0; 256],
            next_distance: [0; 256],
            distance_sum: 0,
            distances: [0; 256],
            last_seen: [0; 256],
            parity_classes: [0; 2],
            parity_ff: [0; 2],
            predictor: Predictor::default(),
            rgb_hot: false,
            rgb_slot: 0,
            rgb_saved_negative: false,
            rgb_streak: 0,
            rgb_predictions: [0; 6],
            rgb_counts: [0; 6],
        }
    }
}
impl History {
    pub fn reset_block(&mut self) {
        self.distance = 1;
        self.best_distance = 1;
        self.previous_distance = std::array::from_fn(|i| (i as u8).saturating_sub(1));
        self.next_distance = std::array::from_fn(|i| (i as u8).wrapping_add(1));
        self.next_distance[0] = 0;
        self.distance_sum = 0;
        self.distances.fill(0);
        self.last_seen.fill(u32::MAX);
    }
    pub fn select_group(&mut self, group: u8) -> Result<(), CodecError> {
        if group >= 10 {
            return Err(CodecError::InvalidData);
        }
        if group != self.group {
            self.group = group;
            self.context = GROUP_CONTEXT[group as usize] as usize;
            self.negative = false;
            self.prediction = 0;
            self.phase = 0;
            if group > 4 {
                self.predictor.reset()?;
            }
        }
        Ok(())
    }
    pub fn shift(&mut self, symbol: u8) {
        self.words[2] = (self.words[2] << 8) | (self.words[1] >> 24);
        self.words[1] = (self.words[1] << 8) | (self.words[0] >> 24);
        self.words[0] = (self.words[0] << 8) | u32::from(symbol);
    }
    pub fn update(
        &mut self,
        symbol: u8,
        observe: bool,
        dictionary: &[u8],
        cursor: usize,
    ) -> Result<(), CodecError> {
        if !dictionary.len().is_power_of_two() || cursor >= dictionary.len() {
            return Err(CodecError::InvalidData);
        }
        let mask = dictionary.len() - 1;
        if observe {
            let parity = self.position as usize & 1;
            self.parity_classes[parity] = (self.parity_classes[parity] << 1) & 15;
            self.parity_ff[parity] = (self.parity_ff[parity] << 1) & 15;
            self.alternate = 0;
            if symbol >= 128 {
                if symbol == 255 {
                    self.parity_ff[parity] += 1;
                    if self.parity_classes[parity ^ 1] == 15 && self.parity_ff[parity] == 15 {
                        self.alternate = 2;
                    }
                } else if symbol <= 223 || (242..=246).contains(&symbol) {
                    self.parity_classes[parity] += 1;
                    if self.parity_ff[parity ^ 1] == 15 && self.parity_classes[parity] == 15 {
                        self.alternate = 1;
                    }
                }
            }
        }
        if symbol != 0 && symbol != 255 {
            let mut distance = cursor.wrapping_sub(self.last_seen[symbol as usize] as usize) & mask;
            if distance >= 256 {
                distance = cursor.wrapping_sub(self.last_seen[symbol as usize - 1] as usize) & mask;
                if distance >= 256 {
                    distance =
                        cursor.wrapping_sub(self.last_seen[symbol as usize + 1] as usize) & mask;
                }
            }
            if distance != 0 && distance < 256 {
                self.distances[distance] = self.distances[distance].wrapping_add(1);
                if distance != self.best_distance as usize {
                    let mut previous = self.previous_distance[distance] as usize;
                    // Match the original ordered distance updates with bounded indices.
                    for step in 0..256 {
                        if self.distances[distance] < self.distances[previous] {
                            break;
                        }
                        self.previous_distance[distance] = self.previous_distance[previous];
                        self.next_distance[previous] = self.next_distance[distance];
                        self.previous_distance[previous] = distance as u8;
                        self.next_distance[distance] = previous as u8;
                        previous = self.previous_distance[distance] as usize;
                        if previous == 0 {
                            self.best_distance = distance as u32;
                            if distance > 1 {
                                self.distance = distance as u32;
                            }
                            break;
                        }
                        if step == 255 {
                            return Err(CodecError::InvalidData);
                        }
                    }
                }
                self.distance_sum += 1;
                if self.distance_sum > 256 {
                    self.distance_sum = 0;
                    for count in &mut self.distances {
                        *count >>= 1;
                        self.distance_sum += *count;
                    }
                }
            }
            self.last_seen[symbol as usize] = cursor as u32;
        }
        if self.group != 0 {
            let mut delta = symbol.wrapping_sub(self.prediction);
            if self.negative {
                delta = delta.wrapping_neg();
            }
            if delta >= 128 {
                self.negative = !self.negative;
            }
            self.context = match self.group {
                1 => {
                    0x203
                        + 16 * DELTA_CONTEXT[(self.context - 0x203) & 15] as usize
                        + DELTA_CLASS[delta as usize] as usize
                }
                2 => 0x223 + 16 * self.phase + DELTA_CLASS[delta as usize] as usize,
                3 => {
                    if self.rgb_hot {
                        delta = symbol.wrapping_sub((self.words[0] >> 16) as u8);
                        self.negative = self.rgb_saved_negative;
                        if self.negative {
                            delta = delta.wrapping_neg();
                        }
                        if delta >= 128 {
                            self.negative = !self.negative;
                        }
                    }
                    if symbol == self.rgb_predictions[self.rgb_slot] {
                        self.rgb_counts[self.rgb_slot] =
                            self.rgb_counts[self.rgb_slot].wrapping_add(1);
                    } else {
                        self.rgb_counts[self.rgb_slot] >>= 1;
                    }
                    0x243 + 32 * self.phase + COLOR_CLASS[delta as usize] as usize
                }
                4 => 0x2a3 + 16 * self.phase + DELTA_CLASS[delta as usize] as usize,
                _ => {
                    self.predictor.train(
                        self.group as usize,
                        self.phase,
                        self.position,
                        symbol,
                        delta,
                        self.negative,
                    );
                    self.context
                }
            };
        }
        self.position = self.position.wrapping_add(1);
        if self.raw || !(4..=6).contains(&symbol) || self.words[0] as u8 != 223 {
            self.shift(if !self.raw && (4..=6).contains(&symbol) {
                223
            } else {
                symbol
            });
        }
        if self.group != 0 {
            let old_phase = self.phase;
            self.phase = self.position as usize % GROUP_WIDTH[self.group as usize] as usize;
            self.prediction = (self.words[0] >> (GROUP_SHIFT[self.group as usize] & 31)) as u8;
            if self.group == 3 {
                self.rgb_slot = self.position as usize % 6;
                let hot = self.rgb_counts[self.rgb_slot] > 8;
                self.rgb_predictions[self.rgb_slot] = self
                    .prediction
                    .wrapping_add((self.words[0] as u8).wrapping_sub((self.words[0] >> 24) as u8));
                self.rgb_hot = hot && self.rgb_streak < 5;
                if self.rgb_hot {
                    self.rgb_saved_negative = self.negative;
                    self.negative = false;
                    self.context = (old_phase << 5) + 0x253;
                    self.prediction = self.rgb_predictions[self.rgb_slot];
                }
                self.rgb_streak = if hot {
                    self.rgb_streak.wrapping_add(1)
                } else {
                    0
                };
            } else if self.group >= 5 {
                let (prediction, context, direction) =
                    self.predictor
                        .predict(self.group as usize, self.phase, self.position);
                self.prediction = prediction;
                self.context = context;
                if let Some(negative) = direction {
                    self.negative = negative;
                }
            }
        }
        Ok(())
    }
}
