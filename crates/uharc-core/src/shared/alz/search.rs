//! Bounded binary-tree match search. Every position is an input offset.
use crate::{error::CodecError, shared::lzp::reset_vec};

#[derive(Clone, Copy, Debug)]
pub(crate) struct Match {
    pub len: usize,
    pub token: usize,
    pub slot: usize,
    pub distance: u32,
}
impl Default for Match {
    fn default() -> Self {
        Self {
            len: 0,
            token: 1,
            slot: 255,
            distance: u32::MAX,
        }
    }
}
#[derive(Default)]
pub(crate) struct Search {
    heads: Vec<u32>,
    tree: Vec<u32>,
    included: Vec<u8>,
    mask: usize,
    depth: usize,
    fed: usize,
    last: usize,
    lengths: Vec<u32>,
    longest: usize,
}
impl Search {
    pub fn prepare(
        &mut self,
        dictionary: usize,
        size: usize,
        level: usize,
    ) -> Result<(), CodecError> {
        reset_vec(&mut self.heads, 0x40000, u32::MAX)?;
        reset_vec(&mut self.tree, dictionary * 2, u32::MAX)?;
        reset_vec(&mut self.included, if level < 3 { size + 16 } else { 0 }, 0)?;
        reset_vec(&mut self.lengths, 256, 0)?;
        self.mask = dictionary - 1;
        self.depth = [0, 17, 28, 99][level];
        self.fed = 1;
        self.last = usize::MAX;
        self.longest = 2;
        Ok(())
    }
    pub fn include(&mut self, pos: usize) {
        if !self.included.is_empty() {
            self.included[pos] = 1;
        }
    }
    pub fn include_match(&mut self, pos: usize, count: usize, level: usize) {
        if self.included.is_empty() {
            return;
        }
        self.included[pos..pos + 2].fill(1);
        for p in pos + 2..pos + count {
            let tail = pos + count + 1 - p;
            let mask = [[3, 1], [1, 0]][level - 1][usize::from(tail < 6)];
            self.included[p] = u8::from(tail & mask == 0);
        }
        self.included[pos + count] = 1;
    }
    fn padded(&self, input: &[u8], pos: usize) -> u8 {
        if pos < input.len() {
            input[pos]
        } else if pos > self.mask && pos - (self.mask + 1) < input.len() {
            input[pos - (self.mask + 1)]
        } else {
            0
        }
    }
    fn insert(&mut self, input: &[u8], pos: usize, collect: Option<usize>) -> usize {
        let hash = ((usize::from(self.padded(input, pos + 1)) << 5)
            ^ usize::from(self.padded(input, pos))
            ^ (usize::from(self.padded(input, pos + 2)) << 10))
            & 0x3ffff;
        let mut q = self.heads[hash] as usize;
        self.heads[hash] = pos as u32;
        let mut left = (pos & self.mask) * 2;
        let mut right = left + 1;
        self.tree[left] = u32::MAX;
        self.tree[right] = u32::MAX;
        let limit = self.mask + 1 - 255;
        let (mut l0, mut l1, mut common, mut longest) = (0, 0, 0, 2);
        for _ in 0..self.depth {
            if q == u32::MAX as usize || pos - q > limit {
                break;
            }
            let node = (q & self.mask) * 2;
            let mut len = common;
            if pos + 255 <= input.len() {
                len += common_prefix(&input[pos + len..pos + 255], &input[q + len..q + 255]);
            } else {
                while len < 255 && self.padded(input, pos + len) == self.padded(input, q + len) {
                    len += 1;
                }
            }
            if let Some(max) = collect {
                let n = len.min(max);
                if self.lengths[n] == 0 {
                    self.lengths[n] = (pos - q) as u32;
                }
                longest = longest.max(n);
            }
            if len == 255 {
                self.tree[left] = self.tree[node];
                self.tree[right] = self.tree[node + 1];
                return longest;
            }
            if self.padded(input, pos + len) < self.padded(input, q + len) {
                self.tree[right] = q as u32;
                right = node;
                l1 = len;
                q = self.tree[right] as usize;
            } else {
                self.tree[left] = q as u32;
                left = node + 1;
                l0 = len;
                q = self.tree[left] as usize;
            }
            common = l0.min(l1);
        }
        self.tree[left] = u32::MAX;
        self.tree[right] = u32::MAX;
        longest
    }
    pub fn scan(&mut self, input: &[u8], pos: usize, recent: &[u32; 12]) -> Match {
        let max = (input.len() - pos).min(255);
        let mut found = Match::default();
        if max >= 2 {
            for (slot, &distance) in recent.iter().enumerate() {
                let r = distance as usize;
                if r == 0 || r > pos || input[pos + found.len] != input[pos - r + found.len] {
                    continue;
                }
                let mut n = 0;
                while n < max && input[pos + n] == input[pos - r + n] {
                    n += 1;
                }
                if n > found.len {
                    found = Match {
                        len: n,
                        token: if slot == 0 { 2 } else { 3 },
                        slot,
                        distance,
                    };
                    if n == max {
                        break;
                    }
                }
            }
        }
        if self.last != pos {
            while self.fed < pos {
                if self.included.is_empty() || self.included[self.fed] != 0 {
                    self.insert(input, self.fed, None);
                }
                self.fed += 1;
            }
            self.lengths.fill(0);
            self.longest = self.insert(input, pos, Some(max));
            self.fed = pos + 1;
            self.last = pos;
        }
        let mut longest = self.longest;
        if longest > 2 {
            let old_longest = longest;
            let mut reference = self.lengths[longest];
            for (len, limit) in [(3, 256), (4, 4096), (5, 65536), (6, 1048576)] {
                if self.lengths[len] >= limit {
                    self.lengths[len] = 0;
                }
            }
            if self.lengths[longest] == 0 {
                longest = 0;
            }
            for len in (3..old_longest).rev() {
                let shift = if reference < 1 << 21 {
                    if len <= 3 {
                        5
                    } else if len <= 6 {
                        4
                    } else if len <= 15 {
                        3
                    } else {
                        2
                    }
                } else if len <= 3 {
                    3
                } else if len <= 6 {
                    2
                } else {
                    1
                };
                reference >>= shift;
                if reference == 0 {
                    break;
                }
                if self.lengths[len] != 0 && reference > self.lengths[len] {
                    longest = len;
                    reference = self.lengths[len];
                }
            }
            let distance = self.lengths[longest];
            let gap = longest.saturating_sub(found.len);
            let adopt = found.token == 1
                || (longest > found.len
                    && (gap >= 6
                        || (distance != 0 && distance < REFINE[gap * 4 + bucket(found.slot)])));
            if adopt {
                found = Match {
                    len: longest,
                    token: 1,
                    slot: 255,
                    distance,
                };
            }
        }
        found
    }
}

