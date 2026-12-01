//! Shared LZP history and prediction state. Each codec owns its tables.
mod model;
mod tables;
use crate::{
    error::CodecError,
    shared::rangecoder::{RangeDecoder, RangeEncoder},
};
use model::LiteralModel;
use tables::*;
#[derive(Clone, Copy)]
struct HashEntry {
    position: u32,
    signature: u32,
}
#[derive(Clone, Copy, Default)]
struct Decision {
    split: u16,
    total: u16,
}
impl Decision {
    fn update(&mut self, bit: bool) {
        if !bit {
            self.split += 64;
        }
        self.total += 64;
        if self.total >= 16384 {
            self.split = ((self.split + 1) >> 1).max(1);
            self.total = ((self.total + 2) >> 1).max(self.split + 1);
        }
    }
    fn encode(&mut self, w: &mut RangeEncoder, bit: bool) -> Result<(), CodecError> {
        let (low, freq) = if bit {
            (self.split, self.total - self.split)
        } else {
            (0, self.split)
        };
        w.encode(low.into(), freq.into(), self.total.into())?;
        self.update(bit);
        Ok(())
    }
    fn decode(&mut self, r: &mut RangeDecoder<'_>) -> Result<bool, CodecError> {
        let bit = r.binary(self.split.into(), self.total.into())?;
        self.update(bit);
        Ok(bit)
    }
}
#[derive(Default)]
pub(crate) struct LzpState {
    pub model: LiteralModel,
    ring: Vec<u8>,
    mask: usize,
    hash: Vec<HashEntry>,
    hash_seen: Vec<u8>,
    pair_seen: Vec<u8>,
    pair_positions: Vec<u32>,
    decisions: Vec<Decision>,
    ranks: Vec<[u16; 512]>,
    pub position: usize,
    run: u32,
    predicted: Option<usize>,
    previous_literal: Option<usize>,
    history: u32,
    write_position: usize,
    last_distance: usize,
    adjustment: u8,
}
pub(super) fn reset_vec<T: Clone>(v: &mut Vec<T>, len: usize, value: T) -> Result<(), CodecError> {
    if len > v.len() {
        v.try_reserve_exact(len - v.len())
            .map_err(|_| CodecError::AllocationFailed)?;
    }
    v.resize(len, value.clone());
    v.fill(value);
    Ok(())
}
#[derive(Clone, Copy)]
pub(crate) struct Candidate {
    position: usize,
    decision: usize,
    hash: usize,
    was_seen: u8,
    hash_candidate: bool,
}
impl LzpState {
    pub fn prepare(&mut self, order: u8) -> Result<(), CodecError> {
        if !(8..=23).contains(&order) {
            return Err(CodecError::UnsupportedOrder(order));
        }
        let size = 1usize << (order + 2);
        self.mask = size - 1;
        reset_vec(&mut self.ring, size, 0)?;
        reset_vec(
            &mut self.hash,
            262144,
            HashEntry {
                position: u32::MAX,
                signature: u32::MAX,
            },
        )?;
        reset_vec(&mut self.hash_seen, 262144, 0)?;
        reset_vec(&mut self.pair_seen, 65536, 0)?;
        reset_vec(&mut self.pair_positions, 65536, u32::MAX)?;
        reset_vec(&mut self.decisions, 50, Decision::default())?;
        reset_vec(&mut self.ranks, 10, [0; 512])?;
        self.model.prepare()?;
        self.reset();
        Ok(())
    }
    pub fn reset(&mut self) {
        if self.ring.is_empty() {
            return;
        }
        self.ring.fill(0);
        self.hash.fill(HashEntry {
            position: u32::MAX,
            signature: u32::MAX,
        });
        self.hash_seen.fill(0);
        self.pair_seen.fill(0);
        self.pair_positions.fill(u32::MAX);
        for (p, &(split, total)) in self.decisions.iter_mut().zip(&DECISION_SEEDS) {
            *p = Decision { split, total };
        }
        for (group, tree) in self.ranks.iter_mut().enumerate() {
            tree.fill(2560 - group as u16 * 64);
        }
        self.model.reset();
        self.position = 0;
        self.run = 0;
        self.predicted = None;
        self.previous_literal = None;
        self.history = 0;
        self.write_position = 0;
        self.last_distance = u32::MAX as usize;
        self.adjustment = 0;
    }
    pub fn reset_models(&mut self) {
        self.model.reset();
        for p in &mut self.decisions {
            p.split = (p.split + 7) >> 3;
            p.total = (p.total + 15) >> 3;
        }
    }
    pub fn put(&mut self, byte: u8) {
        self.ring[self.write_position] = byte;
        self.history = self.history.wrapping_shl(8) | u32::from(byte);
        self.position += 1;
        self.write_position = (self.write_position + 1) & self.mask;
    }
    /// Copy spans that fit the initialized period and both ring boundaries.
    pub fn copy_plain_spans(
        &mut self,
        start: usize,
        count: usize,
        mut write: impl FnMut(usize, &[u8]),
    ) {
        let mut source = start & self.mask;
        let mut copied = 0;
        let distance = self.write_position.wrapping_sub(source) & self.mask;
        let distance = if distance == 0 {
            self.ring.len()
        } else {
            distance
        };
        if distance >= 16 {
            while count - copied >= 16 {
                let target = self.write_position;
                let span = (count - copied)
                    .min(distance)
                    .min(self.ring.len() - source)
                    .min(self.ring.len() - target);
                if span < 16 {
                    break;
                }
                self.ring.copy_within(source..source + span, target);
                write(self.position, &self.ring[target..target + span]);
                self.history = u32::from_be_bytes(
                    self.ring[target + span - 4..target + span]
                        .try_into()
                        .unwrap(),
                );
                self.position += span;
                self.write_position = (target + span) & self.mask;
                source = (source + span) & self.mask;
                copied += span;
            }
        }
        for i in copied..count {
            let byte = self.history_byte(start + i);
            write(self.position, &[byte]);
            self.put(byte);
        }
    }
    #[cfg(test)]
    fn copy_plain(&mut self, start: usize, count: usize, mut write: impl FnMut(usize, u8)) {
        self.copy_plain_spans(start, count, |position, bytes| {
            for (i, &byte) in bytes.iter().enumerate() {
                write(position + i, !byte);
            }
        });
    }
    pub fn history_byte(&self, position: usize) -> u8 {
        self.ring[position & self.mask]
    }
    pub fn literal_context(&self) -> usize {
        let lo = (self.history & 255) as usize;
        let hi = ((self.history >> 8) & 255) as usize;
        match self.history & 65535 {
            65535 => 314,
            0xd1df => 315,
            0xd3df => 316,
            _ if lo == 0xdf && TEXT_CLASS[hi] != 0 => 317,
            _ if TEXT_CLASS[lo] == 0 && TEXT_CLASS[hi] != 0 => lo + 123,
            _ => lo,
        }
    }
    pub fn excluded_literal(&self) -> Option<u8> {
        self.previous_literal.map(|p| self.history_byte(p))
    }
    pub fn after_literal(&mut self, byte: u8) {
        self.previous_literal = self
            .predicted
            .filter(|&p| byte == self.history_byte(p))
            .map(|p| (p + 1) & self.mask);
    }
    fn candidate_pair(&self, position: usize) -> usize {
        let next = (position + 1) & self.mask;
        ((self.history_byte(position) as usize) << 8)
            | if next != self.write_position {
                self.ring[next] as usize
            } else {
                0
            }
    }
    fn recent_evidence(&self, position: usize) -> bool {
        let recent = u32::from_be_bytes([
            self.history_byte(position.wrapping_sub(4)),
            self.history_byte(position.wrapping_sub(3)),
            self.history_byte(position.wrapping_sub(2)),
            self.history_byte(position.wrapping_sub(1)),
        ]);
        [0x0000ffff, 0xffff00ff, 0xffffff00]
            .into_iter()
            .any(|mask| recent & mask == self.history & mask)
    }
    pub fn candidate(&mut self) -> Option<Candidate> {
        let hash = ((self.history ^ (self.history >> 13)) & 0x3ffff) as usize;
        let entry = self.hash[hash];
        let was_seen = self.hash_seen[hash];
        let pair = (self.history & 65535) as usize;
        let pair_pos = self.pair_positions[pair];
        self.predicted = None;
        let mut position = self.write_position.wrapping_sub(self.last_distance) & self.mask;
        let mut decision = 0;
        let mut hash_candidate = false;
        if self.run != 0 {
            decision = 48 + usize::from(self.run > 2);
        } else if entry.position != u32::MAX && entry.signature == self.history {
            position = entry.position as usize & self.mask;
            decision = 1;
            hash_candidate = true;
        } else {
            if position.wrapping_sub(self.write_position) & self.mask >= 0x104
                && self.recent_evidence(position)
            {
                decision = 9;
            }
            if decision == 0 && pair_pos != u32::MAX {
                position = pair_pos as usize & self.mask;
                decision = 17;
            }
        }
        self.hash[hash] = HashEntry {
            position: self.write_position as u32,
            signature: self.history,
        };
        self.pair_positions[pair] = self.write_position as u32;
        if decision == 0 || position.wrapping_sub(self.write_position) & self.mask < 256 {
            self.run = 0;
            return None;
        }
        if self.run == 0 {
            decision = if was_seen == 0 {
                decision + 23
            } else {
                decision - 1
            };
            decision += self.adjustment as usize;
        }
        decision = decision.min(49);
        if self
            .previous_literal
            .is_some_and(|p| self.history_byte(p) == self.history_byte(position))
        {
            self.decisions[decision].update(true);
            self.adjust(true);
            self.run = 0;
            return None;
        }
        self.predicted = Some(position);
        Some(Candidate {
            position,
            decision,
            hash,
            was_seen,
            hash_candidate,
        })
    }
    fn adjust(&mut self, bit: bool) {
        self.adjustment = ADJUSTMENT[(self.adjustment as usize * 2 + usize::from(bit)) & 15];
    }
    fn reject(&mut self, c: Candidate) {
        self.hash_seen[c.hash] = 0;
        let pair = self.candidate_pair(c.position);
        self.pair_seen[pair] = 0;
        self.run = 0;
    }
    fn rank_context(&self, c: Candidate) -> (usize, u8) {
        let seen = self.pair_seen[self.candidate_pair(c.position)];
        let group = if self.run != 0 {
            8 + usize::from(self.run > 2)
        } else {
            TREE_GROUP[if c.hash_candidate { c.was_seen } else { seen } as usize] as usize
        };
        (group, seen)
    }
    pub fn encode_match(
        &mut self,
        w: &mut RangeEncoder,
        input: &[u8],
        c: Candidate,
    ) -> Result<Option<(usize, usize)>, CodecError> {
        let mut length = match_length(
            &self.ring,
            self.write_position,
            c.position,
            &input[self.position..],
        );
        while length > 0 && !RANK_PATH[length].0 {
            length -= 1;
        }
        let rejected = length == 0;
        self.decisions[c.decision].encode(w, rejected)?;
        self.adjust(rejected);
        if rejected {
            self.reject(c);
            return Ok(None);
        }
        let (group, seen) = self.rank_context(c);
        let (_, bits, path) = RANK_PATH[length];
        let mut state = 6u8;
        let mut result = 255u8;
        for i in 0..bits {
            let bit = (path >> i) & 1 != 0;
            let node = state as usize + usize::from(seen <= state) * 256;
            let split = self.ranks[group][node];
            w.encode_fixed12(
                if bit { split.into() } else { 0 },
                if bit {
                    4096 - u32::from(split)
                } else {
                    split.into()
                },
            )?;
            self.ranks[group][node] = if bit {
                split - (split >> 6)
            } else {
                split + ((4096 - split) >> 6)
            };
            if !bit {
                result = state;
            }
            state = RANK_NEXT[state as usize * 2 + usize::from(result > state)];
        }
        Ok(Some(self.accept(
            c,
            length as u8,
            input.len() - self.position,
        )))
    }
    pub fn decode_match(
        &mut self,
        r: &mut RangeDecoder<'_>,
        c: Candidate,
        remaining: usize,
    ) -> Result<Option<(usize, usize)>, CodecError> {
        let rejected = self.decisions[c.decision].decode(r)?;
        self.adjust(rejected);
        if rejected {
            self.reject(c);
            return Ok(None);
        }
        let (group, seen) = self.rank_context(c);
        let mut state = 6u8;
        let mut result = 255u8;
        // The immutable rank graph terminates for every branch in at most 16 steps.
        for _ in 0..16 {
            if state == 0 {
                return Ok(Some(self.accept(c, result, remaining)));
            }
            let node = state as usize + usize::from(seen <= state) * 256;
            let bit = r.adaptive_bit12(&mut self.ranks[group][node], 6)?;
            if !bit {
                result = state;
            }
            state = RANK_NEXT[state as usize * 2 + usize::from(result > state)];
        }
        Err(CodecError::InvalidData)
    }
    fn accept(&mut self, c: Candidate, symbol: u8, remaining: usize) -> (usize, usize) {
        self.hash_seen[c.hash] = symbol;
        let pair = self.candidate_pair(c.position);
        self.pair_seen[pair] = symbol;
        self.last_distance = self.write_position.wrapping_sub(c.position) & self.mask;
        let count = remaining.min(symbol as usize);
        if symbol == 255 {
            self.previous_literal = None;
            self.run = self.run.wrapping_add(1);
        } else {
            self.previous_literal = Some((c.position + count) & self.mask);
            self.run = 0;
        }
        (c.position, count)
    }
}
/// Literal models reset at selected member ends; dictionary history continues.
pub(crate) struct Boundaries<'a> {
    ends: &'a [u32],
    member: usize,
    pub next: usize,
    total: usize,
}
impl<'a> Boundaries<'a> {
    pub fn new(total: usize, ends: &'a [u32]) -> Result<Self, CodecError> {
        if total > u32::MAX as usize {
            return Err(CodecError::SizeLimitExceeded {
                size: total as u64,
                limit: u32::MAX as u64,
            });
        }
        if ends.windows(2).any(|p| p[0] > p[1]) || ends.last().is_some_and(|&n| n as usize != total)
        {
            return Err(CodecError::InvalidData);
        }
        let mut s = Self {
            ends,
            member: 0,
            next: 0,
            total,
        };
        s.advance();
        Ok(s)
    }
    pub fn advance(&mut self) {
        let target = self.next + (self.total - self.next).min(65536);
        while self.member < self.ends.len() && (self.ends[self.member] as usize) < target {
            self.member += 1;
        }
        if self.member == self.ends.len() {
            self.next = self.total;
            return;
        }
        self.next = self.ends[self.member] as usize;
        if self.member > 0 && self.member + 1 < self.ends.len() {
            let mut current = self.ends[self.member] - self.ends[self.member - 1];
            if current < 16384 {
                while self.member + 1 < self.ends.len() {
                    let next = self.ends[self.member + 1] - self.ends[self.member];
                    if next >= current {
                        break;
                    }
                    self.member += 1;
                    self.next = self.ends[self.member] as usize;
                    current = next;
                }
            }
        }
    }
}

