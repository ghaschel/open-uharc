//! Stable dictionary indices for UHARC's LZW-style LZ78 variant.
//! Decoder/rebuild based on James Carruthers' MIT-licensed uharc-rs;
//! see THIRD-PARTY-NOTICES.md. Numeric code assignment is part of the format.
use crate::error::CodecError;
pub(crate) const NONE: usize = 256;
pub(crate) const RUN: usize = 257;
pub(crate) const FIRST: usize = 258;

/// Encoder-only acceleration for children of the 256 literal roots.
pub(crate) struct RootChildren {
    children: Vec<u16>,
    tails: [u16; 256],
}
impl Default for RootChildren {
    fn default() -> Self {
        Self {
            children: Vec::new(),
            tails: [NONE as u16; 256],
        }
    }
}
impl RootChildren {
    pub fn prepare(&mut self) -> Result<(), CodecError> {
        self.children
            .try_reserve(65536usize.saturating_sub(self.children.len()))
            .map_err(|_| CodecError::AllocationFailed)?;
        self.children.resize(65536, 0);
        self.clear();
        Ok(())
    }
    pub fn clear(&mut self) {
        // A missing tail also invalidates the entire row. Clear that row only
        // when its first child is inserted in the new dictionary generation.
        self.tails.fill(NONE as u16);
    }
    pub fn find(&self, root: usize, byte: u8) -> (usize, usize) {
        let tail = self.tails[root] as usize;
        if tail == NONE {
            return (NONE, NONE);
        }
        let child = self.children[root * 256 + usize::from(byte)] as usize;
        (if child == 0 { NONE } else { child }, tail)
    }
    pub fn insert(&mut self, root: usize, byte: u8, index: usize) {
        if self.tails[root] == NONE as u16 {
            self.children[root * 256..(root + 1) * 256].fill(0);
        }
        self.children[root * 256 + usize::from(byte)] = index as u16;
        self.tails[root] = index as u16;
    }
    pub fn rebuild(&mut self, dictionary: &Dictionary) -> Result<(), CodecError> {
        self.clear();
        // Pruning compacts and renumbers surviving entries. Rebuild from the
        // canonical chains, preserving their insertion order and final sibling.
        for root in 0..NONE {
            let mut child = dictionary.entries[root].link as usize;
            let mut steps = 0;
            while child != NONE {
                if child >= dictionary.next || steps >= dictionary.entries.len() {
                    return Err(CodecError::InvalidData);
                }
                let entry = &dictionary.entries[child];
                self.insert(root, entry.byte, child);
                child = entry.parent as usize;
                steps += 1;
            }
        }
        Ok(())
    }
}
#[derive(Clone, Copy, Default)]
pub(crate) struct Entry {
    /// First child in the encoder; temporary child list during decoder rebuild.
    pub link: u16,
    /// Next sibling in the encoder; prefix code in the decoder.
    pub parent: u16,
    pub byte: u8,
}
#[derive(Default)]
pub(crate) struct Dictionary {
    pub entries: Vec<Entry>,
    pub next: usize,
    pub width: u32,
    pub literals: u32,
    pub previous: usize,
}
impl Dictionary {
    pub fn prepare(&mut self, order: u8, encoding: bool) -> Result<(), CodecError> {
        if !(2..=7).contains(&order) {
            return Err(CodecError::UnsupportedOrder(order));
        }
        let capacity = 1usize << (order + 8);
        self.entries
            .try_reserve(capacity.saturating_sub(self.entries.len()))
            .map_err(|_| CodecError::AllocationFailed)?;
        self.entries.resize(capacity, Entry::default());
        self.entries.fill(Entry::default());
        self.reset(encoding);
        Ok(())
    }
    pub fn reset(&mut self, encoding: bool) {
        for (i, entry) in self.entries[..FIRST].iter_mut().enumerate() {
            *entry = Entry {
                link: NONE as u16,
                parent: NONE as u16,
                byte: i as u8,
            };
        }
        self.next = if encoding { FIRST } else { RUN };
        self.width = 9;
        self.literals = 0;
        self.previous = NONE;
    }
    fn advance_free(&mut self) -> Result<(), CodecError> {
        loop {
            self.next += 1;
            if self.next >= self.entries.len() {
                return Err(CodecError::InvalidData);
            }
            if self.entries[self.next].link == 0 {
                return Ok(());
            }
        }
    }
    fn compact(&mut self) -> Result<(), CodecError> {
        let mut i = 0;
        while i < self.next {
            for parent in [false, true] {
                let from = if parent {
                    self.entries[i].parent as usize
                } else {
                    self.entries[i].link as usize
                };
                if from != NONE && from > self.next {
                    let entry = *self.entries.get(from).ok_or(CodecError::InvalidData)?;
                    self.entries[self.next] = entry;
                    if parent {
                        self.entries[i].parent = self.next as u16;
                    } else {
                        self.entries[i].link = self.next as u16;
                    }
                    self.entries[from].link = 0;
                    self.advance_free()?;
                }
            }
            i += 1;
        }
        Ok(())
    }
    fn shrink_width(&mut self) {
        while self.width > 9 && (1usize << (self.width - 1)) >= self.next {
            self.width -= 1;
        }
    }
    pub fn rebuild_encoder(&mut self) -> Result<(), CodecError> {
        for i in 0..self.next {
            if self.entries[i].link == 0 {
                continue;
            }
            let mut child = self.entries[i].link as usize;
            while child != NONE && self.entries[child].link == NONE as u16 {
                self.entries[child].link = 0;
                child = self.entries[child].parent as usize;
            }
            self.entries[i].link = child as u16;
            let mut sibling = self.entries[i].parent as usize;
            while sibling != NONE && self.entries[sibling].link == NONE as u16 {
                self.entries[sibling].link = 0;
                sibling = self.entries[sibling].parent as usize;
            }
            self.entries[i].parent = sibling as u16;
        }
        self.next = FIRST - 1;
        self.advance_free()?;
        self.compact()?;
        self.shrink_width();
        Ok(())
    }
    pub fn rebuild_decoder(&mut self) -> Result<(), CodecError> {
        for i in (FIRST..self.next).rev() {
            let parent = self.entries[i].parent as usize;
            if parent >= self.entries.len() {
                return Err(CodecError::InvalidData);
            }
            if self.entries[parent].link == NONE as u16 {
                self.entries[parent].link = 0;
            }
            if self.entries[i].link == NONE as u16 {
                self.entries[i].link = 0;
                self.next = self.next.min(i);
            } else {
                if self.entries[i].link == 0 {
                    self.entries[i].link = NONE as u16;
                }
                if self.entries[parent].link == 0 {
                    self.entries[parent].link = NONE as u16;
                }
                self.entries[i].parent = self.entries[parent].link;
                self.entries[parent].link = i as u16;
            }
        }
        for entry in &mut self.entries[..FIRST] {
            if entry.link == 0 {
                entry.link = NONE as u16;
            }
        }
        self.compact()?;
        for i in 0..self.next {
            let mut child = self.entries[i].link as usize;
            self.entries[i].link = NONE as u16;
            let mut steps = 0;
            while child != NONE {
                if child >= self.next || steps >= self.entries.len() {
                    return Err(CodecError::InvalidData);
                }
                let sibling = self.entries[child].parent as usize;
                self.entries[child].parent = i as u16;
                child = sibling;
                steps += 1;
            }
        }
        self.shrink_width();
        self.next -= 1;
        self.previous = NONE;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn check_roots(dictionary: &Dictionary, roots: &RootChildren) {
        for root in 0..NONE {
            for byte in 0..=255 {
                let mut child = dictionary.entries[root].link as usize;
                let mut tail = NONE;
                while child != NONE && dictionary.entries[child].byte != byte {
                    tail = child;
                    child = dictionary.entries[child].parent as usize;
                }
                let cached = roots.find(root, byte);
                assert_eq!(cached.0, child, "root {root}, byte {byte}");
                if child == NONE {
                    assert_eq!(cached.1, tail);
                }
            }
        }
    }

    #[test]
    fn root_index_tracks_insertion_compaction_and_reset() {
        let mut dictionary = Dictionary::default();
        let mut roots = RootChildren::default();
        for order in [2, 4, 3, 2] {
            dictionary.prepare(order, true).unwrap();
            roots.prepare().unwrap();
            check_roots(&dictionary, &roots);
            while dictionary.next < dictionary.entries.len() {
                let index = dictionary.next;
                let n = index - FIRST;
                let parent = if n.is_multiple_of(3) {
                    (n / 3) % 8
                } else {
                    index - 1
                };
                let byte = (n / 24) as u8;
                let mut tail = dictionary.entries[parent].link as usize;
                if tail == NONE {
                    dictionary.entries[parent].link = index as u16;
                } else {
                    while dictionary.entries[tail].parent as usize != NONE {
                        tail = dictionary.entries[tail].parent as usize;
                    }
                    dictionary.entries[tail].parent = index as u16;
                }
                dictionary.entries[index] = Entry {
                    link: NONE as u16,
                    parent: NONE as u16,
                    byte,
                };
                if parent < NONE {
                    roots.insert(parent, byte, index);
                }
                if index == 1 << dictionary.width {
                    dictionary.width += 1;
                }
                dictionary.next += 1;
            }
            check_roots(&dictionary, &roots);
            dictionary.rebuild_encoder().unwrap();
            assert!(dictionary.next < dictionary.entries.len());
            roots.rebuild(&dictionary).unwrap();
            check_roots(&dictionary, &roots);
            dictionary.reset(true);
            roots.clear();
            check_roots(&dictionary, &roots);
        }
    }
}
