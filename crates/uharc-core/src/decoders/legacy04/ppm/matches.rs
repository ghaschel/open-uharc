//! Bounded dictionary match search and copied-token maintenance.
use super::{
    length::LengthEvent,
    literal::Excluded,
    model::{MatchHead, Ppm},
    tables::T43404C,
};
use crate::{error::CodecError, shared::rangecoder::RangeDecoder};
pub(super) fn hashes(words: [u32; 3]) -> (usize, usize) {
    let [a, b, c] = words;
    (
        ((a >> 13) ^ a) as usize & 0x3ffff,
        (((a ^ (a >> 15)) << 4) ^ ((b ^ (b >> 15)) << 6) ^ c ^ (c >> 15)) as usize & 0x3ffff,
    )
}
impl Ppm {
    pub fn match_token(
        &mut self,
        reader: &mut RangeDecoder<'_>,
        output: &mut [u8],
        written: &mut usize,
    ) -> Result<bool, CodecError> {
        let mask = self.dictionary.len() - 1;
        let cursor = self.cursor;
        let (short_hash, long_hash) = hashes(self.history.words);
        let pair = self.deep[long_hash];
        let mut matched = 0;
        let mut position = 0;
        for source in pair.into_iter().rev() {
            if source == u32::MAX {
                continue;
            }
            let source = source as usize;
            if source.wrapping_sub(cursor) & mask < 0x140 {
                continue;
            }
            if self.dictionary[cursor.wrapping_sub(12) & mask]
                != self.dictionary[source.wrapping_sub(12) & mask]
            {
                continue;
            }
            let mut length = 0;
            while length < 64
                && self.dictionary[cursor.wrapping_sub(length + 1) & mask]
                    == self.dictionary[source.wrapping_sub(length + 1) & mask]
            {
                length += 1;
            }
            if length >= matched {
                matched = length;
                position = source;
            }
        }
        self.deep[long_hash] = [cursor as u32, pair[0]];
        let mut class = if matched >= 12 { 21 } else { 0 };
        let mut repeat = false;
        if self.match_streak != 0 {
            position = cursor.wrapping_sub(self.match_distance as usize) & mask;
            class = 80 + usize::from(self.match_streak > 2);
            repeat = true;
        }
        if class == 0 {
            position = cursor.wrapping_sub(self.match_distance as usize) & mask;
            if position.wrapping_sub(cursor) & mask >= 0x104 {
                let key = u32::from_be_bytes(std::array::from_fn(|i| {
                    self.dictionary[position.wrapping_sub(4).wrapping_add(i) & mask]
                }));
                let word = self.history.words[0];
                if key & 65535 == word & 65535
                    || key & 0xffff00ff == word & 0xffff00ff
                    || key & 0xffffff00 == word & 0xffffff00
                {
                    class = 11;
                    repeat = true;
                }
            }
            if class == 0 {
                let head = self.shallow[short_hash];
                if head.key == self.history.words[0] {
                    position = head.position as usize;
                    class = usize::from(head.position != u32::MAX);
                } else if position != u32::MAX as usize {
                    class = 31;
                }
            }
        }
        self.shallow[short_hash] = MatchHead {
            position: cursor as u32,
            key: self.history.words[0],
        };
        if class == 0 || position.wrapping_sub(cursor) & mask < 256 {
            self.match_streak = 0;
            return Ok(false);
        }
        if self.match_streak == 0 {
            class = if self.last_length[short_hash] == 0 {
                class + self.lengths.context as usize + 39
            } else {
                class + self.lengths.context as usize - 1
            };
        }
        if let Some(excluded) = self.excluded_position
            && self.dictionary[excluded] == self.dictionary[position]
        {
            self.lengths.update(class, 2)?;
            self.last_length[short_hash] = 0;
            self.match_streak = 0;
            return Ok(false);
        }
        let stage = loop {
            match self.lengths.next(reader, class)? {
                LengthEvent::Group(group) => self.history.select_group(group)?,
                LengthEvent::Length(stage) => break stage,
            }
        };
        if stage != 1 {
            self.last_length[short_hash] = 0;
            self.match_streak = 0;
            return Ok(false);
        }
        let quotient = self.lists.hits.wrapping_mul(4) / self.lists.observations;
        let mut exclude_to = *T43404C
            .get(if repeat { 0x30 } else { 0x40 } + quotient as usize)
            .ok_or(CodecError::InvalidData)?;
        let mut excluded = Excluded::default();
        if !repeat {
            exclude_to = exclude_to.wrapping_sub(u8::from(self.history.raw));
            if self.lists.confidence > self.lists.observations {
                exclude_to = 29;
            } else if self.history.alternate != 0 {
                exclude_to = exclude_to.wrapping_mul(2);
            }
            excluded.push(3)?;
        }
        while exclude_to > 7 {
            exclude_to -= 1;
            excluded.push(exclude_to)?;
        }
        let distance = cursor.wrapping_sub(position) & mask;
        let context = if self.match_streak == 0 {
            0x2fb + usize::from(!repeat && self.last_length[short_hash] >= 16)
        } else {
            0x2fd + usize::from(self.match_streak > 2)
        };
        let (length, _) =
            self.frequencies
                .decode_symbol(reader, context, 0x30c, excluded.as_slice())?;
        self.frequencies.update(context, 0x30c, length)?;
        self.match_distance = distance as u32;
        self.excluded_position = None;
        self.last_length[short_hash] = length;
        if length == 255 {
            self.match_streak = self.match_streak.wrapping_add(1);
        } else {
            if length >= 7 {
                self.excluded_position = Some((position + length as usize) & mask);
            }
            self.match_streak = 0;
        }
        let count = if length == 0 { 256 } else { length as usize };
        for i in 0..count {
            let symbol = self.dictionary[position];
            self.emit(symbol, count - i <= 8, output, written)?;
            position = (position + 1) & mask;
        }
        Ok(true)
    }
}