// Compare only initialized history spans, stopping at both the ring and
// repeat-period boundary. Short periods retain the byte loop.
#[inline]
fn match_length(ring: &[u8], write: usize, start: usize, input: &[u8]) -> usize {
    let mask = ring.len() - 1;
    let distance = write.wrapping_sub(start) & mask;
    let limit = input.len().min(255);
    if distance == 0 || limit == 0 || ring[start] != !input[0] {
        return 0;
    }
    let mut length = 1;
    let short = limit.min(8);
    while length < short && ring[(start + length % distance) & mask] == !input[length] {
        length += 1;
    }
    if length < short || length == limit {
        return length;
    }
    if distance < 16 {
        while length < limit && ring[(start + length % distance) & mask] == !input[length] {
            length += 1;
        }
        return length;
    }
    while length < limit {
        let offset = length % distance;
        let position = (start + offset) & mask;
        let count = (limit - length)
            .min(distance - offset)
            .min(ring.len() - position);
        let matched = complemented_prefix(
            &ring[position..position + count],
            &input[length..length + count],
        );
        length += matched;
        if matched != count {
            break;
        }
    }
    length
}

#[inline]
fn complemented_prefix(history: &[u8], input: &[u8]) -> usize {
    let limit = history.len().min(input.len());
    let mut length = 0;
    while length + 8 <= limit {
        let different = u64::from_le_bytes(history[length..length + 8].try_into().unwrap())
            ^ !u64::from_le_bytes(input[length..length + 8].try_into().unwrap());
        if different != 0 {
            return length + (different.trailing_zeros() / 8) as usize;
        }
        length += 8;
    }
    while length < limit && history[length] == !input[length] {
        length += 1;
    }
    length
}