/// Count equal bytes without reading beyond either slice. Little-endian words
/// put the first differing byte at the least-significant differing bit on every
/// host; immutable slices also allow overlapping candidate/input windows.
#[inline]
fn common_prefix(left: &[u8], right: &[u8]) -> usize {
    let limit = left.len().min(right.len());
    if limit < 8 {
        return prefix_words(left, right);
    }
    let a = u64::from_le_bytes(left[..8].try_into().unwrap());
    let b = u64::from_le_bytes(right[..8].try_into().unwrap());
    let different = a ^ b;
    if different != 0 {
        return (different.trailing_zeros() / 8) as usize;
    }
    let mut matched = 8;
    while matched + 16 <= limit {
        let a: &[u8; 16] = left[matched..matched + 16].try_into().unwrap();
        let b: &[u8; 16] = right[matched..matched + 16].try_into().unwrap();
        let different = a.iter().zip(b).fold(0u8, |bits, (a, b)| bits | (a ^ b));
        if different != 0 {
            let low = u64::from_le_bytes(a[..8].try_into().unwrap())
                ^ u64::from_le_bytes(b[..8].try_into().unwrap());
            if low != 0 {
                return matched + (low.trailing_zeros() / 8) as usize;
            }
            let high = u64::from_le_bytes(a[8..].try_into().unwrap())
                ^ u64::from_le_bytes(b[8..].try_into().unwrap());
            return matched + 8 + (high.trailing_zeros() / 8) as usize;
        }
        matched += 16;
    }
    matched + prefix_words(&left[matched..limit], &right[matched..limit])
}

