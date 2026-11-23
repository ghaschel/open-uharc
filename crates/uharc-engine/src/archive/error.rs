//! Errors from archive I/O, framing and member verification.
#![forbid(unsafe_code)]
#![warn(clippy::all)]
use std::{fmt, io};
use uharc_core::error::CodecError;

#[derive(Debug)]
pub enum ArchiveError {
    Io(io::Error),
    Invalid(&'static str),
    Unsupported(&'static str),
    Truncated,
    PasswordRequired,
    AllocationFailed,
    LimitExceeded(&'static str),
    Checksum(&'static str),
    MemberChecksum { index: usize },
    MemberIndex { index: usize },
    Codec(CodecError),
}
impl fmt::Display for ArchiveError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Io(e) => e.fmt(f),
            Self::Invalid(s) => write!(f, "invalid archive {s}"),
            Self::Unsupported(s) => write!(f, "unsupported archive {s}"),
            Self::Truncated => f.write_str("truncated archive"),
            Self::PasswordRequired => f.write_str("password required"),
            Self::AllocationFailed => f.write_str("memory allocation failed"),
            Self::LimitExceeded(s) => write!(f, "archive exceeds {s} limit"),
            Self::Checksum(s) => write!(f, "invalid {s} checksum"),
            Self::MemberChecksum { index } => write!(f, "invalid checksum for member {index}"),
            Self::MemberIndex { index } => write!(f, "member {index} does not exist"),
            Self::Codec(e) => e.fmt(f),
        }
    }
}
impl std::error::Error for ArchiveError {
    fn source(&self) -> Option<&(dyn std::error::Error + 'static)> {
        match self {
            Self::Io(e) => Some(e),
            Self::Codec(e) => Some(e),
            _ => None,
        }
    }
}
impl From<io::Error> for ArchiveError {
    fn from(e: io::Error) -> Self {
        Self::Io(e)
    }
}
impl From<CodecError> for ArchiveError {
    fn from(e: CodecError) -> Self {
        match e {
            CodecError::PasswordRequired => Self::PasswordRequired,
            CodecError::AllocationFailed => Self::AllocationFailed,
            _ => Self::Codec(e),
        }
    }
}
impl From<std::collections::TryReserveError> for ArchiveError {
    fn from(_: std::collections::TryReserveError) -> Self {
        Self::AllocationFailed
    }
}