#[cfg(test)]
mod tests {
    use super::*;

    const DISTANCES: [usize; 18] = [
        0, 1, 2, 3, 7, 8, 15, 16, 17, 31, 32, 33, 127, 254, 255, 256, 511, 1023,
    ];

    fn history() -> LzpState {
        let mut state = LzpState::default();
        state.prepare(8).unwrap();
        for (i, byte) in state.ring.iter_mut().enumerate() {
            *byte = (i * 29 + i / 17) as u8;
        }
        state
    }

    fn setup(
        state: &mut LzpState,
        start: usize,
        distance: usize,
        tail: usize,
        mismatch: usize,
    ) -> (Vec<u8>, Candidate) {
        state.write_position = (start + distance) & state.mask;
        state.position = 16 + start % 16;
        let mut input = vec![0; state.position + tail];
        let period: Vec<u8> = (0..distance.max(1))
            .map(|i| state.ring[(start + i) & state.mask])
            .collect();
        for (byte, history) in input[state.position..]
            .iter_mut()
            .zip(period.iter().cycle())
        {
            *byte = !history;
        }
        if mismatch < tail {
            input[state.position + mismatch] ^= 1 << (mismatch % 8);
        }
        (
            input,
            Candidate {
                position: start,
                decision: (tail + start) % 50,
                hash: start,
                was_seen: tail as u8,
                hash_candidate: tail.is_multiple_of(2),
            },
        )
    }

