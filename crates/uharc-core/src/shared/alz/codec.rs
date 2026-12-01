//! Owned ALZ token, literal, match and initialized dictionary models.
use super::{byte_model::ByteModel, multimedia, state::AlzState, transitions::*};
use crate::{error::CodecError, shared::lzp::reset_vec, shared::rangecoder::RangeDecoder};

#[derive(Default)]
pub(crate) struct CodecModel {
    pub state: AlzState,
    pub bytes: ByteModel,
    pub history: Vec<u8>,
    pub mask: u32,
    pub(super) token_class: Vec<[u16; 6]>,
    pub(super) token_history: Vec<u8>,
    pub(super) short_distance: Vec<u16>,
    pub(super) long_distance: Vec<u16>,
    pub(super) low_bit: u16,
    pub(super) lengths: Vec<u16>,
    pub(super) length_predictions: Vec<u8>,
}
impl CodecModel {
    pub fn prepare(&mut self, order: u8) -> Result<(), CodecError> {
        if !(40..=87).contains(&order) {
            return Err(CodecError::UnsupportedOrder(order));
        }
        let size = 1usize << (((order - 40) % 16) + 10);
        self.mask = (size - 1) as u32;
        reset_vec(&mut self.history, size, 0)?;
        reset_vec(&mut self.token_class, 66, AlzTokenSeedNormal)?;
        self.token_class[64..].fill(AlzTokenSeedRepeat);
        reset_vec(&mut self.token_history, 65536, 0)?;
        reset_vec(&mut self.short_distance, 64, 2048)?;
        reset_vec(&mut self.long_distance, 64, 2048)?;
        reset_vec(&mut self.lengths, 8192, 2048)?;
        reset_vec(&mut self.length_predictions, 262144, 0)?;
        self.low_bit = 2048;
        self.state.reset();
        self.bytes.prepare()?;
        Ok(())
    }
    pub fn reset(&mut self) {
        self.state.reset();
        self.history.fill(0);
    }
    pub fn put(&mut self, byte: u8) {
        let s = &mut self.state;
        self.history[(s.window_pos & self.mask) as usize] = byte;
        s.output_pos += 1;
        s.window_pos = (s.window_pos + 1) & self.mask;
        s.rolling_history = (s.rolling_history << 8) | u32::from(byte);
        s.prev_delta = byte.wrapping_sub(s.last_byte);
        s.prev_byte = s.last_byte;
        s.last_byte = byte;
    }
    pub fn previous(&self, distance: u32) -> u8 {
        self.history[(self.state.window_pos.wrapping_sub(distance.max(1)) & self.mask) as usize]
    }
    /// Copy the plain-token path in contiguous spans, retaining sequential
    /// semantics for overlap. Multimedia tokens still update for every byte.
    pub fn copy_plain(&mut self, distance: u32, count: usize) {
        let start = self.state.window_pos as usize;
        let source =
            self.state.window_pos.wrapping_sub(distance.max(1)) as usize & self.mask as usize;
        let mask = self.mask as usize;
        if start + count <= self.history.len() && source + count <= self.history.len() {
            if source + count <= start || start + count <= source {
                self.history.copy_within(source..source + count, start);
            } else {
                for i in 0..count {
                    self.history[start + i] = self.history[source + i];
                }
            }
        } else {
            for i in 0..count {
                self.history[(start + i) & mask] = self.history[(source + i) & mask];
            }
        }
        let s = &mut self.state;
        let last = self.history[(start + count - 1) & mask];
        let previous = if count >= 2 {
            self.history[(start + count - 2) & mask]
        } else {
            s.last_byte
        };
        if count >= 4 {
            s.rolling_history = (u32::from(self.history[(start + count - 4) & mask]) << 24)
                | (u32::from(self.history[(start + count - 3) & mask]) << 16)
                | (u32::from(previous) << 8)
                | u32::from(last);
        } else {
            for i in 0..count {
                s.rolling_history =
                    (s.rolling_history << 8) | u32::from(self.history[(start + i) & mask]);
            }
        }
        s.output_pos += count as u32;
        s.window_pos = (s.window_pos + count as u32) & self.mask;
        s.prev_delta = last.wrapping_sub(previous);
        s.prev_byte = previous;
        s.last_byte = last;
    }
    pub fn side_update(&mut self, byte: u8) {
        if self.state.escape_selector != 0 {
            multimedia::post_update(&mut self.state, byte);
        }
    }
    pub(super) fn token_context(&self) -> (usize, bool, usize) {
        let s = &self.state;
        let key = (s.rolling_history & 65535) as usize;
        if s.repeat_run != 0 {
            return (if s.repeat_run > 2 { 65 } else { 64 }, false, key);
        }
        let mut context = s.literal_mode as usize;
        let probed = context <= 15;
        if probed {
            let history = self.token_history[key];
            if history & 0x38 != 0 {
                context = 32 + (history >> 3) as usize;
            }
        }
        (context.min(63), probed, key)
    }
    pub(super) fn update_token(&mut self, context: usize, token: usize, probed: bool, key: usize) {
        if token == 0 {
            return;
        }
        let row = &mut self.token_class[context];
        for count in &mut row[token + 1..=5] {
            *count += 88;
        }
        self.state.range_model_epoch = self.state.range_model_epoch.wrapping_add(1);
        if row[5] >= 16384 {
            let old = *row;
            for i in 2..=5 {
                row[i] = row[i - 1] + ((old[i] - old[i - 1] + 1) >> 1);
            }
        }
        if probed {
            let previous = self.token_history[key];
            let class = ((token - 1) & 3) as u8;
            self.token_history[key] = if previous >> 6 == class {
                previous + u8::from(previous & 63 != 63)
            } else {
                class << 6
            };
        }
        let index = ((token - 1) << 5) + (self.state.literal_mode & 31) as usize;
        self.state.literal_mode = AlzLiteralModeNext[index];
    }
    pub fn decode_token(&mut self, reader: &mut RangeDecoder<'_>) -> Result<usize, CodecError> {
        let (context, probed, key) = self.token_context();
        let row = self.token_class[context];
        let threshold = reader.threshold(row[5].into())?;
        let token = (0..5)
            .rev()
            .find(|&i| threshold >= u32::from(row[i]))
            .ok_or(CodecError::InvalidData)?;
        reader.remove(row[token].into(), (row[token + 1] - row[token]).into())?;
        self.update_token(context, token, probed, key);
        Ok(token)
    }
    pub fn escape(&mut self, reader: &mut RangeDecoder<'_>) -> Result<(), CodecError> {
        let selector = reader.uniform(11)? as u8;
        self.apply_escape(selector);
        Ok(())
    }
    pub(super) fn apply_escape(&mut self, mut selector: u8) {
        let s = &mut self.state;
        if selector == s.escape_selector {
            s.escape_changed = 0;
            return;
        }
        s.escape_changed = i32::from(selector == 10);
        if selector == 10 {
            for row in 0x200..=0x2ff {
                self.bytes.rescale(row);
            }
            selector = 0;
        }
        s.escape_selector = selector;
        s.side_primary = AlzSelectorPrimaryKind[selector as usize];
        s.side_secondary = AlzSelectorSecondaryBase[selector as usize];
        s.escape_literal_bias = AlzSelectorLiteralBias[selector as usize];
        s.side_dir = 0;
        s.side_bias = 0;
        s.side_mod_count = 0;
        if selector >= 5 {
            s.mm_hist.fill([0; 5]);
            s.mm_coef.fill([0; 5]);
            s.mm_last.fill(0);
            s.mm_delta.fill(0);
            s.mm_acc.fill([0; 11]);
            s.mm_cost5c.fill(0);
            s.mm_cost60.fill(0);
            s.mm_cost64.fill(0);
            s.mm_cost68.fill(0);
            s.mm_counter.fill(0);
            s.mm_global = 0;
            s.mm_global2 = 0;
            s.mm_prev_score = 0;
            s.cand_acc.fill(0);
            s.delta_ring.fill(0);
            s.cand_score.fill(0);
            s.res_bank.fill([0; 257]);
            s.cand_cur = 0;
            s.cand_prev = 0;
            s.cand_best0 = 0;
            s.cand_best1 = 0;
            s.cand_best2 = 2;
            for i in 0..16 {
                s.slot_dir[i] = 0;
                let hash = if i <= 3 { u32::MAX } else { 0 };
                s.slot_hash[i] = hash;
                s.slot_hash74[i] = hash;
                s.slot_hash78[i] = hash;
            }
        }
        s.escape_model_flag = u8::from(selector == 5 || selector == 6);
    }
    pub fn rebuild(&mut self, reader: &mut RangeDecoder<'_>) -> Result<(), CodecError> {
        self.bytes.rebuild();
        for row in &mut self.token_class {
            let old = *row;
            for i in 2..=5 {
                row[i] = row[i - 1] + ((old[i] - old[i - 1] + 1) >> 1);
            }
        }
        self.escape(reader)
    }
    pub fn literal(&mut self, reader: &mut RangeDecoder<'_>) -> Result<u8, CodecError> {
        let s = &mut self.state;
        let (context, escape) = if s.escape_selector == 0 {
            s.bm_side_active = 0;
            let last = s.last_byte as usize;
            if s.escape_changed == 0 {
                (
                    last + if s.last_byte & 0xc0 == s.prev_byte & 0xc0 {
                        256
                    } else {
                        0
                    },
                    (last >> 5) + 0x3f9,
                )
            } else {
                (last + 0x200, 0x401)
            }
        } else {
            s.bm_side_active = 1;
            if self.bytes.predicted.is_some() {
                self.bytes.predicted = self.bytes.predicted.map(|p| {
                    if s.side_dir == 0 {
                        p.wrapping_sub(s.side_bias)
                    } else {
                        s.side_bias.wrapping_sub(p)
                    }
                });
            }
            (
                s.side_secondary as usize,
                0x402 + s.escape_selector as usize,
            )
        };
        let symbol = self.bytes.decode(reader, context, escape, s)?;
        Ok(if s.bm_side_active == 0 {
            symbol
        } else if s.side_dir == 0 {
            s.side_bias.wrapping_add(symbol)
        } else {
            s.side_bias.wrapping_sub(symbol)
        })
    }
    fn distance_slot(
        reader: &mut RangeDecoder<'_>,
        probabilities: &mut [u16],
        transitions: &[u8],
        mut state: usize,
        mut slot: usize,
    ) -> Result<usize, CodecError> {
        for _ in 0..16 {
            if state == 0 {
                return Ok(slot);
            }
            if !reader.adaptive_bit12(&mut probabilities[state], 6)? {
                slot = state;
            }
            state = transitions[2 * state + usize::from(slot > state)] as usize;
        }
        Err(CodecError::InvalidData)
    }
    fn new_distance(&mut self, reader: &mut RangeDecoder<'_>) -> Result<u32, CodecError> {
        let slot = Self::distance_slot(
            reader,
            &mut self.long_distance,
            &AlzFullDistanceNext,
            16,
            44,
        )?;
        let k = slot.checked_sub(1).ok_or(CodecError::InvalidData)?;
        let base = *super::tables::DISTANCE_BASE
            .get(k)
            .ok_or(CodecError::InvalidData)?;
        if base > self.state.output_pos {
            return Err(CodecError::InvalidData);
        }
        if k == 0 {
            return Ok(base);
        }
        let mut span = AlzDistanceSpan[k].min(self.state.output_pos - base + 1);
        let bit = if span >= 4 {
            span >>= 1;
            Some(reader.adaptive_bit12(&mut self.low_bit, 6)?)
        } else {
            None
        };
        let mut extra = 0;
        if span > 0x800 {
            let blocks = ((span - 1) >> 11) + 1;
            let block = reader.uniform(blocks)?;
            extra = block << 11;
            span = if block + 1 == blocks {
                span - extra
            } else {
                0x800
            };
        }
        if span >= 2 {
            extra += reader.uniform(span)?;
        }
        if let Some(bit) = bit {
            extra = extra * 2 + u32::from(bit);
        }
        Ok(base + extra)
    }
    pub fn decode_match(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        token: usize,
    ) -> Result<(u32, usize), CodecError> {
        let (distance, slot) = match token {
            1 => (self.new_distance(reader)?, 11),
            2 => (self.state.recent_distance[0], 0),
            3 => {
                let slot = Self::distance_slot(
                    reader,
                    &mut self.short_distance,
                    &AlzShortDistanceNext,
                    1,
                    11,
                )?;
                (self.state.recent_distance[slot], slot)
            }
            _ => return Err(CodecError::InvalidData),
        };
        // Zero-initialized recent distances mean distance one in UHARC. The
        // initialized ring permits that sentinel even at the start of a stream.
        if distance > self.state.output_pos || distance > self.mask + 1 {
            return Err(CodecError::InvalidData);
        }
        let (class, minimum) = if token == 1 {
            let c = if distance < 0x100 {
                0
            } else if distance < 0x1000 {
                1
            } else if distance < 0x10000 {
                2
            } else if distance < 0x100000 {
                3
            } else {
                4
            };
            (c, c + 3)
        } else {
            (
                if self.state.repeat_run == 0 {
                    5
                } else if self.state.repeat_run > 2 {
                    7
                } else {
                    6
                },
                2,
            )
        };
        let mut prediction = None;
        let (mut first, mut second) = (0, 0);
        if class <= 5 && distance > 1 {
            let p = self.state.window_pos.wrapping_sub(distance) & self.mask;
            let pair = ((self.history[p as usize] as usize) << 8)
                | self.history[((p + 1) & self.mask) as usize] as usize;
            let index = pair + if class == 5 { 65536 } else { 0 };
            first = self.length_predictions[index] as usize;
            second = self.length_predictions[index + 0x20000] as usize;
            self.length_predictions[index + 0x20000] = first as u8;
            prediction = Some(index);
        }
        let mut state = 10;
        let mut count = 0;
        for _ in 0..16 {
            count = state + 1;
            if minimum < count {
                let index = class * 1024
                    + usize::from(state >= first) * 256
                    + usize::from(second <= state) * 512
                    + state;
                if !reader.adaptive_bit12(&mut self.lengths[index], 5)? {
                    count = state;
                }
            }
            state = AlzLengthNext[2 * state + usize::from(state < count)] as usize;
            if state == 0 {
                break;
            }
        }
        if state != 0 || count == 0 || count > 255 {
            return Err(CodecError::InvalidData);
        }
        if let Some(index) = prediction {
            self.length_predictions[index] = count as u8;
        }
        if (distance > 1 || self.state.repeat_run > 1) && slot != 0 {
            self.state.recent_distance.copy_within(..slot, 1);
            self.state.recent_distance[0] = distance;
        }
        Ok((distance, count))
    }
}

