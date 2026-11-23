//! Sliding histograms used to locate a change in multimedia class.
#[derive(Clone)]
pub(crate) struct BlockLength {
    pub totals: [u32; 5],
    previous: [u32; 5],
    first: [[u32; 256]; 5],
    second: [[u32; 256]; 5],
    ring: [[u8; 2048]; 5],
    current: usize,
}
impl Default for BlockLength {
    fn default() -> Self {
        Self {
            totals: [0; 5],
            previous: [0; 5],
            first: [[0; 256]; 5],
            second: [[0; 256]; 5],
            ring: [[0; 2048]; 5],
            current: 0,
        }
    }
}
impl BlockLength {
    pub fn roll(&mut self) {
        self.totals = self.previous;
    }
    pub fn scan(&mut self, bytes: &[u8]) -> usize {
        if bytes.len() <= 2048 {
            return bytes.len();
        }
        self.totals.fill(0);
        self.previous.fill(0);
        self.first.fill([0; 256]);
        self.second.fill([0; 256]);
        for class in 0..5 {
            for k in 0..2048 {
                let delta = if class != 0 && k >= class {
                    bytes[k].wrapping_sub(bytes[k - class])
                } else {
                    bytes[k]
                };
                self.ring[class][k] = delta;
                if k < 1024 {
                    self.first[class][delta as usize] += 1;
                } else {
                    self.second[class][delta as usize] += 1;
                }
            }
            self.totals[class] = self.first[class].iter().map(|n| n * n).sum();
            self.previous[class] = self.second[class].iter().map(|n| n * n).sum();
        }
        for position in 2048..bytes.len() {
            let at = position & 2047;
            let opposite = (at + 1024) & 2047;
            for class in 0..5 {
                let old = self.ring[class][at] as usize;
                let added = self.ring[class][opposite] as usize;
                let new = if class != 0 {
                    bytes[position].wrapping_sub(bytes[position - class])
                } else {
                    bytes[position]
                } as usize;
                let f = self.first[class][old];
                self.totals[class] =
                    self.totals[class].wrapping_sub(f.wrapping_mul(2).wrapping_sub(1));
                self.first[class][old] = f.wrapping_sub(1);
                let f = self.first[class][added];
                self.totals[class] =
                    self.totals[class].wrapping_add(f.wrapping_mul(2).wrapping_add(1));
                self.first[class][added] = f.wrapping_add(1);
                let g = self.second[class][added];
                self.previous[class] =
                    self.previous[class].wrapping_sub(g.wrapping_mul(2).wrapping_sub(1));
                self.second[class][added] = g.wrapping_sub(1);
                self.ring[class][at] = new as u8;
                let g = self.second[class][new];
                self.previous[class] =
                    self.previous[class].wrapping_add(g.wrapping_mul(2).wrapping_add(1));
                self.second[class][new] = g.wrapping_add(1);
            }
            let mut best = [0, 0];
            for (i, table) in [&self.totals, &self.previous].into_iter().enumerate() {
                for class in 1..5 {
                    if table[class] > table[best[i]] {
                        best[i] = class;
                    }
                }
                if best[i] != self.current
                    && table[best[i]].wrapping_mul(3) < table[self.current].wrapping_mul(4)
                {
                    best[i] = self.current;
                }
            }
            self.current = best[0];
            if best[0] != best[1] {
                return position - 512;
            }
        }
        bytes.len()
    }
}
