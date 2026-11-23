//! Errors shared by the portable codecs.

use std::fmt;

/// Codec/setting failures, independent of the CLI's numeric exit statuses.
/// Existing codecs retain their current error behavior until their migration;
/// new variants let checked readers and owned buffers describe failures without
/// introducing another C status protocol. Format messages outside hot loops.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CodecError {
    /// Malformed data, retaining the existing RLE error contract.
    InvalidData,
    UnexpectedEndOfInput,
    UnsupportedOrder(u8),
    UnsupportedVersion(u8),
    InvalidDictionarySize {
        kib: u32,
    },
    SizeLimitExceeded {
        size: u64,
        limit: u64,
    },
    OutputTooSmall {
        required: usize,
        available: usize,
    },
    AllocationFailed,
    PasswordRequired,
}

impl fmt::Display for CodecError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::InvalidData => f.write_str("invalid compressed data"),
            Self::UnexpectedEndOfInput => f.write_str("unexpected end of compressed input"),
            Self::UnsupportedOrder(order) => write!(f, "unsupported codec order {order}"),
            Self::UnsupportedVersion(version) => write!(f, "unsupported UHARC version {version}"),
            Self::InvalidDictionarySize { kib } => write!(
                f,
                "invalid dictionary size {kib} KiB (expected a power of two from 1 to 32768)"
            ),
            Self::SizeLimitExceeded { size, limit } => {
                write!(f, "size {size} exceeds limit {limit}")
            }
            Self::OutputTooSmall {
                required,
                available,
            } => write!(
                f,
                "output needs {required} bytes but only {available} are available"
            ),
            Self::AllocationFailed => f.write_str("memory allocation failed"),
            Self::PasswordRequired => f.write_str("password required"),
        }
    }
}

impl std::error::Error for CodecError {}
