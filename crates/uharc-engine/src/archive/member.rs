//! Archive names retain their bytes; UTF-8 conversion belongs to presentation.
#![forbid(unsafe_code)]
#![warn(clippy::all)]
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Member {
    pub name: Vec<u8>,
    pub size: u32,
    pub crc: Option<u32>,
    pub dos_date: u16,
    pub dos_time: u16,
    pub dos_attributes: u8,
}

/// Local civil DOS date/time supplied by the caller, with two-second precision.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DosTimestamp {
    pub time: u16,
    pub date: u16,
}
impl Default for DosTimestamp {
    fn default() -> Self {
        Self {
            time: 0x0c76,
            date: 0x5d37,
        }
    }
}
impl DosTimestamp {
    pub fn from_packed(value: u32) -> Self {
        Self {
            time: value as u16,
            date: (value >> 16) as u16,
        }
    }
    pub fn packed(self) -> u32 {
        u32::from(self.time) | u32::from(self.date) << 16
    }
}
/// Members are borrowed in their final solid-stream order. `command_rank`
/// retains directory collection provenance independently of that ordering.
#[derive(Debug, Clone, Copy)]
pub struct MemberInput<'a> {
    pub name: &'a [u8],
    pub data: &'a [u8],
    pub modified: DosTimestamp,
    pub command_rank: u32,
    pub dos_attributes: u8,
}
