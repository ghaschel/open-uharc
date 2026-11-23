//! ALZ token emission using the same owned probability model as extraction.
use super::{
    codec::CodecModel,
    paths::{FULL_PATH, LENGTH_PATH, Path, SHORT_PATH},
    tables::DISTANCE_BASE,
    transitions::*,
};
use crate::{error::CodecError, shared::rangecoder::RangeEncoder};

fn bit(
    writer: &mut RangeEncoder,
    probability: &mut u16,
    shift: u32,
    bit: bool,
) -> Result<(), CodecError> {
    let p = u32::from(*probability);
    writer.encode_fixed12(if bit { p } else { 0 }, if bit { 4096 - p } else { p })?;
    *probability = if bit {
        p - (p >> shift)
    } else {
        p + ((4096 - p) >> shift)
    } as u16;
    Ok(())
}
fn slot(
    writer: &mut RangeEncoder,
    probabilities: &mut [u16],
    transitions: &[u8],
    mut state: usize,
    mut selected: usize,
    path: Path,
) -> Result<(), CodecError> {
    for i in 0..path.len {
        let value = (path.bits >> i) & 1 != 0;
        bit(writer, &mut probabilities[state], 6, value)?;
        if !value {
            selected = state;
        }
        state = transitions[2 * state + usize::from(selected > state)] as usize;
    }
    Ok(())
}
fn distance_bucket(distance: u32, limit: u32) -> Option<(usize, u32, u32)> {
    if distance == 0 {
        return None;
    }
    for (k, &base) in DISTANCE_BASE.iter().enumerate() {
        if limit < base {
            continue;
        }
        let span = AlzDistanceSpan[k].min(limit - base + 1);
        if distance >= base && distance < base + span {
            // Odd truncated spans omit their last even/odd pair in the wire alphabet.
            let extra = distance - base;
            if k != 0 && span >= 4 && (extra >> 1) >= (span >> 1) {
                return None;
            }
            return Some((k, base, span));
        }
    }
    None
}
fn length_class(token: usize, distance: u32, repeat: u32) -> (usize, usize) {
    if token == 1 {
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
            if repeat == 0 {
                5
            } else if repeat > 2 {
                7
            } else {
                6
            },
            2,
        )
    }
}
impl CodecModel {
    pub fn encode_token(
        &mut self,
        writer: &mut RangeEncoder,
        token: usize,
    ) -> Result<(), CodecError> {
        let (context, probed, key) = self.token_context();
        let row = self.token_class[context];
        writer.encode(
            row[token].into(),
            (row[token + 1] - row[token]).into(),
            row[5].into(),
        )?;
        self.update_token(context, token, probed, key);
        Ok(())
    }
    pub fn encode_escape(
        &mut self,
        writer: &mut RangeEncoder,
        selector: u8,
    ) -> Result<(), CodecError> {
        writer.encode(selector.into(), 1, 11)?;
        self.apply_escape(selector);
        Ok(())
    }
    pub fn rebuild_for_encode(&mut self) {
        self.bytes.rebuild();
        for row in &mut self.token_class {
            let old = *row;
            for i in 2..=5 {
                row[i] = row[i - 1] + ((old[i] - old[i - 1] + 1) >> 1);
            }
        }
    }
    pub fn encode_literal(
        &mut self,
        writer: &mut RangeEncoder,
        byte: u8,
    ) -> Result<(), CodecError> {
        let s = &mut self.state;
        let (context, escape, symbol) = if s.escape_selector == 0 {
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
                    byte,
                )
            } else {
                (last + 0x200, 0x401, byte)
            }
        } else {
            s.bm_side_active = 1;
            self.bytes.predicted = self.bytes.predicted.map(|p| {
                if s.side_dir == 0 {
                    p.wrapping_sub(s.side_bias)
                } else {
                    s.side_bias.wrapping_sub(p)
                }
            });
            let symbol = if s.side_dir == 0 {
                byte.wrapping_sub(s.side_bias)
            } else {
                s.side_bias.wrapping_sub(byte)
            };
            (
                s.side_secondary as usize,
                0x402 + s.escape_selector as usize,
                symbol,
            )
        };
        self.bytes.encode(writer, context, escape, symbol, s)?;
        self.bytes.predicted = None;
        self.put(byte);
        self.side_update(byte);
        self.state.repeat_run = 0;
        Ok(())
    }
    pub fn can_encode_match(&self, token: usize, distance: u32, count: usize) -> bool {
        if distance == 0
            || distance > self.state.output_pos
            || distance > self.mask
            || count == 0
            || count > 255
        {
            return false;
        }
        let valid_distance = match token {
            1 => distance_bucket(distance, self.state.output_pos)
                .is_some_and(|(k, _, _)| FULL_PATH[k + 1].is_some()),
            2 => self.state.recent_distance[0] == distance,
            3 => self.recent_slot(distance).is_some(),
            _ => false,
        };
        valid_distance
            && LENGTH_PATH[length_class(token, distance, self.state.repeat_run).1][count].is_some()
    }
    fn recent_slot(&self, distance: u32) -> Option<usize> {
        (1..12).find(|&i| {
            self.state.recent_distance[i] == distance && distance != 0 && SHORT_PATH[i].is_some()
        })
    }
    pub fn encode_match(
        &mut self,
        writer: &mut RangeEncoder,
        token: usize,
        distance: u32,
        count: usize,
    ) -> Result<(), CodecError> {
        if !self.can_encode_match(token, distance, count) {
            return Err(CodecError::InvalidData);
        }
        let recent;
        if token == 1 {
            let (k, base, mut span) =
                distance_bucket(distance, self.state.output_pos).ok_or(CodecError::InvalidData)?;
            slot(
                writer,
                &mut self.long_distance,
                &AlzFullDistanceNext,
                16,
                44,
                FULL_PATH[k + 1].ok_or(CodecError::InvalidData)?,
            )?;
            if k != 0 {
                let mut extra = distance - base;
                if span >= 4 {
                    bit(writer, &mut self.low_bit, 6, extra & 1 != 0)?;
                    extra >>= 1;
                    span >>= 1;
                }
                if span > 0x800 {
                    let blocks = ((span - 1) >> 11) + 1;
                    let block = extra >> 11;
                    writer.encode(block, 1, blocks)?;
                    extra -= block << 11;
                    span = if block + 1 == blocks {
                        span - (block << 11)
                    } else {
                        0x800
                    };
                }
                if span >= 2 {
                    writer.encode(extra, 1, span)?;
                }
            }
            recent = 11;
        } else if token == 2 {
            recent = 0;
        } else {
            recent = self.recent_slot(distance).ok_or(CodecError::InvalidData)?;
            slot(
                writer,
                &mut self.short_distance,
                &AlzShortDistanceNext,
                1,
                11,
                SHORT_PATH[recent].ok_or(CodecError::InvalidData)?,
            )?;
        }
        let (class, minimum) = length_class(token, distance, self.state.repeat_run);
        let path = LENGTH_PATH[minimum][count].ok_or(CodecError::InvalidData)?;
        let mut prediction = None;
        let (mut first, mut second) = (0, 0);
        if class <= 5 && distance > 1 {
            let start = self.state.window_pos.wrapping_sub(distance) & self.mask;
            let pair = ((self.history[start as usize] as usize) << 8)
                | self.history[((start + 1) & self.mask) as usize] as usize;
            let index = pair + if class == 5 { 65536 } else { 0 };
            first = self.length_predictions[index] as usize;
            second = self.length_predictions[index + 0x20000] as usize;
            self.length_predictions[index + 0x20000] = first as u8;
            prediction = Some(index);
        }
        let mut state = 10;
        let mut bit_index = 0;
        while state != 0 {
            let mut branch = true;
            if minimum < state + 1 {
                branch = (path.bits >> bit_index) & 1 != 0;
                bit_index += 1;
                let index = class * 1024
                    + usize::from(state >= first) * 256
                    + usize::from(second <= state) * 512
                    + state;
                bit(writer, &mut self.lengths[index], 5, branch)?;
            }
            state = AlzLengthNext[2 * state + usize::from(branch)] as usize;
        }
        if let Some(index) = prediction {
            self.length_predictions[index] = count as u8;
        }
        if (distance > 1 || self.state.repeat_run > 1) && recent != 0 {
            self.state.recent_distance.copy_within(..recent, 1);
            self.state.recent_distance[0] = distance;
        }
        Ok(())
    }
    pub fn commit_match(&mut self, distance: u32, count: usize) {
        let before = self.state.window_pos;
        if self.state.escape_selector == 0 {
            self.copy_plain(distance, count);
        } else {
            for _ in 0..count {
                let byte = self.previous(distance);
                self.put(byte);
                self.side_update(byte);
            }
        }
        self.state.match_flag_byte = u8::from(count != 255);
        if count != 255 {
            let tail = before.wrapping_sub(distance).wrapping_add(count as u32) & self.mask;
            self.state.last_match_tail = self.history[tail as usize];
            self.bytes.predicted = Some(self.state.last_match_tail);
            self.state.repeat_run = 0;
        } else {
            self.bytes.predicted = None;
            self.state.repeat_run = self.state.repeat_run.wrapping_add(1);
        }
    }
}
