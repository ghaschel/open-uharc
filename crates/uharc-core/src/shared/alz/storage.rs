//! Fallible, contiguous ownership for ALZ models. Indices survive storage growth;
//! a borrowed model cannot coexist with a mutable growth operation.
use crate::error::CodecError;

#[derive(Debug)]
pub struct ArenaStorage<T> {
    models: Vec<T>,
}
impl<T> Default for ArenaStorage<T> {
    fn default() -> Self {
        Self::new()
    }
}
impl<T> ArenaStorage<T> {
    pub const fn new() -> Self {
        Self { models: Vec::new() }
    }
    pub fn len(&self) -> usize {
        self.models.len()
    }
    pub fn is_empty(&self) -> bool {
        self.models.is_empty()
    }
    pub fn get(&self, index: usize) -> Option<&T> {
        self.models.get(index)
    }
    pub fn get_mut(&mut self, index: usize) -> Option<&mut T> {
        self.models.get_mut(index)
    }
    pub fn as_mut_slice(&mut self) -> &mut [T] {
        &mut self.models
    }
    pub fn clear(&mut self) {
        self.models.clear();
    }
    /// Preserve existing models on reservation or construction failure. Any
    /// models constructed by the failed attempt are dropped before returning.
    pub fn try_grow_to(
        &mut self,
        count: usize,
        mut create: impl FnMut() -> Result<T, CodecError>,
    ) -> Result<(), CodecError> {
        let previous = self.models.len();
        if count <= previous {
            return Ok(());
        }
        self.models
            .try_reserve(count - previous)
            .map_err(|_| CodecError::AllocationFailed)?;
        while self.models.len() < count {
            match create() {
                Ok(model) => self.models.push(model),
                Err(error) => {
                    self.models.truncate(previous);
                    return Err(error);
                }
            }
        }
        Ok(())
    }
}