#[inline]
fn prefix_words(left: &[u8], right: &[u8]) -> usize {
    let limit = left.len().min(right.len());
    let mut matched = 0;
    while matched + 8 <= limit {
        let a = u64::from_le_bytes(left[matched..matched + 8].try_into().unwrap());
        let b = u64::from_le_bytes(right[matched..matched + 8].try_into().unwrap());
        let different = a ^ b;
        if different != 0 {
            return matched + (different.trailing_zeros() / 8) as usize;
        }
        matched += 8;
    }
    while matched < limit && left[matched] == right[matched] {
        matched += 1;
    }
    matched
}

fn bucket(slot: usize) -> usize {
    if slot == 255 {
        2
    } else {
        [0, 1, 1, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3]
            .get(slot)
            .copied()
            .unwrap_or(3)
    }
}
const REFINE: [u32; 24] = [
    0,
    0,
    0,
    0,
    4,
    8,
    128,
    1024,
    16,
    64,
    1024,
    8192,
    64,
    256,
    8192,
    u32::MAX,
    256,
    2048,
    u32::MAX,
    u32::MAX,
    2048,
    u32::MAX,
    u32::MAX,
    u32::MAX,
];
const MAIN: [u32; 20] = [
    1,
    8,
    32,
    128,
    32,
    256,
    1024,
    4096,
    1024,
    8192,
    32768,
    131072,
    65536,
    524288,
    2097152,
    8388608,
    u32::MAX,
    u32::MAX,
    u32::MAX,
    u32::MAX,
];
const EXTENDED: [u32; 32] = [
    1, 1, 1, 1, 4, 32, 128, 512, 128, 1024, 4096, 16384, 1024, 8192, 32768, 131072, 2048, 32768,
    131072, 524288, 4096, 65536, 262144, 1048576, 8192, 131072, 524288, 2097152, 16384, 262144,
    1048576, 4194304,
];
pub(crate) fn prefer_current(current: Match, next: Match) -> bool {
    if current.len < 2 {
        return false;
    }
    if current.len < next.len {
        let gap = next.len - current.len;
        if next.token != 1 {
            current.token == 2 && next.token != current.token && gap < 3
        } else if current.token == 1 {
            gap < 6 && (next.distance >> [0, 0, 3, 7, 12, 18][gap]) > current.distance
        } else {
            next.distance >= EXTENDED[gap.min(7) * 4 + bucket(current.slot)]
        }
    } else if current.token == 1 && next.token == 1 {
        let gap = current.len - next.len;
        gap >= 4 || (current.distance >> [4, 8, 12, 16][gap]) <= next.distance
    } else if current.token != 1 {
        true
    } else {
        current.distance < MAIN[(current.len - next.len).min(4) * 4 + bucket(next.slot)]
    }
}

#[cfg(test)]
mod tests {
    use super::common_prefix;

    #[test]
    fn first_difference_at_every_search_length_alignment_and_bit() {
        for alignment in 0..8 {
            let left: Vec<u8> = (0..272).map(|i| (i * 29 + 17) as u8).collect();
            for length in 0..=255 {
                let a = &left[alignment..alignment + length];
                assert_eq!(common_prefix(a, a), length);
                for mismatch in 0..length {
                    let mut right = left.clone();
                    right[alignment + mismatch] ^= 1 << (mismatch % 8);
                    let b = &right[alignment..alignment + length];
                    for known in [0, mismatch / 2, mismatch] {
                        assert_eq!(
                            common_prefix(&a[known..], &b[known..]),
                            mismatch - known,
                            "alignment={alignment} length={length} mismatch={mismatch} known={known}"
                        );
                    }
                }
            }
        }
    }

    #[test]
    fn bounded_prefixes_handle_overlap_shorter_slices_and_repetition() {
        for period in [1, 2, 3, 7, 8, 9, 16, 31, 255] {
            let input: Vec<u8> = (0..1024).map(|i| (i % period) as u8).collect();
            for distance in 1..=256 {
                for length in [0, 1, 2, 7, 8, 9, 15, 16, 17, 254, 255] {
                    let a = &input[512..512 + length];
                    let b = &input[512 - distance..512 - distance + length];
                    let expected = a.iter().zip(b).take_while(|(a, b)| a == b).count();
                    assert_eq!(common_prefix(a, b), expected);
                    let short = length / 2;
                    assert_eq!(common_prefix(a, &b[..short]), expected.min(short));
                    assert_eq!(common_prefix(&a[..short], b), expected.min(short));
                }
            }
        }
    }