    #[test]
    fn match_lanes_tails_periods_and_wrap_preserve_rank_lengths() {
        let mut state = history();
        let mut coder = RangeEncoder::new();
        for distance in DISTANCES {
            for start in [0, 1, 1007, 1008, 1017, 1023] {
                for tail in (0..=33).chain([63, 64, 65, 127, 128, 129, 254, 255, 256, 257]) {
                    for mismatch in 0..=tail.min(255) {
                        let (input, c) = setup(&mut state, start, distance, tail, mismatch);
                        let raw = if distance == 0 {
                            0
                        } else {
                            mismatch.min(tail).min(255)
                        };
                        assert_eq!(
                            match_length(
                                &state.ring,
                                state.write_position,
                                start,
                                &input[state.position..]
                            ),
                            raw
                        );
                        let length = (1..=raw).rev().find(|&n| RANK_PATH[n].0).unwrap_or(0);
                        coder.reset();
                        let actual = state.encode_match(&mut coder, &input, c).unwrap();
                        assert_eq!(
                            actual,
                            (length != 0).then_some((start, length)),
                            "distance={distance} start={start} tail={tail} mismatch={mismatch}"
                        );
                        assert_eq!(state.hash_seen[c.hash], length as u8);
                        assert_eq!(state.pair_seen[state.candidate_pair(start)], length as u8);
                    }
                }
            }
        }
    }

