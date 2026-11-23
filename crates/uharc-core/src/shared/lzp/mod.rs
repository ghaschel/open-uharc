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
        let distance = self.write_position.wrapping_sub(c.position) & self.mask;
        let mut length = 0;
        if distance != 0 {
            while length < (input.len() - self.position).min(255)
                && self.history_byte(c.position + length % distance)
                    == !input[self.position + length]
            {
                length += 1;
            }
        }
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
