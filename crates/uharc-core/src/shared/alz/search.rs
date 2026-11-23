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
                while len < 255 && input[pos + len] == input[q + len] {
                    len += 1;
                }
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
