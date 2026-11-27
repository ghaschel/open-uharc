//! Owned UHA03 combined model (methods 36–79), distinct from UHA04 ALZ.
use super::{combined_tables::*, range::RangeDecoder as Range};
use crate::decoders::legacy_probability::{LiteralModel, rescale, update};
use crate::error::CodecError;

struct Model {
    literals: Vec<Vec<LiteralModel>>,
    dictionary: Vec<u8>,
    position: usize,
    filled: u32,
    state: [[u16; 4]; 8],
    state_index: usize,
    lengths: [[u16; 23]; 2],
    distances: [u16; 62],
    small: [u16; 3],
    repeats: [u16; 14],
    run_lengths: [u16; 16],
    recent: [u32; 16],
    list_size: usize,
    class_size: usize,
    fill_index: usize,
    hash: u32,
    counter: u32,
    context: usize,
    mode: u8,
    delay: u8,
    previous_run: u32,
    increments: [u16; 4],
    order: usize,
    sign: bool,
    raw: bool,
    excluded: bool,
    written: usize,
}
impl Model {
    fn new(method: u8) -> Result<Self, CodecError> {
        if !(36..=79).contains(&method) {
            return Err(CodecError::UnsupportedOrder(method));
        }
        let extra_increment = method == 79;
        let method = if method >= 78 { 36 } else { method };
        let mut literals = Vec::new();
        literals
            .try_reserve_exact(6)
            .map_err(|_| CodecError::AllocationFailed)?;
        for count in NCTX {
            let mut model = Vec::new();
            model
                .try_reserve_exact(count as usize)
                .map_err(|_| CodecError::AllocationFailed)?;
            model.resize(count as usize, LiteralModel::default());
            literals.push(model);
        }
        let mut dictionary = Vec::new();
        let size = 1usize << ((method - 36) % 14 + 10);
        dictionary
            .try_reserve_exact(size)
            .map_err(|_| CodecError::AllocationFailed)?;
        dictionary.resize(size, 0);
        let list_size = usize::from(MRUN[usize::from((method - 36) / 14) + 1]);
        Ok(Self {
            literals,
            dictionary,
            position: 0,
            filled: 31,
            state: [[0, 1, 0xc00, 0x2000]; 8],
            state_index: 7,
            lengths: [LENMODEL; 2],
            distances: DISTSEED,
            small: SMALLDIST,
            repeats: SHORTDIST,
            run_lengths: LONGMODEL,
            recent: [u32::MAX; 16],
            list_size,
            class_size: list_size - 3,
            fill_index: 52,
            hash: u32::MAX,
            counter: 0,
            context: 255,
            mode: 0,
            delay: 0,
            order: 3,
            sign: true,
            raw: false,
            excluded: false,
            written: 0,
            previous_run: 0,
            increments: [2, 8, if extra_increment { 64 } else { 32 }, 128],
        })
    }
    fn update_literal(&mut self, symbol: u8) {
        self.literals[self.mode as usize][self.context].add(symbol, self.increments[self.order]);
        self.context = match self.mode {
            0 | 5 => {
                (usize::from(self.context & 0xc0 == usize::from(symbol & 0xc0)) << 8)
                    | usize::from(symbol)
            }
            1 => usize::from(LIT0[self.context & 15] * 16 + LIT1[symbol as usize]),
            3 => (self.counter % 3) as usize * 32 + usize::from(LIT3[symbol as usize]),
            _ => {
                (self.counter & u32::from(self.delay)) as usize * 16
                    + usize::from(LIT1[symbol as usize])
            }
        };
        self.counter = self.counter.wrapping_add(1);
    }
    fn history_byte(&self) -> u8 {
        (self.hash >> (8 * (self.delay & 3))) as u8
    }
    fn put_dictionary(&mut self, byte: u8) {
        self.dictionary[self.position] = byte;
        self.position = (self.position + 1) & (self.dictionary.len() - 1);
        self.filled = (self.filled + 1).min(self.dictionary.len() as u32 - 511);
    }
    fn emit(&mut self, byte: u8, output: &mut [u8]) {
        if let Some(slot) = output.get_mut(self.written) {
            *slot = byte;
        }
        self.written += 1;
        self.hash = (self.hash << 8) | u32::from(byte);
    }
    fn transformed_symbol(&mut self, byte: u8) -> u8 {
        let mut symbol = byte;
        if self.mode != 0 {
            symbol = byte.wrapping_sub(self.history_byte());
            if !self.sign {
                symbol = symbol.wrapping_neg();
            }
            if symbol >= 128 {
                self.sign = !self.sign;
            }
        }
        !symbol
    }
    fn token(&mut self, range: &mut Range<'_>) -> Result<usize, CodecError> {
        let row = &mut self.state[self.state_index];
        let token = range.symbol(row)?;
        if token >= 1 {
            if token == 1 {
                row[2] += 64;
            }
            row[3] += 64;
            if row[3] >= 0x4000 {
                rescale(&mut row[1..], 0);
            }
            self.state_index = (token + 2 * self.state_index - 1) & 7;
        }
        Ok(token)
    }
    fn control(&mut self, range: &mut Range<'_>) -> Result<(), CodecError> {
        match range.uniform(12)? {
            mode @ 0..=5 => {
                self.mode = mode as u8;
                self.delay = (mode.wrapping_sub(1) & 3) as u8;
                self.order = 1;
                self.context = 0;
                if self.written != 0 && matches!(mode, 0 | 5) {
                    self.literals[mode as usize].fill(LiteralModel::default());
                }
            }
            order @ 6..=9 => {
                let order = order as usize - 6;
                let shift = SUBRESCALE[16 * self.mode as usize + 4 * self.order + order];
                self.order = order;
                if self.written != 0 && shift != 0 {
                    for model in &mut self.literals[self.mode as usize] {
                        model.halve(u32::from(shift));
                    }
                }
            }
            10 => self.raw = !self.raw,
            11 => self.excluded = !self.excluded,
            _ => unreachable!(),
        }
        Ok(())
    }
    fn literal(&mut self, range: &mut Range<'_>, output: &mut [u8]) -> Result<(), CodecError> {
        let symbol = if self.raw {
            range.uniform(256)? as u8
        } else {
            {
                let model = &self.literals[self.mode as usize][self.context];
                let total = model.total(self.excluded);
                let (symbol, low, high) = model.interval(range.threshold(total)?, self.excluded)?;
                range.remove(low, high - low)?;
                symbol
            }
        };
        self.update_literal(symbol);
        let mut byte = !symbol;
        if self.mode != 0 {
            if !self.sign {
                byte = byte.wrapping_neg();
            }
            if !symbol >= 128 {
                self.sign = !self.sign;
            }
            byte = byte.wrapping_add(self.history_byte());
        }
        self.emit(byte, output);
        self.put_dictionary(byte);
        Ok(())
    }
    fn length(&mut self, range: &mut Range<'_>, repeat: bool) -> Result<usize, CodecError> {
        let size = if repeat { 23 } else { 22 };
        let model = &mut self.lengths[usize::from(repeat)][..size];
        let symbol = range.symbol(model)?;
        let extra = if LENBITS[symbol] != 0 {
            range.uniform(u32::from(LENBITS[symbol]))?
        } else {
            0
        };
        let length = LENBASE[symbol].wrapping_add(extra as u8) as usize;
        update(model, symbol, 64, 0);
        Ok(length)
    }
    fn distance(&mut self, range: &mut Range<'_>) -> Result<(u32, bool, usize), CodecError> {
        let class = range.symbol(&self.distances)?;
        if class == 60 {
            return Ok((0, false, class));
        }
        let mut distance = DBASE[class];
        let repeat = class >= 57;
        match class {
            56 | 59 => {}
            57 => {
                distance +=
                    (self.class_size - 1 - range.symbol(&self.repeats[..=self.class_size])?) as u32;
            }
            58 => {
                distance += (1 - range.symbol(&self.small)?) as u32;
            }
            _ => {
                let mut span = DRANGE[class];
                if distance + span - 1 > self.filled {
                    span = self
                        .filled
                        .checked_sub(distance)
                        .ok_or(CodecError::InvalidData)?
                        + 1;
                }
                if span > 0x1000 {
                    let total = (span - 1) / 0x1000 + 1;
                    let high = range.uniform(total)?;
                    distance += high << 12;
                    span = if high + 1 == total {
                        span - (high << 12)
                    } else {
                        0x1000
                    };
                }
                if span >= 2 {
                    distance += range.uniform(span)?;
                }
            }
        }
        Ok((distance, repeat, class))
    }
    fn copy_match(&mut self, range: &mut Range<'_>, output: &mut [u8]) -> Result<(), CodecError> {
        while self.filled >= THRESH[self.fill_index] {
            let index = self.fill_index;
            self.fill_index = index.checked_sub(1).ok_or(CodecError::InvalidData)?;
            let increment = self.distances[index + 1].div_ceil(2);
            for value in &mut self.distances[index..] {
                *value += increment;
            }
            rescale(&mut self.distances, 0);
        }
        let (position, repeat, class) = self.distance(range)?;
        update(
            &mut self.distances,
            class,
            if class == 60 { 4 } else { 32 },
            0,
        );
        if class == 60 {
            return self.run(range, output);
        }
        let (distance, index) = if repeat {
            let index = position as usize;
            let distance = *self.recent.get(index).ok_or(CodecError::InvalidData)?;
            if index != 0 {
                if index < 3 {
                    if index == 2 {
                        self.small[1] += 32;
                    }
                    self.small[2] += 32;
                    if self.small[2] >= 0x4000 {
                        rescale(&mut self.small, 0x400);
                    }
                } else {
                    let symbol = self
                        .list_size
                        .checked_sub(1 + index)
                        .ok_or(CodecError::InvalidData)?;
                    update(&mut self.repeats[..=self.class_size], symbol, 32, 0x100);
                }
            }
            (distance, index)
        } else {
            (position, self.list_size - 1)
        };
        if distance == u32::MAX || distance == 0 || distance as usize > self.dictionary.len() {
            return Err(CodecError::InvalidData);
        }
        if index != 0 && distance > 1 {
            self.recent.copy_within(..index, 1);
            self.recent[0] = distance;
        }
        let length = self.length(range, repeat)?;
        if length < 2 {
            return Err(CodecError::InvalidData);
        }
        let mut source =
            self.position.wrapping_sub(distance as usize) & (self.dictionary.len() - 1);
        for _ in 0..length.min(output.len() - self.written) {
            let byte = self.dictionary[source];
            source = (source + 1) & (self.dictionary.len() - 1);
            let symbol = self.transformed_symbol(byte);
            self.emit(byte, output);
            self.put_dictionary(byte);
            self.update_literal(symbol);
        }
        Ok(())
    }
    fn run(&mut self, range: &mut Range<'_>, output: &mut [u8]) -> Result<(), CodecError> {
        let class = range.symbol(&self.run_lengths)?;
        let extra = if class == 14 {
            self.previous_run
        } else {
            let mut span = if class < 13 { 1 << (19 - class) } else { 128 };
            let mut extra = if class < 13 { span } else { 0 };
            if span > 0x2000 {
                extra += range.uniform(span >> 12)? << 12;
                span = 0x1000;
            }
            extra += range.uniform(span)?;
            self.previous_run = extra;
            extra
        };
        let length = extra as usize + 512;
        let byte = self.dictionary[self.position.wrapping_sub(1) & (self.dictionary.len() - 1)];
        for _ in 0..511 {
            self.put_dictionary(byte);
        }
        let mut symbol = 0;
        for _ in 0..5 {
            symbol = self.transformed_symbol(byte);
            self.emit(byte, output);
            self.update_literal(symbol);
        }
        if self.written < output.len() {
            let end = output.len().min(self.written + length - 5);
            output[self.written..end].fill(byte);
        }
        self.written += length - 5;
        if self.written < output.len() {
            for _ in 5..length {
                self.update_literal(symbol);
            }
        }
        Ok(())
    }
}

pub(super) fn decode(input: &[u8], output: &mut [u8], method: u8) -> Result<(), CodecError> {
    if output.is_empty() {
        return Ok(());
    }
    let mut model = Model::new(method)?;
    let mut range = Range::new(input)?;
    while model.written < output.len() {
        match model.token(&mut range)? {
            0 => model.control(&mut range)?,
            1 => model.copy_match(&mut range, output)?,
            2 => model.literal(&mut range, output)?,
            _ => unreachable!(),
        }
    }
    Ok(())
}
