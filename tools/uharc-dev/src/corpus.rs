//! Pinned ZIP import using Rust DEFLATE; never delegates extraction to a shell.
use crate::{Result, fixtures::write_pinned, paths, sha256};
use serde_json::Value;
use std::{collections::BTreeSet, fs, path::Path};
fn bytes(raw: &[u8], offset: usize, length: usize) -> Result<&[u8]> {
    raw.get(offset..offset.checked_add(length).ok_or("ZIP offset overflow")?)
        .ok_or_else(|| "truncated ZIP".into())
}
fn word(raw: &[u8], offset: usize) -> Result<usize> {
    Ok(u16::from_le_bytes(bytes(raw, offset, 2)?.try_into()?) as usize)
}
fn dword(raw: &[u8], offset: usize) -> Result<usize> {
    Ok(u32::from_le_bytes(bytes(raw, offset, 4)?.try_into()?) as usize)
}
pub fn import(lock: &Value, raw: &[u8], output: &Path) -> Result<usize> {
    if Some(raw.len() as u64) != lock["archive_bytes"].as_u64()
        || Some(sha256(raw).as_str()) != lock["archive_sha256"].as_str()
    {
        return Err("corpus ZIP differs from pinned size/SHA-256".into());
    }
    let members = lock["members"]
        .as_object()
        .ok_or("missing corpus members")?;
    let end = (raw.len().saturating_sub(65557)..raw.len().saturating_sub(21))
        .rev()
        .find(|&i| {
            raw.get(i..i + 4) == Some(b"PK\x05\x06")
                && word(raw, i + 20)
                    .ok()
                    .is_some_and(|n| i + 22 + n == raw.len())
        })
        .ok_or("missing ZIP directory")?;
    if word(raw, end + 4)? != 0
        || word(raw, end + 6)? != 0
        || word(raw, end + 8)? != word(raw, end + 10)?
        || word(raw, end + 10)? != members.len()
    {
        return Err("split ZIP or unexpected member count".into());
    }
    let mut offset = dword(raw, end + 16)?;
    let size = dword(raw, end + 12)?;
    if offset.checked_add(size) != Some(end) {
        return Err("invalid ZIP directory extent".into());
    }
    let mut verified = Vec::new();
    let mut seen = BTreeSet::new();
    for _ in 0..members.len() {
        if bytes(raw, offset, 4)? != b"PK\x01\x02" {
            return Err("invalid ZIP central header".into());
        }
        let flags = word(raw, offset + 8)?;
        let method = word(raw, offset + 10)?;
        let checksum = dword(raw, offset + 16)? as u32;
        let packed = dword(raw, offset + 20)?;
        let unpacked = dword(raw, offset + 24)?;
        let n = word(raw, offset + 28)?;
        let extra = word(raw, offset + 30)?;
        let comment = word(raw, offset + 32)?;
        let external = dword(raw, offset + 38)?;
        let local = dword(raw, offset + 42)?;
        let name = std::str::from_utf8(bytes(raw, offset + 46, n)?)?;
        paths::member(name)?;
        if name.contains('/')
            || external >> 28 == 0xa
            || flags & 1 != 0
            || word(raw, offset + 34)? != 0
            || !seen.insert(name.to_owned())
        {
            return Err("unsafe, encrypted or duplicate ZIP member".into());
        }
        let expected = members.get(name).ok_or("unexpected ZIP member")?;
        if Some(unpacked as u64) != expected["bytes"].as_u64() || unpacked > 256 * 1024 * 1024 {
            return Err("wrong or excessive corpus member size".into());
        }
        if bytes(raw, local, 4)? != b"PK\x03\x04"
            || word(raw, local + 6)? != flags
            || word(raw, local + 8)? != method
            || word(raw, local + 26)? != n
            || bytes(raw, local + 30, n)? != name.as_bytes()
        {
            return Err("inconsistent ZIP local header".into());
        }
        let start = local
            .checked_add(30 + n + word(raw, local + 28)?)
            .ok_or("ZIP extent overflow")?;
        if start
            .checked_add(packed)
            .is_none_or(|n| n > dword(raw, end + 16).unwrap_or(0))
        {
            return Err("ZIP payload crosses directory".into());
        }
        let packed = bytes(raw, start, packed)?;
        let data = match method {
            0 => packed.to_vec(),
            8 => miniz_oxide::inflate::decompress_to_vec_with_limit(packed, unpacked)
                .map_err(|_| "invalid or oversized DEFLATE stream")?,
            _ => return Err("unsupported ZIP compression".into()),
        };
        if data.len() != unpacked
            || uharc_core::shared::crc32::ieee(&data) != checksum
            || Some(sha256(&data).as_str()) != expected["sha256"].as_str()
        {
            return Err("corpus member checksum mismatch".into());
        }
        verified.push((name.to_owned(), data));
        offset = offset
            .checked_add(46 + n + extra + comment)
            .ok_or("ZIP directory overflow")?;
    }
    if offset != end {
        return Err("unexpected ZIP directory entries".into());
    }
    // Check existing files before creating any new input. A changed cache is not refreshed.
    for (name, data) in &verified {
        let p = output.join(name);
        if p.exists() && (p.is_symlink() || fs::read(&p)? != *data) {
            return Err(format!("changed existing corpus input: {name}").into());
        }
    }
    fs::create_dir_all(output)?;
    for (name, data) in &verified {
        write_pinned(&paths::checked(output, name)?, data)?;
    }
    Ok(verified.len())
}
