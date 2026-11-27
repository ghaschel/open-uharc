//! Owned 0.2 combined PPM/LZ model. No modern codec substitutions.
use super::tables::*;
use crate::decoders::legacy_probability::{LiteralModel, rescale, update};
use crate::error::CodecError;

struct Range<'a> {
    input: &'a [u8],
    buffer: u64,
    buffered: u32,
    code: u32,
    span: u32,
}
impl<'a> Range<'a> {
    fn new(input: &'a [u8]) -> Result<Self, CodecError> {
        let mut r = Self {
            input,
            buffer: 0,
            buffered: 0,
            code: 0,
            span: 0x10000,
        };
        r.code = r.bits(16)?;
        Ok(r)
    }
    // Callers request at most 16 bits. On refill fewer than 16 remain, so
    // appending a bounded four-byte word fits comfortably in the u64 reservoir.
    fn bits(&mut self, count: u32) -> Result<u32, CodecError> {
        if self.buffered < count {
            if let Some(bytes) = self.input.get(..4) {
                self.buffer =
                    (self.buffer << 32) | u64::from(u32::from_be_bytes(bytes.try_into().unwrap()));
                self.buffered += 32;
                self.input = &self.input[4..];
            } else {
                for &byte in self.input {
                    self.buffer = (self.buffer << 8) | u64::from(byte);
                    self.buffered += 8;
                }
                self.input = &[];
            }
        }
        if self.buffered < count {
            return Err(CodecError::UnexpectedEndOfInput);
        }
        self.buffered -= count;
        Ok((self.buffer >> self.buffered) as u32 & ((1 << count) - 1))
    }
    fn bit(&mut self) -> Result<u32, CodecError> {
        self.bits(1)
    }
    fn point(&self, total: u32) -> Result<u32, CodecError> {
        if total == 0 || self.span == 0 {
            return Err(CodecError::InvalidData);
        }
        let point = self
            .code
            .wrapping_add(1)
            .wrapping_mul(total)
            .wrapping_sub(1)
            / self.span;
        if point >= total {
            return Err(CodecError::InvalidData);
        }
        Ok(point)
    }
    fn remove(&mut self, low: u32, high: u32, total: u32) -> Result<(), CodecError> {
        if low >= high || high > total {
            return Err(CodecError::InvalidData);
        }
        let low = low * self.span / total;
        let high = high * self.span / total;
        self.code = self.code.checked_sub(low).ok_or(CodecError::InvalidData)?;
        self.span = high
            .checked_sub(low)
            .filter(|&s| s != 0)
            .ok_or(CodecError::InvalidData)?;
        if self.span <= 0x8000 {
            // Normalize strictly past 0x8000, including power-of-two spans.
            let shift = (self.span - 1).leading_zeros() - 16;
            if let Ok(bits) = self.bits(shift) {
                self.span <<= shift;
                self.code = (self.code << shift) | bits;
            } else {
                // Preserve partial consumption and the span shift preceding
                // the failing bit read. The buffered tail is never padded.
                while self.span <= 0x8000 {
                    self.span <<= 1;
                    self.code = (self.code << 1) | self.bit()?;
                }
            }
        }
        Ok(())
    }
    fn uniform(&mut self, total: u32) -> Result<u32, CodecError> {
        let point = self.point(total)?;
        self.remove(point, point + 1, total)?;
        Ok(point)
    }
    fn symbol(&mut self, cumulative: &[u16]) -> Result<usize, CodecError> {
        let total = u32::from(*cumulative.last().ok_or(CodecError::InvalidData)?);
        let point = self.point(total)?;
        let symbol = cumulative[..cumulative.len() - 1]
            .iter()
            .rposition(|&v| u32::from(v) <= point)
            .ok_or(CodecError::InvalidData)?;
        self.remove(
            u32::from(cumulative[symbol]),
            u32::from(cumulative[symbol + 1]),
            total,
        )?;
        Ok(symbol)
    }
}