#[cfg(test)]
mod copy_tests {
    use super::*;

    #[test]
    fn plain_copy_matches_frozen_period_and_future_byte_state() {
        for capacity in [16usize, 1024, 4096] {
            for window in [0, 1, capacity / 2, capacity - 2, capacity - 1] {
                for distance in [0, 1, 2, 3, 7, 15, capacity / 2, capacity - 1, capacity] {
                    for count in [
                        1usize, 2, 3, 4, 7, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129, 254,
                        255,
                    ] {
                        let initial: Vec<u8> = (0..capacity)
                            .map(|i| (i.wrapping_mul(73) ^ (i >> 3)) as u8)
                            .collect();
                        let mask = capacity - 1;
                        let period = distance.max(1);
                        let source = window.wrapping_sub(period) & mask;
                        // Expected output comes from the immutable initial period,
                        // not from a second expanding-copy implementation.
                        let expected: Vec<u8> = (0..count)
                            .map(|i| initial[(source + i % period) & mask])
                            .collect();
                        let state = AlzState {
                            window_pos: window as u32,
                            output_pos: 12345,
                            rolling_history: 0x81ff02fe,
                            last_byte: 254,
                            prev_byte: 2,
                            prev_delta: 252,
                            repeat_run: 3,
                            range_model_epoch: 81,
                            ..AlzState::default()
                        };
                        let mut actual = CodecModel {
                            history: initial.clone(),
                            mask: mask as u32,
                            state,
                            ..CodecModel::default()
                        };
                        let mut oracle = CodecModel {
                            history: initial,
                            mask: mask as u32,
                            state,
                            ..CodecModel::default()
                        };
                        actual.copy_plain(distance as u32, count);
                        for byte in expected {
                            oracle.put(byte);
                        }
                        assert_eq!(
                            actual.history, oracle.history,
                            "{capacity}/{window}/{distance}/{count}"
                        );
                        assert_eq!(
                            actual.state, oracle.state,
                            "{capacity}/{window}/{distance}/{count}"
                        );
                        // Following literals and matches consume the resulting history.
                        for byte in [0x81, 0, 0xff] {
                            actual.put(byte);
                            oracle.put(byte);
                        }
                        actual.copy_plain(3, 17);
                        for _ in 0..17 {
                            let byte = oracle.previous(3);
                            oracle.put(byte);
                        }
                        assert_eq!(actual.history, oracle.history);
                        assert_eq!(actual.state, oracle.state);
                    }
                }
            }
        }
    }
}