    #[test]
    fn match_state_and_coder_bytes_match_frozen_baseline() {
        // Frozen before changing the comparison at 45ab7af. The coder stream
        // also detects changes to decisions, rank probabilities and bit order.
        let mut state = history();
        let mut coder = RangeEncoder::new();
        let mut trace = Vec::new();
        let mut seed = 0x913c_52d7u32;
        for i in 0..16384 {
            seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
            let distance = DISTANCES[i % DISTANCES.len()];
            let start = (seed >> 16) as usize & 1023;
            let tail = i % 258;
            let mismatch = if i % 3 == 0 {
                tail
            } else {
                (seed as usize) % (tail + 1)
            };
            let (input, c) = setup(&mut state, start, distance, tail, mismatch);
            state.run = (i % 5) as u32;
            let result = state.encode_match(&mut coder, &input, c).unwrap();
            for value in [
                result.map_or(u32::MAX, |v| v.0 as u32),
                result.map_or(u32::MAX, |v| v.1 as u32),
                state.run,
                state.last_distance as u32,
                state.previous_literal.map_or(u32::MAX, |v| v as u32),
            ] {
                trace.extend_from_slice(&value.to_le_bytes());
            }
            trace.extend_from_slice(&[
                state.adjustment,
                state.hash_seen[c.hash],
                state.pair_seen[state.candidate_pair(start)],
            ]);
            trace.extend_from_slice(&state.decisions[c.decision].split.to_le_bytes());
            trace.extend_from_slice(&state.decisions[c.decision].total.to_le_bytes());
        }
        trace.extend_from_slice(&coder.finish().unwrap());
        assert_eq!(
            trace.as_slice(),
            include_bytes!("../../../../../tests/fixtures/rust-native/lzp/match/decisions.bin")
        );
    }
}