#[cfg_attr(test, derive(Debug, PartialEq, Eq))]
struct Model {
    literals: Vec<LiteralModel>,
    dictionary: Vec<u8>,
    position: usize,
    filled: u32,
    state: [[u16; 5]; 8],
    state_index: usize,
    lengths: [[u16; 23]; 2],
    distances: [u16; 45],
    small: [u16; 4],
    repeats: [u16; 14],
    run_lengths: [u16; 4],
    recent: [u32; 16],
    list_size: usize,
    class_size: usize,
    fill_index: usize,
    hash: u32,
    counter: u32,
    context: u8,
    mode: u8,
    delay: u8,
    order: usize,
    sign: bool,
    raw: bool,
    excluded: bool,
    written: usize,
}
impl Model {
    fn new(method: u8) -> Result<Self, CodecError> {
        if !(8..=43).contains(&method) {
            return Err(CodecError::UnsupportedOrder(method));
        }
        let mut literals = Vec::new();
        literals
            .try_reserve_exact(256)
            .map_err(|_| CodecError::AllocationFailed)?;
        literals.resize(256, LiteralModel::default());
        let mut dictionary = Vec::new();
        let size = 1usize << ((method - 8) % 12 + 10);
        dictionary
            .try_reserve_exact(size)
            .map_err(|_| CodecError::AllocationFailed)?;
        dictionary.resize(size, 0);
        let list_size = usize::from(DB[usize::from((method - 8) / 12) + 1]);
        Ok(Self {
            literals,
            dictionary,
            position: 0,
            filled: 31,
            state: [STATE_INIT; 8],
            state_index: 7,
            lengths: [LEN_INIT; 2],
            distances: DMODEL_INIT,
            small: SMALL_INIT,
            repeats: D2_INIT,
            run_lengths: LENCLASS_INIT,
            recent: [u32::MAX; 16],
            list_size,
            class_size: list_size - 3,
            fill_index: FILLTHR.len() - 1,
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
        })
    }
    fn update_literal(&mut self, symbol: u8) {
        self.literals[self.context as usize].add(symbol, [2, 8, 32, 128][self.order]);
        self.context = match self.mode {
            0 | 5 => symbol,
            1 => (DE8[usize::from(self.context & 15)] << 4) + DF8[symbol as usize],
            3 => EF8[symbol as usize] + ((self.counter % 3) << 5) as u8,
            _ => (((self.counter & u32::from(self.delay)) << 4) as u8) + DF8[symbol as usize],
        };
        self.counter = self.counter.wrapping_add(1);
    }
    fn history_byte(&self) -> u8 {
        (self.hash >> (8 * (self.delay & 3))) as u8
    }
    fn put_dictionary(&mut self, byte: u8) {
        self.dictionary[self.position] = byte;
        self.position = (self.position + 1) & (self.dictionary.len() - 1);
        self.filled = (self.filled + 1).min(self.dictionary.len() as u32 - 255);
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
        if token >= 2 {
            if token == 2 {
                row[3] += 64;
            }
            row[4] += 64;
            if row[4] >= 0x4000 {
                rescale(&mut row[2..], 0);
            }
            self.state_index = (token + 2 * self.state_index - 2) & 7;
        }
        Ok(token)
    }
    fn control(&mut self, range: &mut Range<'_>) -> Result<(), CodecError> {
        match range.uniform(12)? {
            mode @ 0..=5 => {
                self.mode = mode as u8;
                self.delay = (mode.wrapping_sub(1) & 3) as u8;
                if self.written != 0 {
                    self.literals.fill(LiteralModel::default());
                }
            }
            order @ 6..=9 => {
                let order = order as usize - 6;
                let shift = EXCL[4 * self.order + order];
                self.order = order;
                if self.written != 0 && shift != 0 {
                    for model in &mut self.literals {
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
                let model = &self.literals[self.context as usize];
                let total = model.total(self.excluded);
                let (symbol, low, high) = model.interval(range.point(total)?, self.excluded)?;
                range.remove(low, high, total)?;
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
        let mut distance = DISTBASE[class];
        let repeat = class >= 41;
        match class {
            40 | 43 => {}
            41 => {
                distance +=
                    (self.class_size - 1 - range.symbol(&self.repeats[..=self.class_size])?) as u32;
            }
            42 => {
                distance += (1 - range.symbol(&self.small[1..])?) as u32;
            }
            _ => {
                let mut span = DISTSPAN[class];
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
        update(&mut self.distances, class, 32, 0);
        Ok((distance, repeat, class))
    }
    fn copy_match(&mut self, range: &mut Range<'_>, output: &mut [u8]) -> Result<(), CodecError> {
        while self.filled >= FILLTHR[self.fill_index] {
            let index = self.fill_index;
            self.fill_index = index.checked_sub(1).ok_or(CodecError::InvalidData)?;
            let increment = self.distances[index + 1].div_ceil(2);
            for value in &mut self.distances[index..] {
                *value += increment;
            }
            rescale(&mut self.distances, 0);
        }
        let (position, repeat, _) = self.distance(range)?;
        let (distance, index) = if repeat {
            let index = position as usize;
            let distance = *self.recent.get(index).ok_or(CodecError::InvalidData)?;
            if index != 0 {
                if index < 3 {
                    if index == 2 {
                        self.small[2] += 32;
                    }
                    self.small[3] += 32;
                    if self.small[3] >= 0x4000 {
                        rescale(&mut self.small[1..], 0x400);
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
        update(&mut self.run_lengths, class, 64, 0);
        let mut length = 256;
        if class == 2 {
            length += (range.uniform(256)? as usize) << 16;
        }
        if class >= 1 {
            length += (range.uniform(256)? as usize) << 8;
        }
        length += range.uniform(256)? as usize;
        let byte = range.uniform(256)? as u8;
        let first = 255.min(self.dictionary.len() - self.position);
        self.dictionary[self.position..self.position + first].fill(byte);
        self.dictionary[..255 - first].fill(byte);
        self.position = (self.position + 255) & (self.dictionary.len() - 1);
        self.filled = (self.filled + 255).min(self.dictionary.len() as u32 - 255);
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
            if matches!(self.mode, 0 | 1 | 5) {
                // The first five bytes settle the transform history. One more
                // update settles mode 1's context even if the fourth symbol
                // differed; modes 0/5 already use the repeated symbol itself.
                self.update_literal(symbol);
                self.literals[self.context as usize].add_repeated(
                    symbol,
                    [2, 8, 32, 128][self.order],
                    length - 6,
                );
                self.counter = self.counter.wrapping_add((length - 6) as u32);
            } else {
                // Modes 2/3/4 depend on the advancing counter.
                for _ in 5..length {
                    self.update_literal(symbol);
                }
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
            1 => model.run(&mut range, output)?,
            2 => model.copy_match(&mut range, output)?,
            3 => model.literal(&mut range, output)?,
            _ => unreachable!(),
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    // Independent bit-at-a-time oracle, frozen before task 2. Keep its input
    // access and renormalization independent of the buffered implementation.
    struct ScalarRange<'a> {
        input: &'a [u8],
        bit: usize,
        code: u32,
        span: u32,
    }
    impl<'a> ScalarRange<'a> {
        fn new(input: &'a [u8]) -> Result<Self, CodecError> {
            let mut r = Self {
                input,
                bit: 0,
                code: 0,
                span: 0x10000,
            };
            for _ in 0..16 {
                r.code = (r.code << 1) | r.bit()?;
            }
            Ok(r)
        }
        fn bit(&mut self) -> Result<u32, CodecError> {
            let byte = *self
                .input
                .get(self.bit / 8)
                .ok_or(CodecError::UnexpectedEndOfInput)?;
            let value = u32::from((byte >> (7 - self.bit % 8)) & 1);
            self.bit += 1;
            Ok(value)
        }
        fn point(&self, total: u32) -> Result<u32, CodecError> {
            if total == 0 || self.span == 0 {
                return Err(CodecError::InvalidData);
            }
            let point = self
                .code
                .wrapping_add(1)
                .wrapping_mul(total)
                .wrapping_sub(1)
                / self.span;
            if point >= total {
                return Err(CodecError::InvalidData);
            }
            Ok(point)
        }
        fn remove(&mut self, low: u32, high: u32, total: u32) -> Result<(), CodecError> {
            if low >= high || high > total {
                return Err(CodecError::InvalidData);
            }
            let low = low * self.span / total;
            let high = high * self.span / total;
            self.code = self.code.checked_sub(low).ok_or(CodecError::InvalidData)?;
            self.span = high
                .checked_sub(low)
                .filter(|&s| s != 0)
                .ok_or(CodecError::InvalidData)?;
            while self.span <= 0x8000 {
                self.span <<= 1;
                self.code = (self.code << 1) | self.bit()?;
            }
            Ok(())
        }
        fn uniform(&mut self, total: u32) -> Result<u32, CodecError> {
            let point = self.point(total)?;
            self.remove(point, point + 1, total)?;
            Ok(point)
        }
        fn symbol(&mut self, cumulative: &[u16]) -> Result<usize, CodecError> {
            let total = u32::from(*cumulative.last().ok_or(CodecError::InvalidData)?);
            let point = self.point(total)?;
            let symbol = cumulative[..cumulative.len() - 1]
                .iter()
                .rposition(|&v| u32::from(v) <= point)
                .ok_or(CodecError::InvalidData)?;
            self.remove(
                u32::from(cumulative[symbol]),
                u32::from(cumulative[symbol + 1]),
                total,
            )?;
            Ok(symbol)
        }
    }

    fn same_state(actual: &Range<'_>, expected: &ScalarRange<'_>) {
        let consumed = (expected.input.len() - actual.input.len()) * 8 - actual.buffered as usize;
        assert_eq!(
            (consumed, actual.code, actual.span),
            (expected.bit, expected.code, expected.span)
        );
    }

    fn data() -> [u8; 128] {
        let mut seed = 0x74391bu32;
        std::array::from_fn(|_| {
            seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
            (seed >> 24) as u8
        })
    }

    #[test]
    fn range_initialization_and_raw_bits_match_at_every_refill_and_tail() {
        for input in [data(), [0; 128], [255; 128], [0xa5; 128]] {
            for length in 0..=input.len() {
                match (
                    Range::new(&input[..length]),
                    ScalarRange::new(&input[..length]),
                ) {
                    (Err(actual), Err(expected)) => assert_eq!(actual, expected),
                    (Ok(mut actual), Ok(mut expected)) => {
                        assert_eq!(
                            actual.code,
                            u32::from(u16::from_be_bytes([input[0], input[1]]))
                        );
                        same_state(&actual, &expected);
                        for _ in 0..(length * 8 - 16 + 2) {
                            assert_eq!(actual.bit(), expected.bit());
                            same_state(&actual, &expected);
                        }
                    }
                    _ => panic!("initialization differs at input length {length}"),
                }
            }
        }
    }

    #[test]
    fn range_normalization_matches_every_sixteen_bit_span() {
        let input = data();
        for span in 1..=65536 {
            for code in [0, span / 2, span - 1] {
                let mut actual = Range::new(&input).unwrap();
                let mut expected = ScalarRange::new(&input).unwrap();
                actual.span = span;
                expected.span = span;
                actual.code = code;
                expected.code = code;
                assert_eq!(
                    actual.remove(0, 1, 1),
                    expected.remove(0, 1, 1),
                    "span {span}"
                );
                same_state(&actual, &expected);
            }
        }
    }

    #[test]
    fn range_truncated_normalization_preserves_consumption_and_partial_state() {
        let input = data();
        for length in 2..=12 {
            for offset in 0..=(length * 8 - 16) {
                for span in [
                    1, 2, 3, 4, 255, 256, 257, 16384, 16385, 32767, 32768, 32769, 65535, 65536,
                ] {
                    for code in [0, span / 2, span - 1] {
                        let mut actual = Range::new(&input[..length]).unwrap();
                        let mut expected = ScalarRange::new(&input[..length]).unwrap();
                        for _ in 0..offset {
                            assert_eq!(actual.bit(), expected.bit());
                        }
                        actual.span = span;
                        expected.span = span;
                        actual.code = code;
                        expected.code = code;
                        assert_eq!(
                            actual.remove(0, 1, 1),
                            expected.remove(0, 1, 1),
                            "length {length}, offset {offset}, span {span}"
                        );
                        same_state(&actual, &expected);
                        // A failed read must not invent padding or consume another bit.
                        assert_eq!(actual.bit(), expected.bit());
                        same_state(&actual, &expected);
                    }
                }
            }
        }
    }

    #[test]
    fn range_mixed_intervals_match_long_streams_and_every_truncation() {
        let input = data();
        let cumulative = [0, 1, 1, 3, 10, 10, 127, 128, 8192, 16384];
        for length in 2..=input.len() {
            let mut actual = Range::new(&input[..length]).unwrap();
            let mut expected = ScalarRange::new(&input[..length]).unwrap();
            for step in 0..2048 {
                let result = if step % 3 == 0 {
                    let actual_result = actual.symbol(&cumulative);
                    assert_eq!(actual_result, expected.symbol(&cumulative));
                    actual_result.map(|s| s as u32)
                } else {
                    let total = [1, 2, 3, 7, 128, 255, 256, 4095, 4096, 16384, 32768][step % 11];
                    let actual_result = actual.uniform(total);
                    assert_eq!(actual_result, expected.uniform(total));
                    actual_result
                };
                same_state(&actual, &expected);
                if result.is_err() {
                    break;
                }
            }
        }
    }

    #[test]
    fn range_invalid_intervals_keep_error_and_mutation_order() {
        for (span, code, low, high, total) in [
            (65536, 0, 0, 0, 0),
            (65536, 0, 2, 1, 10),
            (65536, 0, 0, 11, 10),
            (65536, 0, 1, 2, 8),
            (0, 0, 0, 1, 1),
            (2, 1, 8, 9, 16),
        ] {
            let input = data();
            let mut actual = Range::new(&input).unwrap();
            let mut expected = ScalarRange::new(&input).unwrap();
            actual.span = span;
            expected.span = span;
            actual.code = code;
            expected.code = code;
            assert_eq!(
                actual.remove(low, high, total),
                Err(CodecError::InvalidData)
            );
            assert_eq!(
                expected.remove(low, high, total),
                Err(CodecError::InvalidData)
            );
            same_state(&actual, &expected);
            for total in [0, 1, 256, 32768, u32::MAX] {
                assert_eq!(actual.point(total), expected.point(total));
            }
        }
        for cumulative in [&[][..], &[0][..], &[0, 0, 0][..]] {
            let input = data();
            let mut actual = Range::new(&input).unwrap();
            let mut expected = ScalarRange::new(&input).unwrap();
            assert_eq!(actual.symbol(cumulative), expected.symbol(cumulative));
            same_state(&actual, &expected);
        }
    }

    fn scalar_run(
        model: &mut Model,
        range: &mut Range<'_>,
        output: &mut [u8],
    ) -> Result<(), CodecError> {
        let class = range.symbol(&model.run_lengths)?;
        update(&mut model.run_lengths, class, 64, 0);
        let mut length = 256;
        if class == 2 {
            length += (range.uniform(256)? as usize) << 16;
        }
        if class >= 1 {
            length += (range.uniform(256)? as usize) << 8;
        }
        length += range.uniform(256)? as usize;
        let byte = range.uniform(256)? as u8;
        for _ in 0..255 {
            model.put_dictionary(byte);
        }
        let mut symbol = 0;
        for _ in 0..5 {
            symbol = model.transformed_symbol(byte);
            model.emit(byte, output);
            model.update_literal(symbol);
        }
        if model.written < output.len() {
            let end = output.len().min(model.written + length - 5);
            output[model.written..end].fill(byte);
        }
        model.written += length - 5;
        if model.written < output.len() {
            for _ in 5..length {
                model.update_literal(symbol);
            }
        }
        Ok(())
    }

    #[allow(clippy::too_many_arguments)]
    fn check_run(
        length: usize,
        byte: u8,
        output_length: usize,
        mode: u8,
        order: usize,
        counter: u32,
        position: usize,
        filled: u32,
        near_rescale: bool,
    ) {
        let class = if length < 512 {
            0
        } else if length < 65_792 {
            1
        } else {
            2
        };
        let encoded = (length - 256) as u32;
        let mut input = Vec::new();
        if class == 2 {
            input.push((encoded >> 16) as u8);
        }
        if class >= 1 {
            input.push((encoded >> 8) as u8);
        }
        input.extend_from_slice(&[encoded as u8, byte, 0, 0, 0, 0]);
        let prepare = || {
            let mut model = Model::new(8).unwrap();
            model.mode = mode;
            model.delay = mode.wrapping_sub(1) & 3;
            model.order = order;
            model.counter = counter;
            model.position = position;
            model.filled = filled;
            model.written = 3;
            model.hash = 0x017f80ff;
            model.context = 193;
            model.sign = counter & 1 == 0;
            model.raw = true;
            model.excluded = true;
            model.run_lengths = std::array::from_fn(|i| u16::from(i > class));
            for (i, value) in model.dictionary.iter_mut().enumerate() {
                *value = i as u8;
            }
            if near_rescale {
                for (context, row) in model.literals.iter_mut().enumerate() {
                    row.add(context as u8, 0x3fff - 256);
                }
            }
            model
        };
        let mut actual = prepare();
        let mut expected = prepare();
        let mut actual_range = Range::new(&input).unwrap();
        let mut expected_range = Range::new(&input).unwrap();
        let mut actual_output = vec![0xa5; output_length + 3];
        let mut expected_output = actual_output.clone();
        assert_eq!(
            actual.run(&mut actual_range, &mut actual_output),
            scalar_run(&mut expected, &mut expected_range, &mut expected_output)
        );
        assert_eq!(actual_output, expected_output);
        assert_eq!(
            actual, expected,
            "length={length} mode={mode} order={order} counter={counter} output={output_length} position={position}"
        );
        assert_eq!(actual.written, length + 3);
        assert_eq!(
            (
                actual_range.input,
                actual_range.buffer,
                actual_range.buffered,
                actual_range.code,
                actual_range.span
            ),
            (
                expected_range.input,
                expected_range.buffer,
                expected_range.buffered,
                expected_range.code,
                expected_range.span
            )
        );
    }

    #[test]
    fn run_matches_scalar_modes_history_counter_and_member_limits() {
        for mode in 0..=5 {
            for order in 0..4 {
                for byte in [0, 1, 127, 128, 255] {
                    for counter in [0, u32::MAX - 2] {
                        for output in [0, 1, 4, 5, 520, 521, 522, 777] {
                            check_run(521, byte, output, mode, order, counter, 993, 733, false);
                        }
                    }
                }
            }
        }
    }

    #[test]
    fn run_matches_scalar_dictionary_wrap_and_saturation() {
        for mode in 0..=5 {
            for position in [0, 768, 769, 1023] {
                for filled in [31, 768, 769] {
                    check_run(256, 128, 257, mode, 3, 1, position, filled, false);
                }
            }
        }
    }

    #[test]
    fn run_matches_scalar_multiple_rescales_and_long_terminal_runs() {
        for mode in 0..=5 {
            for order in 0..4 {
                for length in [256, 511, 16_384, 131_072] {
                    check_run(
                        length,
                        0,
                        length + 1,
                        mode,
                        order,
                        u32::MAX - 129,
                        1023,
                        769,
                        true,
                    );
                }
                check_run(0x10000ff, 255, 5, mode, order, 0, 768, 31, true);
            }
        }
    }
}
