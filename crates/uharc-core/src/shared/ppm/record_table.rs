//! Keep each bucket's eight candidates adjacent while retaining wire-model indices.
use crate::{error::CodecError, shared::lzp::reset_vec};
use std::ops::{Index, IndexMut};

#[derive(Default)]
pub(crate) struct FirstRecords {
    buckets: Vec<[[u8; 32]; 8]>,
}

impl FirstRecords {
    pub fn reset(&mut self) -> Result<(), CodecError> {
        reset_vec(&mut self.buckets, 0x8000, [[0; 32]; 8])
    }

    pub fn get(&self, index: usize) -> Option<&[u8; 32]> {
        self.buckets.get(index & 0x7fff)?.get(index >> 15)
    }
}

impl Index<usize> for FirstRecords {
    type Output = [u8; 32];
    fn index(&self, index: usize) -> &Self::Output {
        &self.buckets[index & 0x7fff][index >> 15]
    }
}

impl IndexMut<usize> for FirstRecords {
    fn index_mut(&mut self, index: usize) -> &mut Self::Output {
        &mut self.buckets[index & 0x7fff][index >> 15]
    }
}

#[cfg(test)]
mod tests {
    use super::FirstRecords;

    #[test]
    fn candidate_banks_are_contiguous_with_stable_logical_indices() {
        let mut records = FirstRecords::default();
        assert!(records.get(0).is_none());
        records.reset().unwrap();
        for index in 0usize..0x40000 {
            records[index][..8].copy_from_slice(&(index as u64).to_le_bytes());
        }
        for index in 0usize..0x40000 {
            assert_eq!(
                &records.get(index).unwrap()[..8],
                &(index as u64).to_le_bytes()
            );
        }
        for bucket in [0, 1, 16383, 32767] {
            let base = records[bucket].as_ptr() as usize;
            for bank in 1..8 {
                assert_eq!(
                    records[bucket + bank * 32768].as_ptr() as usize - base,
                    bank * 32
                );
            }
        }
        for index in [0x40000, 0x40001, usize::MAX] {
            assert!(records.get(index).is_none());
        }
        records.reset().unwrap();
        assert!((0..0x40000).all(|i| records[i] == [0; 32]));
    }
}