#[cfg(test)]
mod copy_tests {
    use super::*;

    #[test]
    fn plain_match_copy_preserves_period_emission_and_following_contexts() {
        for capacity in [32usize, 1024, 4096] {
            for window in [
                0usize,
                1,
                capacity / 2,
                capacity - 17,
                capacity - 2,
                capacity - 1,
            ] {
                for distance in [1, 2, 3, 7, 15, 16, 17, capacity / 2, capacity - 1, capacity] {
                    for count in [
                        0usize, 1, 2, 3, 4, 7, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129,
                        254, 255,
                    ] {
                        let ring: Vec<u8> =
                            (0..capacity).map(|i| ((i * 73) ^ (i >> 3)) as u8).collect();
                        let mask = capacity - 1;
                        let start = window.wrapping_sub(distance) & mask;
                        let expected: Vec<_> = (0..count)
                            .map(|i| ring[(start + i % distance) & mask])
                            .collect();
                        let make = || LzpState {
                            ring: ring.clone(),
                            mask,
                            write_position: window,
                            position: 12345,
                            history: 0x81ff02fe,
                            run: 7,
                            predicted: Some(17),
                            previous_literal: Some(3),
                            last_distance: 71,
                            adjustment: 9,
                            ..LzpState::default()
                        };
                        let mut actual = make();
                        let mut oracle = make();
                        let mut out = vec![0x69; count + 2];
                        let mut seen = Vec::new();
                        actual.copy_plain(start, count, |pos, byte| {
                            seen.push(pos);
                            out[pos - 12345 + 1] = byte;
                        });
                        for (i, &byte) in expected.iter().enumerate() {
                            assert_eq!(out[i + 1], !byte);
                            oracle.put(byte);
                        }
                        assert_eq!(out[0], 0x69);
                        assert_eq!(out[count + 1], 0x69);
                        assert_eq!(seen, (12345..12345 + count).collect::<Vec<_>>());
                        assert_eq!(
                            actual.ring, oracle.ring,
                            "{capacity}/{window}/{distance}/{count}"
                        );
                        assert_eq!(
                            (actual.position, actual.history, actual.write_position),
                            (oracle.position, oracle.history, oracle.write_position)
                        );
                        assert_eq!(
                            (
                                actual.run,
                                actual.predicted,
                                actual.previous_literal,
                                actual.last_distance,
                                actual.adjustment
                            ),
                            (7, Some(17), Some(3), 71, 9)
                        );
                        assert_eq!(actual.literal_context(), oracle.literal_context());
                        for byte in [0, 0x81, 0xff] {
                            actual.put(byte);
                            oracle.put(byte);
                        }
                        let next = actual.write_position.wrapping_sub(3) & mask;
                        actual.copy_plain(next, 33, |_, _| {});
                        for i in 0..33 {
                            let byte = oracle.history_byte(next + i);
                            oracle.put(byte);
                        }
                        assert_eq!(actual.ring, oracle.ring);
                        assert_eq!(
                            (
                                actual.position,
                                actual.history,
                                actual.write_position,
                                actual.literal_context()
                            ),
                            (
                                oracle.position,
                                oracle.history,
                                oracle.write_position,
                                oracle.literal_context()
                            )
                        );
                    }
                }
            }
        }
    }
}
