//! Checked Windows path, time and self-relative security descriptor rules.
#![warn(clippy::all)]
#![forbid(unsafe_code)]
use crate::metadata::format::{MAX_BYTES, MAX_PATH, Timestamp};
pub(super) fn component(name: &str) -> bool {
    if name.is_empty()
        || name.ends_with([' ', '.'])
        || name.bytes().any(|b| b < 32 || b":\\\"<>|?*".contains(&b))
    {
        return false;
    }
    let base = name.split('.').next().unwrap().to_ascii_uppercase();
    if ["CON", "PRN", "AUX", "NUL"].contains(&base.as_str()) {
        return false;
    }
    if let Some(suffix) = base
        .strip_prefix("COM")
        .or_else(|| base.strip_prefix("LPT"))
        && (suffix.len() == 1 && suffix.as_bytes()[0].is_ascii_digit()
            || ["¹", "²", "³"].contains(&suffix))
    {
        return false;
    }
    true
}
pub(super) fn relative(path: &str) -> bool {
    !path.is_empty() && path.len() <= MAX_PATH && path.split('/').all(component)
}
pub(super) fn link_target(relative_path: &str, target: &str) -> bool {
    if target.is_empty() || target.starts_with(['/', '\\']) {
        return false;
    }
    let mut depth = relative_path.bytes().filter(|&b| b == b'/').count();
    let target = target.trim_end_matches(['/', '\\']);
    for part in target.split(['/', '\\']) {
        match part {
            ".." => {
                if depth == 0 {
                    return false;
                }
                depth -= 1;
            }
            "." => (),
            _ => {
                if !component(part) {
                    return false;
                }
                depth += 1;
            }
        }
    }
    true
}
pub(super) fn ticks(time: Timestamp) -> Option<u64> {
    if time.nanoseconds >= 1_000_000_000 {
        return None;
    }
    let seconds = u64::try_from(time.seconds.checked_add(11_644_473_600)?).ok()?;
    let ticks = seconds
        .checked_mul(10_000_000)?
        .checked_add(u64::from(time.nanoseconds / 100))?;
    (ticks != 0 && ticks != u64::MAX).then_some(ticks)
}
pub(super) fn timestamp(ticks: u64) -> Timestamp {
    Timestamp {
        seconds: (ticks / 10_000_000) as i64 - 11_644_473_600,
        nanoseconds: (ticks % 10_000_000) as u32 * 100,
    }
}
fn u16_at(data: &[u8], at: usize) -> Option<usize> {
    Some(u16::from_le_bytes(data.get(at..at + 2)?.try_into().ok()?) as usize)
}
fn u32_at(data: &[u8], at: usize) -> Option<usize> {
    Some(u32::from_le_bytes(data.get(at..at + 4)?.try_into().ok()?) as usize)
}
fn sid(data: &[u8]) -> Option<&[u8]> {
    if data.len() < 8 || data[0] != 1 || data[1] > 15 {
        return None;
    }
    data.get(..8 + usize::from(data[1]) * 4)
}
fn offset(data: &[u8], at: usize) -> Option<Option<&[u8]>> {
    let value = u32_at(data, at)?;
    if value == 0 {
        return Some(None);
    }
    if value < 20 || value % 4 != 0 {
        return None;
    }
    Some(Some(data.get(value..)?))
}
fn acl(data: &[u8]) -> Option<&[u8]> {
    if data.len() < 8 || ![2, 4].contains(&data[0]) {
        return None;
    }
    let length = u16_at(data, 2)?;
    if length < 8 {
        return None;
    }
    let data = data.get(..length)?;
    let count = u16_at(data, 4)?;
    let mut used = 8;
    for _ in 0..count {
        let entry = data.get(used..)?;
        let length = u16_at(entry, 2)?;
        let kind = *entry.first()?;
        if length < 8 || length % 4 != 0 || kind > 0x15 || kind == 4 {
            return None;
        }
        let entry = entry.get(..length)?;
        let sid_at = if (5..=8).contains(&kind) || [0xb, 0xc, 0xf, 0x10].contains(&kind) {
            let flags = u32_at(entry, 8)?;
            if flags & !3 != 0 {
                return None;
            }
            12 + if flags & 1 != 0 { 16 } else { 0 } + if flags & 2 != 0 { 16 } else { 0 }
        } else {
            8
        };
        sid(entry.get(sid_at..)?)?;
        used += length;
    }
    Some(data)
}
#[derive(Debug)]
pub(super) struct Security<'a> {
    pub control: u16,
    pub owner: Option<&'a [u8]>,
    pub group: Option<&'a [u8]>,
    pub dacl: Option<&'a [u8]>,
}
impl<'a> Security<'a> {
    pub fn parse(data: &'a [u8]) -> Option<Self> {
        if data.len() < 20 || data.len() > MAX_BYTES || data[0] != 1 {
            return None;
        }
        let control = u16_at(data, 2)? as u16;
        if control & 0x8000 == 0 {
            return None;
        }
        let owner = offset(data, 4)?.map(sid).transpose_option()?;
        let group = offset(data, 8)?.map(sid).transpose_option()?;
        let sacl = offset(data, 12)?.map(acl).transpose_option()?;
        let dacl = offset(data, 16)?.map(acl).transpose_option()?;
        if control & 4 == 0 && dacl.is_some() || control & 16 == 0 && sacl.is_some() {
            return None;
        }
        Some(Self {
            control,
            owner,
            group,
            dacl,
        })
    }
    pub fn equivalent(&self, other: &Self) -> bool {
        (self.control ^ other.control) & 0x1004 == 0
            && self.owner == other.owner
            && self.group == other.group
            && (self.control & 4 == 0 || self.dacl == other.dacl)
    }
}
trait TransposeOption<T> {
    fn transpose_option(self) -> Option<Option<T>>;
}
impl<T> TransposeOption<T> for Option<Option<T>> {
    fn transpose_option(self) -> Option<Option<T>> {
        match self {
            None => Some(None),
            Some(v) => v.map(Some),
        }
    }
}
pub(super) fn stream_name(name: &str) -> bool {
    !name.is_empty() && !name.bytes().any(|b| b < 32 || b":\\/\"<>|?*".contains(&b))
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn windows_names_links_and_times() {
        for name in [
            "CON",
            "con.txt",
            "PRN",
            "aux",
            "nul",
            "COM0",
            "lpt9.txt",
            "com¹",
            "LPT².x",
            "com³",
            "trailing.",
            "trailing ",
            "a:b",
            "a\\b",
            ".",
            "..",
            "",
        ] {
            assert!(!component(name), "{name}");
        }
        assert!(stream_name("日本語♥"));
        for name in ["", "a:b", "a/b", "a\\b", "a\0b", "*"] {
            assert!(!stream_name(name));
        }
        assert!(relative("日本語/♥.txt"));
        assert!(!relative("a//b"));
        assert!(!relative("/a"));
        assert!(link_target("a/b", "../x"));
        assert!(!link_target("a/b", "../../x"));
        assert!(!link_target("a/b", "C:/x"));
        let t = Timestamp {
            seconds: -123456789,
            nanoseconds: 987654321,
        };
        assert_eq!(
            timestamp(ticks(t).unwrap()),
            Timestamp {
                nanoseconds: 987654300,
                ..t
            }
        );
        assert!(
            ticks(Timestamp {
                seconds: i64::MAX,
                nanoseconds: 0
            })
            .is_none()
        );
        assert!(
            ticks(Timestamp {
                seconds: -11_644_473_600,
                nanoseconds: 0
            })
            .is_none()
        );
    }
    #[test]
    fn bounded_security_descriptors() {
        let mut descriptor = vec![0; 40];
        descriptor[0] = 1;
        descriptor[2..4].copy_from_slice(&0x8004u16.to_le_bytes());
        descriptor[4..8].copy_from_slice(&20u32.to_le_bytes());
        descriptor[16..20].copy_from_slice(&32u32.to_le_bytes());
        descriptor[20] = 1;
        descriptor[21] = 1;
        descriptor[27] = 5;
        descriptor[28] = 32;
        descriptor[32] = 2;
        descriptor[34] = 8;
        assert!(Security::parse(&descriptor).is_some());
        for n in 0..descriptor.len() {
            assert!(Security::parse(&descriptor[..n]).is_none());
        }
        let mut corrupt = descriptor.clone();
        corrupt[4] = 21;
        assert!(Security::parse(&corrupt).is_none());
        corrupt = descriptor.clone();
        corrupt[21] = 16;
        assert!(Security::parse(&corrupt).is_none());
        corrupt = descriptor.clone();
        corrupt[36] = 1;
        assert!(Security::parse(&corrupt).is_none());
        let parsed = Security::parse(&descriptor).unwrap();
        assert!(parsed.equivalent(&parsed));
    }
}
