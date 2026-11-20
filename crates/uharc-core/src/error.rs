//! Errors shared by the portable codecs.

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CodecError {
    InvalidData,
    AllocationFailed,
}
