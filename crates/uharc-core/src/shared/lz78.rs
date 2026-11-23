//! Stable dictionary indices for UHARC's LZW-style LZ78 variant.
//! Decoder/rebuild based on James Carruthers' MIT-licensed uharc-rs;
//! see THIRD-PARTY-NOTICES.md. Numeric code assignment is part of the format.
use crate::error::CodecError;
pub(crate) const NONE: usize = 256;
pub(crate) const RUN: usize = 257;
pub(crate) const FIRST: usize = 258;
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