    #[test]
    fn prefix_respects_vector_lanes_and_independent_slice_bounds() {
        // Wrong mismatch lane or reading a full chunk past either end changes
        // this independent byte-iterator result (or panics at an exact bound).
        for left_start in 0..16 {
            for right_start in 0..16 {
                for length in (0..=40).chain([63, 64, 65, 127, 128, 129, 254, 255, 256]) {
                    let left: Vec<u8> = (0..left_start + length).map(|i| (i * 29) as u8).collect();
                    let a = &left[left_start..];
                    let mut right = vec![0; right_start];
                    right.extend_from_slice(a);
                    for mismatch in 0..=length {
                        if mismatch < length {
                            right[right_start + mismatch] ^= 0x81;
                        }
                        let b = &right[right_start..];
                        for end in [length, length.saturating_sub(1), length / 2] {
                            let expected = a
                                .iter()
                                .zip(&b[..end])
                                .position(|(x, y)| x != y)
                                .unwrap_or(end);
                            assert_eq!(common_prefix(a, &b[..end]), expected);
                            assert_eq!(common_prefix(&b[..end], a), expected);
                        }
                        if mismatch < length {
                            right[right_start + mismatch] ^= 0x81;
                        }
                    }
                }
            }
        }
        let a = [0x5au8; 4096];
        for mismatch in [0, 7, 8, 15, 16, 23, 24, 31, 32, 255, 1023, 4095, 4096] {
            let mut b = a;
            if mismatch < b.len() {
                b[mismatch] ^= 1;
            }
            assert_eq!(common_prefix(&a, &b), mismatch);
        }
    }

    #[test]
    fn frozen_search_decisions_preserve_order_inclusion_and_padding() {
        let expected = include_bytes!(concat!(
            env!("CARGO_MANIFEST_DIR"),
            "/../../tests/fixtures/rust-native/alz/search/decisions.bin"
        ));
        let actual = decision_trace();
        assert_eq!(actual.len(), expected.len());
        for (index, (actual, expected)) in actual
            .as_chunks::<17>()
            .0
            .iter()
            .zip(expected.as_chunks::<17>().0.iter())
            .enumerate()
        {
            assert_eq!(actual, expected, "search decision {index}");
        }
    }
    fn decision_trace() -> Vec<u8> {
        let mut trace = Vec::new();
        for level in 1..=3 {
            for dictionary in [512, 1024] {
                for kind in 0..4 {
                    let mut seed = 0x1234_5678u32;
                    let input: Vec<u8> = (0..2048)
                        .map(|i| {
                            seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                            match kind {
                                0 => (seed >> 24) as u8,
                                1 => (i % 7) as u8,
                                2 => {
                                    if i % 32 < 8 {
                                        (i % 8) as u8
                                    } else {
                                        (seed >> 27) as u8
                                    }
                                }
                                _ => {
                                    if i % 257 == 256 {
                                        (i / 257) as u8
                                    } else {
                                        (i % 251) as u8
                                    }
                                }
                            }
                        })
                        .collect();
                    let mut search = super::Search::default();
                    search.prepare(dictionary, input.len(), level).unwrap();
                    let mut previous = super::Match::default();
                    for pos in 1..input.len() {
                        let recent = [1, 2, 7, 16, 31, 255, 256, 257, 511, 512, 1023, u32::MAX];
                        let current = search.scan(&input, pos, &recent);
                        let cached = search.scan(&input, pos, &recent);
                        for found in [current, cached] {
                            trace.extend_from_slice(&(found.len as u16).to_le_bytes());
                            trace.push(found.token as u8);
                            trace.push(found.slot as u8);
                            trace.extend_from_slice(&found.distance.to_le_bytes());
                        }
                        trace.push(u8::from(super::prefer_current(previous, current)));
                        // Exercise both inclusion policies and feeding skipped positions.
                        if pos % 11 == 0 && current.len >= 2 {
                            search.include_match(pos, current.len, level);
                        } else if pos % 3 != 0 {
                            search.include(pos);
                        }
                        previous = current;
                    }
                }
            }
        }
        trace
    }
}
