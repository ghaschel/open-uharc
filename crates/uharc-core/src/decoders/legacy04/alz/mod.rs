//! Legacy ALZ decoding with owned byte models, predictors and dictionary history.
mod model;
pub(super) mod predictor;
mod tables;
use crate::{error::CodecError, shared::rangecoder::RangeDecoder};
use model::{LiteralModel, rescale_decision};
use predictor::Predictor;
use tables::*;
#[derive(Default)]
struct Side {
    context: usize,
    rate: u32,
    shift: u32,
    negative: bool,
    predicted: u8,
    phase: usize,
    crossover: bool,
    slot: usize,
    saved_negative: bool,
    candidates: [u8; 6],
    repeats: [u32; 6],
    cross_count: u32,
}
pub(super) struct Alz {
    model: LiteralModel,
    predictor: Predictor,
    dictionary: Vec<u8>,
    last_context: Vec<u8>,
    lengths: Vec<u8>,
    confidence: Vec<u8>,
    decisions: Vec<[u16; 6]>,
    position: u32,
    window: usize,
    history: u32,
    mru: [u32; 12],
    distance: u32,
    distance_probability: u16,
    token: usize,
    mru_slot: usize,
    repeat: u32,
    decision_state: usize,
    last_decision: Option<usize>,
    group: usize,
    reset_selector: bool,
    side: Side,
    prices: Vec<u32>,
    price_cursor: usize,
    price_total: u32,
    direct_cost: u32,
    fallback_cost: u32,
}
impl Default for Alz {
    fn default() -> Self {
        Self {
            model: LiteralModel::default(),
            predictor: Predictor::default(),
            dictionary: Vec::new(),
            last_context: Vec::new(),
            lengths: Vec::new(),
            confidence: Vec::new(),
            decisions: Vec::new(),
            position: 0,
            window: 0,
            history: 0,
            mru: [u32::MAX; 12],
            distance: u32::MAX,
            distance_probability: 2048,
            token: 1,
            mru_slot: 255,
            repeat: 0,
            decision_state: 0,
            last_decision: None,
            group: 0,
            reset_selector: false,
            side: Side::default(),
            prices: Vec::new(),
            price_cursor: 255,
            price_total: 9547200,
            direct_cost: 0,
            fallback_cost: 0,
        }
    }
}
impl Alz {
    fn prepare(&mut self, order: u8) -> Result<(), CodecError> {
        self.model.prepare()?;
        let capacity = 1usize << ((order - 40) % 16 + 10);
        for (buffer, size, value) in [
            (&mut self.dictionary, capacity, 0),
            (&mut self.last_context, 65536, 0),
            (&mut self.lengths, 131072, 0),
            (&mut self.confidence, 131072, 63),
        ] {
            buffer
                .try_reserve(size.saturating_sub(buffer.len()))
                .map_err(|_| CodecError::AllocationFailed)?;
            buffer.resize(size, value);
            buffer.fill(value);
        }
        self.decisions
            .try_reserve(66usize.saturating_sub(self.decisions.len()))
            .map_err(|_| CodecError::AllocationFailed)?;
        self.decisions.resize(66, [0; 6]);
        for (i, row) in self.decisions.iter_mut().enumerate() {
            *row = if i < 64 { LSEED0 } else { LSEED1 };
        }
        self.prices
            .try_reserve(256usize.saturating_sub(self.prices.len()))
            .map_err(|_| CodecError::AllocationFailed)?;
        self.prices.resize(256, 37440);
        self.position = 0;
        self.window = 0;
        self.history = 0;
        self.mru.fill(u32::MAX);
        self.distance = u32::MAX;
        self.distance_probability = 2048;
        self.token = 1;
        self.mru_slot = 255;
        self.repeat = 0;
        self.decision_state = 0;
        self.last_decision = None;
        self.group = 0;
        self.reset_selector = false;
        self.side = Side {
            context: 769,
            ..Side::default()
        };
        self.model.fallback = 1029;
        Ok(())
    }
    fn switch_group(&mut self, mut group: usize) -> Result<(), CodecError> {
        if group > 10 {
            return Err(CodecError::InvalidData);
        }
        if group == self.group {
            self.reset_selector = false;
            return Ok(());
        }
        self.reset_selector = group == 10;
        if group == 10 {
            for context in 512..768 {
                self.model.rescale(context);
            }
            group = 0;
        }
        self.group = group;
        self.side.context = MBASE[group] as usize;
        self.side.rate = MRATE[group];
        self.side.shift = u32::from(MSHIFT[group]);
        self.side.negative = false;
        self.side.predicted = 0;
        self.side.phase = 0;
        if group > 4 {
            self.predictor.reset()?;
        }
        Ok(())
    }
    fn history(&mut self, symbol: u8) -> Result<(), CodecError> {
        if self.group == 0 {
            self.history = (self.history << 8) | u32::from(symbol);
            self.position = self.position.wrapping_add(1);
            return Ok(());
        }
        let side = &mut self.side;
        let mut delta = symbol.wrapping_sub(side.predicted);
        if side.negative {
            delta = delta.wrapping_neg();
        }
        if delta >= 128 {
            side.negative = !side.negative;
        }
        match self.group {
            1 => {
                side.context = 16 * usize::from(G1TAB[(side.context - 1) & 15])
                    + usize::from(GTAB[delta as usize])
                    + 769
            }
            2 => side.context = 16 * side.phase + usize::from(GTAB[delta as usize]) + 801,
            3 => {
                if side.crossover {
                    delta = symbol.wrapping_sub((self.history >> 16) as u8);
                    side.negative = side.saved_negative;
                    if side.negative {
                        delta = delta.wrapping_neg();
                    }
                    if delta >= 128 {
                        side.negative = !side.negative;
                    }
                }
                if symbol == side.candidates[side.slot] {
                    side.repeats[side.slot] = side.repeats[side.slot].wrapping_add(1);
                } else {
                    side.repeats[side.slot] >>= 1;
                }
                side.context = 32 * side.phase + usize::from(G3TAB[delta as usize]) + 833;
            }
            4 => side.context = 16 * side.phase + usize::from(GTAB[delta as usize]) + 929,
            5..=9 => self.predictor.train(
                self.group,
                side.phase,
                self.position,
                symbol,
                delta,
                side.negative,
            ),
            _ => return Err(CodecError::InvalidData),
        }
        self.position = self.position.wrapping_add(1);
        self.history = (self.history << 8) | u32::from(symbol);
        if side.rate == 0 {
            return Err(CodecError::InvalidData);
        }
        side.phase = (self.position % side.rate) as usize;
        side.predicted = (self.history >> side.shift) as u8;
        if self.group == 3 {
            side.slot = (self.position % 6) as usize;
            let cross = side.repeats[side.slot] > 8;
            side.candidates[side.slot] = (self.history as u8)
                .wrapping_sub((self.history >> 24) as u8)
                .wrapping_add(side.predicted);
            side.crossover = cross && side.cross_count < 5;
            if side.crossover {
                side.saved_negative = side.negative;
                side.context = 32 * side.phase + 849;
                side.negative = false;
                side.predicted = side.candidates[side.slot];
            }
            side.cross_count = if cross {
                side.cross_count.wrapping_add(1)
            } else {
                0
            };
        } else if self.group >= 5 {
            let (byte, context, direction) =
                self.predictor
                    .predict(self.group, side.phase, self.position);
            side.predicted = byte;
            side.context = context;
            if let Some(negative) = direction {
                side.negative = negative;
            }
        }
        Ok(())
    }
    fn context_literal(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        context: usize,
        fallback: usize,
        previous: Option<u8>,
    ) -> Result<u8, CodecError> {
        self.price_cursor = (self.price_cursor + 1) & 255;
        self.price_total = self
            .price_total
            .wrapping_sub(self.prices[self.price_cursor]);
        self.model.price = 0;
        self.model.fallback = fallback;
        let saved_exclusion = self.model.excluded;
        let mut store_price = true;
        let mut update_fallback_cost = true;
        let symbol;
        if self.price_total < 0x6d4250 || self.price_total >= 0xfeff01 {
            symbol = self.model.symbol(reader, context)?;
        } else if self.price_total >= 0x91adc0 {
            symbol = reader.uniform(256)? as u8;
            self.model.accumulate_price(context, symbol)?;
        } else if self.fallback_cost >= self.direct_cost {
            symbol = self.model.symbol(reader, context)?;
            let direct = self.model.price;
            self.model.price = 0;
            self.model.fallback = 1029;
            self.model.excluded = None;
            let raw = previous.map_or(symbol, |byte| {
                if self.side.negative {
                    byte.wrapping_sub(symbol)
                } else {
                    byte.wrapping_add(symbol)
                }
            });
            self.model.accumulate_price(768, raw)?;
            let cost = self.model.price;
            self.model.price = direct;
            self.model.update(768, raw)?;
            self.fallback_cost = ((u64::from(self.fallback_cost) * 31) >> 5) as u32 + cost;
            self.model.fallback = fallback;
            update_fallback_cost = false;
        } else {
            self.model.excluded = None;
            self.model.fallback = 1029;
            let raw = self.model.symbol(reader, 768)?;
            let cost = self.model.price;
            store_price = false;
            self.price_total = self.price_total.wrapping_add(cost);
            self.prices[self.price_cursor] = cost;
            symbol = previous.map_or(raw, |byte| {
                if self.side.negative {
                    byte.wrapping_sub(raw)
                } else {
                    raw.wrapping_sub(byte)
                }
            });
            self.model.excluded = saved_exclusion;
            self.model.fallback = fallback;
            self.model.price = 0;
            self.model.accumulate_price(context, symbol)?;
            self.model.fallback = 1029;
            self.model.update(768, raw)?;
            self.fallback_cost = ((u64::from(self.fallback_cost) * 31) >> 5) as u32 + cost;
            self.model.fallback = fallback;
            update_fallback_cost = false;
        }
        self.model.update(context, symbol)?;
        if store_price {
            self.prices[self.price_cursor] = self.model.price;
            self.price_total = self.price_total.wrapping_add(self.model.price);
        }
        if update_fallback_cost {
            self.fallback_cost =
                ((u64::from(self.fallback_cost) * 31) >> 5) as u32 + self.model.price;
        }
        self.direct_cost = ((u64::from(self.direct_cost) * 31) >> 5) as u32 + self.model.price;
        Ok(symbol)
    }
    fn literal(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        output: &mut [u8],
        written: &mut usize,
    ) -> Result<(), CodecError> {
        let symbol = if self.group != 0 {
            let previous = self.side.predicted;
            self.model.excluded = self.model.excluded.map(|byte| {
                if self.side.negative {
                    previous.wrapping_sub(byte)
                } else {
                    byte.wrapping_sub(previous)
                }
            });
            let delta =
                self.context_literal(reader, self.side.context, 1029 + self.group, Some(previous))?;
            if self.side.negative {
                previous.wrapping_sub(delta)
            } else {
                previous.wrapping_add(delta)
            }
        } else {
            let mut context = self.history as u8 as usize;
            if self.reset_selector {
                context += 512;
            } else if self.history & 192 == (self.history >> 8) & 192 {
                context += 256;
            }
            self.context_literal(reader, context, 1027, None)?
        };
        self.emit(symbol, output, written)?;
        self.model.excluded = None;
        Ok(())
    }
    fn emit(
        &mut self,
        symbol: u8,
        output: &mut [u8],
        written: &mut usize,
    ) -> Result<(), CodecError> {
        if let Some(byte) = output.get_mut(*written) {
            *byte = symbol;
        }
        *written += 1;
        self.history(symbol)?;
        self.dictionary[self.window] = symbol;
        self.window = (self.window + 1) & (self.dictionary.len() - 1);
        Ok(())
    }
    fn copy_match(
        &mut self,
        mut source: usize,
        length: usize,
        output: &mut [u8],
        written: &mut usize,
    ) -> Result<(), CodecError> {
        let capacity = self.dictionary.len();
        let mask = capacity - 1;
        // Multimedia predictors need every byte; tiny matches also avoid bulk-copy overhead.
        if self.group != 0 || length < 4 {
            for i in 0..length {
                let byte = self.dictionary[(source + i) & mask];
                self.emit(byte, output, written)?;
            }
            return Ok(());
        }
        let distance = self.distance as usize;
        let mut remaining = length;
        while remaining != 0 {
            let target = self.window;
            let count = remaining.min(capacity - source).min(capacity - target);
            if distance == 1 {
                let byte = self.dictionary[source];
                self.dictionary[target..target + count].fill(byte);
            } else {
                // Seed one period, then expand from bytes already produced. A single
                // memmove would read stale dictionary bytes when distance < count.
                let seed = count.min(distance);
                self.dictionary.copy_within(source..source + seed, target);
                let mut copied = seed;
                while copied < count {
                    let next = copied.min(count - copied);
                    self.dictionary
                        .copy_within(target..target + next, target + copied);
                    copied += next;
                }
            }
            let bytes = &self.dictionary[target..target + count];
            let visible = count.min(output.len().saturating_sub(*written));
            if visible != 0 {
                output[*written..*written + visible].copy_from_slice(&bytes[..visible]);
            }
            if count >= 4 {
                self.history = u32::from_be_bytes(bytes[count - 4..].try_into().unwrap());
            } else {
                for &byte in bytes {
                    self.history = (self.history << 8) | u32::from(byte);
                }
            }
            // A final match can extend beyond output: all decoded bytes still enter history.
            *written += count;
            self.position = self.position.wrapping_add(count as u32);
            self.window = (target + count) & mask;
            source = (source + count) & mask;
            remaining -= count;
        }
        Ok(())
    }
    fn decision(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        context: usize,
    ) -> Result<usize, CodecError> {
        loop {
            let row = *self.decisions.get(context).ok_or(CodecError::InvalidData)?;
            let threshold = reader.threshold(u32::from(row[5]))?;
            let symbol = (0..5)
                .rev()
                .find(|&i| threshold >= u32::from(row[i]))
                .ok_or(CodecError::InvalidData)?;
            reader.remove(
                u32::from(row[symbol]),
                u32::from(row[symbol + 1] - row[symbol]),
            )?;
            if symbol == 0 {
                let group = reader.uniform(11)? as usize;
                self.switch_group(group)?;
                continue;
            }
            let row = &mut self.decisions[context];
            for value in &mut row[symbol + 1..] {
                *value = value.wrapping_add(88);
            }
            if row[5] >= 16384 {
                rescale_decision(row);
            }
            if let Some(index) = self.last_decision.take() {
                let byte = &mut self.last_context[index];
                if *byte >> 6 == (symbol - 1) as u8 {
                    if *byte & 63 != 63 {
                        *byte += 1;
                    }
                } else {
                    *byte = ((symbol - 1) << 6) as u8;
                }
            }
            self.decision_state = usize::from(
                *STT.get(32 * (symbol - 1) + self.decision_state)
                    .ok_or(CodecError::InvalidData)?,
            );
            self.token = symbol;
            return Ok(symbol);
        }
    }
    fn decode_match(&mut self, reader: &mut RangeDecoder<'_>) -> Result<usize, CodecError> {
        let mut symbol = 0u8;
        if self.token == 2 {
            self.mru_slot = 0;
            self.distance = self.mru[0];
        } else {
            let context = if self.token == 1 { 1017 } else { 1018 };
            self.model.fallback = 1040;
            symbol = self.model.symbol(reader, context)?;
            self.model.update(context, symbol)?;
            if self.token != 1 {
                self.mru_slot = symbol as usize;
                self.distance = *self.mru.get(self.mru_slot).ok_or(CodecError::InvalidData)?;
            } else {
                let class = symbol as usize;
                let distance = *DBASE.get(class).ok_or(CodecError::InvalidData)?;
                let mut offset = 0;
                self.distance = distance;
                self.mru_slot = 255;
                if class != 0 {
                    let mut range = DRANGE[class].min(
                        self.position
                            .checked_sub(distance)
                            .ok_or(CodecError::InvalidData)?
                            + 1,
                    );
                    let bit = if range >= 4 {
                        let value = reader.adaptive_bit12(&mut self.distance_probability, 6)?;
                        range >>= 1;
                        Some(value)
                    } else {
                        None
                    };
                    if range > 2048 {
                        let count = (range - 1) / 2048 + 1;
                        let value = reader.uniform(count)?;
                        offset += value << 11;
                        range = if value + 1 != count {
                            2048
                        } else {
                            range - (value << 11)
                        };
                    }
                    if range >= 2 {
                        offset += reader.uniform(range)?;
                    }
                    if let Some(bit) = bit {
                        offset = 2 * offset + u32::from(bit);
                    }
                    self.distance = distance + offset;
                }
            }
        }
        if self.distance == 0
            || self.distance > self.position
            || self.distance as usize > self.dictionary.len()
        {
            return Err(CodecError::InvalidData);
        }
        let mut context = if self.token == 1 {
            match self.distance {
                0..=255 => 1019,
                256..=4095 => 1020,
                4096..=65535 => 1021,
                65536..=1048575 => 1022,
                _ => 1023,
            }
        } else {
            1024 + usize::from(self.repeat != 0) + usize::from(self.repeat > 2)
        };
        let mut prediction = None;
        let mut accepted = false;
        if context <= 1024 && self.distance > 1 {
            let mask = self.dictionary.len() - 1;
            let start = self.window.wrapping_sub(self.distance as usize) & mask;
            let mut index = (self.dictionary[start] as usize) << 8
                | self.dictionary[(start + 1) & mask] as usize;
            if context == 1024 {
                index += 65536;
            }
            prediction = Some(index);
            let confidence = self.confidence[index];
            if confidence <= 50 {
                let threshold = reader.threshold(256)?;
                if threshold < u32::from(confidence) {
                    reader.remove(0, u32::from(confidence))?;
                    self.model.excluded = Some(self.lengths[index]);
                } else {
                    reader.remove(u32::from(confidence), 256 - u32::from(confidence))?;
                    symbol = self.lengths[index];
                    context = 0;
                    self.model.excluded = None;
                    accepted = true;
                }
            }
        }
        if !accepted && context != 0 {
            self.model.fallback = 1039;
            symbol = self.model.symbol(reader, context)?;
            self.model.update(context, symbol)?;
        }
        if let Some(index) = prediction {
            let correct = self.lengths[index] == symbol;
            let at = 64 * usize::from(correct) + self.confidence[index] as usize;
            self.confidence[index] = *PTAB.get(at).ok_or(CodecError::InvalidData)?;
            self.lengths[index] = symbol;
        }
        let mut length = LENBASE[symbol as usize];
        let range = u32::from(LENBITS[symbol as usize]);
        if range != 0 {
            length = length.wrapping_add(reader.uniform(range)? as u8);
        }
        Ok(length as usize)
    }
    fn token(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        output: &mut [u8],
        written: &mut usize,
    ) -> Result<(), CodecError> {
        let mut context = if self.repeat != 0 {
            64 + usize::from(self.repeat > 2)
        } else {
            self.decision_state
        };
        if context <= 15 {
            let index = (self.history & 65535) as usize;
            self.last_decision = Some(index);
            let byte = self.last_context[index];
            if byte & 56 != 0 {
                context = usize::from(byte >> 3) + 32;
            }
        }
        if self.decision(reader, context)? == 4 {
            self.repeat = 0;
            return self.literal(reader, output, written);
        }
        self.model.excluded = None;
        let length = self.decode_match(reader)?;
        let mask = self.dictionary.len() - 1;
        let source = self.window.wrapping_sub(self.distance as usize) & mask;
        if self.distance > 1 && self.mru_slot != 0 {
            let at = if self.mru_slot == 255 {
                11
            } else {
                self.mru_slot
            };
            self.mru.copy_within(..at, 1);
            self.mru[0] = self.distance;
        }
        self.repeat = if length == 255 {
            self.repeat.wrapping_add(1)
        } else {
            0
        };
        self.copy_match(source, length, output, written)?;
        self.model.excluded = if length != 255 {
            Some(self.dictionary[(source + length) & mask])
        } else {
            None
        };
        Ok(())
    }
    pub fn decode(
        &mut self,
        input: &[u8],
        output: &mut [u8],
        order: u8,
        ends: &[u32],
    ) -> Result<(), CodecError> {
        if output.is_empty() {
            return Ok(());
        }
        self.prepare(order)?;
        let mut reader = RangeDecoder::new(input)?;
        let mut written = 0;
        let mut boundary = 0;
        let mut member = 0;
        while written < output.len() {
            if written >= boundary {
                self.model.block_reset();
                for row in &mut self.decisions {
                    rescale_decision(row);
                }
                self.prices.fill(37440);
                self.price_total = 9547200;
                self.direct_cost = 0;
                self.fallback_cost = 0;
                self.price_cursor = 255;
                let next = (boundary + 131072).min(output.len());
                while member < ends.len() && (ends[member] as usize) < next {
                    member += 1;
                }
                boundary = ends.get(member).map_or(output.len(), |&end| end as usize);
                let group = reader.uniform(11)? as usize;
                self.switch_group(group)?;
            }
            self.token(&mut reader, output, &mut written)?;
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests;
