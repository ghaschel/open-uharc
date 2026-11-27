//! UHARC 0.2/0.3/0.4/0.6 headers, directory tables and owned archive reading.
#![forbid(unsafe_code)]
#![warn(clippy::all)]
use super::{ArchiveError, Member, wire::*};
use crate::{decoders::dispatch, metadata::format::Metadata};
use std::{
    io::{Read, Seek, SeekFrom},
    ops::Range,
};
use uharc_core::{
    options::DecoderOptions,
    progress::{NoProgress, ProgressSink},
    shared::{
        crc32,
        crypto::{CryptoKey, DEFAULT_PASSWORD},
    },
};

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Header {
    pub version: u8,
    pub created: u32,
    pub flags: u8,
    pub family: u8,
    pub order: u8,
    pub directory_count: u16,
    pub unpacked_size: u32,
    pub packed_size: u32,
    pub file_count: u32,
    pub names_unpacked: u32,
    pub names_packed: u32,
    pub attributes_packed: u32,
    pub attributes2_packed: u32,
    pub names_checksum: u16,
    pub attributes_checksum: u16,
    pub attributes2_checksum: u16,
    pub header_checksum: u32,
    /// UHA02 uses one full CRC over all decoded entry tables.
    pub contents_checksum: Option<u32>,
    pub offset: usize,
    pub data: Range<usize>,
    pub crcs: Range<usize>,
    pub names: Range<usize>,
    pub attributes: Range<usize>,
    pub attributes2: Range<usize>,
}
impl Header {
    pub fn parse(raw: &[u8]) -> Result<Self, ArchiveError> {
        if raw.len() < 39 {
            return Err(ArchiveError::Truncated);
        }
        if raw.starts_with(b"MZ") {
            for offset in 0..=raw.len() - 39 {
                if raw[offset..].starts_with(b"UHA")
                    && let Ok(h) = Self::at(raw, offset)
                {
                    return Ok(h);
                }
            }
            Err(ArchiveError::Invalid("SFX header"))
        } else {
            Self::at(raw, 0)
        }
    }
    fn at(raw: &[u8], offset: usize) -> Result<Self, ArchiveError> {
        let prefix = bytes(raw, offset, 4)?;
        if &prefix[..3] != b"UHA" {
            return Err(ArchiveError::Invalid("signature"));
        }
        let version = prefix[3];
        if version == 2 {
            return super::legacy02::header(raw, offset);
        }
        let (length, encoded, check) = match version {
            3 | 4 => (44, 36, 42),
            6 => (39, 31, 37),
            _ => return Err(ArchiveError::Unsupported("version")),
        };
        let hdr = bytes(raw, offset, length)?;
        let mut plain = [0u8; 44];
        plain[..length].copy_from_slice(hdr);
        for i in 0..encoded {
            plain[4 + i] ^= hdr[check].wrapping_add((i * i) as u8);
        }
        let header_checksum = u16le(hdr, check)?;
        if crc32::ieee(&plain[4..4 + encoded]) as u16 != header_checksum {
            return Err(ArchiveError::Checksum("header"));
        }
        let packed_size = u32le(&plain, 17)?;
        let file_count = u24le(&plain, 21)?;
        let names_packed = u24le(&plain, 27)?;
        let attributes_packed = u24le(&plain, 30)?;
        let attributes2_packed = if matches!(version, 3 | 4) {
            u24le(&plain, 33)?
        } else {
            0
        };
        let mut cursor = offset.checked_add(length).ok_or(ArchiveError::Truncated)?;
        let mut section = |n: usize| -> Result<Range<usize>, ArchiveError> {
            let start = cursor;
            cursor = cursor.checked_add(n).ok_or(ArchiveError::Truncated)?;
            Ok(start..cursor)
        };
        let data = section(packed_size as usize)?;
        let crcs = section(file_count as usize * 4)?;
        let names = section(names_packed as usize)?;
        let attributes = section(attributes_packed as usize)?;
        let attributes2 = section(attributes2_packed as usize)?;
        let checksum_at = if matches!(version, 3 | 4) { 36 } else { 33 };
        Ok(Self {
            version,
            created: u32le(&plain, 4)?,
            flags: plain[8],
            family: plain[9],
            order: plain[10],
            directory_count: u16le(&plain, 11)?,
            unpacked_size: u32le(&plain, 13)?,
            packed_size,
            file_count,
            names_unpacked: u24le(&plain, 24)?,
            names_packed,
            attributes_packed,
            attributes2_packed,
            names_checksum: u16le(&plain, checksum_at)?,
            attributes_checksum: u16le(&plain, checksum_at + 2)?,
            attributes2_checksum: if matches!(version, 3 | 4) {
                u16le(&plain, 40)?
            } else {
                0
            },
            header_checksum: u32::from(header_checksum),
            contents_checksum: None,
            offset,
            data,
            crcs,
            names,
            attributes,
            attributes2,
        })
    }
    pub fn core_end(&self) -> usize {
        self.attributes2.end
    }
    pub fn needs_password(&self) -> bool {
        self.flags & 6 != 0
    }
    pub fn has_metadata(&self) -> bool {
        matches!(self.version, 4 | 6) && self.flags & 8 != 0
    }
    pub fn codec_name(&self) -> &'static str {
        DecoderOptions::from_header(self.version, self.family, self.order)
            .map_or("UNKNOWN", DecoderOptions::codec_name)
    }
    pub(crate) fn check_core(&self, raw: &[u8]) -> Result<(), ArchiveError> {
        bytes(
            raw,
            self.offset,
            self.core_end()
                .checked_sub(self.offset)
                .ok_or(ArchiveError::Truncated)?,
        )?;
        Ok(())
    }
    pub(crate) fn decrypt(
        &self,
        raw: &mut [u8],
        password: Option<&[u8]>,
    ) -> Result<(), ArchiveError> {
        self.check_core(raw)?;
        if !self.needs_password() {
            return Ok(());
        }
        let key = CryptoKey::new(
            password
                .filter(|p| !p.is_empty())
                .ok_or(ArchiveError::PasswordRequired)?,
        );
        if self.flags & 2 != 0 {
            key.apply_section(&mut raw[self.data.clone()]);
        }
        if self.flags & 4 != 0 || matches!(self.version, 3 | 4) && self.flags & 2 != 0 {
            let default = CryptoKey::new(DEFAULT_PASSWORD);
            for range in [&self.crcs, &self.names, &self.attributes, &self.attributes2] {
                key.apply_section(&mut raw[range.clone()]);
                default.apply_section(&mut raw[range.clone()]);
            }
        }
        Ok(())
    }
    /// Parse directory tables from core bytes after password decryption.
    pub(crate) fn entries(&self, raw: &[u8]) -> Result<(Vec<Member>, Vec<Vec<u8>>), ArchiveError> {
        self.check_core(raw)?;
        let count = self.file_count as usize;
        if count == 0 {
            return Ok((Vec::new(), Vec::new()));
        }
        count
            .checked_mul(11)
            .ok_or(ArchiveError::LimitExceeded("directory tables"))?;
        let dirs = usize::from(self.directory_count);
        if self.names_packed == 0
            || self.attributes_packed == 0
            || self.names_unpacked == 0
            || self.version != 6 && self.attributes2_packed == 0
            || self.version == 6 && dirs == 0
            || dirs + count > self.names_unpacked as usize
            // UHA02 has a full 32-bit length; each table name consists of one
            // length byte and at most 255 bytes. Reject impossible sizes before
            // allocating the decoded table, independently of payload limits.
            || self.version == 2
                && u64::from(self.names_unpacked)
                    > 256 * (u64::from(self.directory_count) + u64::from(self.file_count))
        {
            return Err(ArchiveError::Invalid("directory tables"));
        }
        let key = CryptoKey::new(DEFAULT_PASSWORD);
        let early_key = (self.version == 2).then(super::legacy02::table_key);
        let decrypt_table = |packed: &mut [u8]| {
            if let Some(key) = early_key {
                super::legacy02::apply_section(key, packed);
            } else {
                key.apply_section(packed);
            }
        };
        let decode = |range: Range<usize>, order, size| -> Result<Vec<u8>, ArchiveError> {
            let mut packed = copy(&raw[range])?;
            decrypt_table(&mut packed);
            dispatch::decode_section(
                &packed,
                size,
                &[],
                &DecoderOptions::from_header(self.version, 0, order)?,
                &mut NoProgress,
            )
        };
        let names = decode(
            self.names.clone(),
            if self.version == 2 { 7 } else { 17 },
            self.names_unpacked as usize,
        )?;
        let mut crcs = copy(&raw[self.crcs.clone()])?;
        decrypt_table(&mut crcs);
        let attrs = if self.version != 6 {
            let mut a = decode(self.attributes.clone(), 2, 4 * count)?;
            let b = decode(self.attributes2.clone(), 7, 7 * count)?;
            if self.version != 2
                && (crc32::ieee(&a) as u16 != self.attributes_checksum
                    || crc32::ieee(&b) as u16 != self.attributes2_checksum)
            {
                return Err(ArchiveError::Checksum("attributes"));
            }
            if self.version == 2 {
                let crc = [crcs.as_slice(), &names, &a, &b]
                    .into_iter()
                    .fold(u32::MAX, crc32::update);
                if Some(!crc) != self.contents_checksum {
                    return Err(ArchiveError::Checksum("directory tables"));
                }
                // Normalize 0.2's interleaved size deltas and time/date order to
                // the common member reader only after validating original bytes.
                let mut normalized = zeroed(11 * count)?;
                normalized[..2 * count].copy_from_slice(&a[2 * count..]);
                normalized[2 * count..4 * count].copy_from_slice(&a[..2 * count]);
                for f in 0..count {
                    normalized[4 * count + f] = b[4 * count + 2 * f];
                    normalized[5 * count + f] = b[4 * count + 2 * f + 1];
                }
                for f in 0..count {
                    for byte in 0..4 {
                        normalized[(6 + byte) * count + f] = b[4 * f + byte];
                    }
                }
                normalized[10 * count..].copy_from_slice(&b[6 * count..]);
                a = normalized;
            } else {
                a.try_reserve_exact(b.len())?;
                a.extend_from_slice(&b);
            }
            a
        } else {
            let a = decode(self.attributes.clone(), 17, 11 * count)?;
            if crc32::ieee(&a) as u16 != self.attributes_checksum {
                return Err(ArchiveError::Checksum("attributes"));
            }
            a
        };
        let checksum = !crc32::update(crc32::update(u32::MAX, &crcs), &names);
        if self.version != 2 && checksum as u16 != self.names_checksum {
            return Err(ArchiveError::Checksum("names"));
        }
        let mut cursor = 0usize;
        let mut read_name = || -> Result<Vec<u8>, ArchiveError> {
            let size = usize::from(*names.get(cursor).ok_or(ArchiveError::Truncated)?);
            cursor += 1;
            let mut name = copy(bytes(&names, cursor, size)?)?;
            cursor += size;
            // Embedded NULs never identify an extractable filename. Reject them
            // rather than silently aliasing a different member at the OS boundary.
            if name.contains(&0) {
                return Err(ArchiveError::Invalid("NUL in name"));
            }
            for b in &mut name {
                if *b == b'\\' {
                    *b = b'/';
                }
            }
            Ok(name)
        };
        let mut directories = Vec::new();
        directories.try_reserve_exact(dirs)?;
        for _ in 0..dirs {
            directories.push(read_name()?);
        }
        let mut members = Vec::new();
        members.try_reserve_exact(count)?;
        let mut previous = 0u32;
        let mut total = 0u64;
        for f in 0..count {
            let file = read_name()?;
            let directory =
                usize::from(attrs[4 * count + f]) | usize::from(attrs[5 * count + f]) << 8;
            let mut name = if dirs == 0 {
                Vec::new()
            } else {
                copy(
                    directories
                        .get(directory)
                        .ok_or(ArchiveError::Invalid("directory index"))?,
                )?
            };
            name.try_reserve(file.len() + 1)?;
            if !name.is_empty() && name.last() != Some(&b'/') {
                name.push(b'/');
            }
            name.extend_from_slice(&file);
            let delta = u32::from_le_bytes([
                attrs[6 * count + f],
                attrs[7 * count + f],
                attrs[8 * count + f],
                attrs[9 * count + f],
            ]);
            let size = previous.wrapping_sub(delta);
            previous = size;
            total += u64::from(size);
            if total > u64::from(self.unpacked_size) {
                return Err(ArchiveError::Invalid("member sizes"));
            }
            members.push(Member {
                name,
                size,
                crc: Some(u32le(&crcs, f * 4)?),
                dos_date: u16le(&attrs, f * 2)?,
                dos_time: u16le(&attrs, count * 2 + f * 2)?,
                dos_attributes: attrs[10 * count + f],
            });
        }
        if total != u64::from(self.unpacked_size) {
            return Err(ArchiveError::Invalid("member sizes"));
        }
        Ok((members, directories))
    }
}

/// Caller-selected budgets; defaults retain the existing wire size limits.
#[derive(Debug, Clone, Copy)]
pub struct ReadLimits {
    pub archive_bytes: u64,
    pub decoded_bytes: u32,
    pub members: u32,
}
impl Default for ReadLimits {
    fn default() -> Self {
        Self {
            archive_bytes: usize::MAX as u64,
            decoded_bytes: u32::MAX,
            members: 0xff_ffff,
        }
    }
}
#[derive(Debug, Default)]
pub struct ReadOptions {
    pub password: Option<Vec<u8>>,
    pub limits: ReadLimits,
}

enum DecodedPayload {
    Stored(Range<usize>),
    Owned(Vec<u8>),
}
impl DecodedPayload {
    fn bytes<'a>(&'a self, raw: &'a [u8]) -> &'a [u8] {
        match self {
            Self::Stored(range) => &raw[range.clone()],
            Self::Owned(bytes) => bytes,
        }
    }
}

/// A solid stream is decoded once; callers borrow only validated member ranges.
/// Reading and decoding do not change the process working directory or globals.
pub struct ArchiveReader<R> {
    source: R,
    raw: Vec<u8>,
    header: Header,
    members: Vec<Member>,
    directories: Vec<Vec<u8>>,
    metadata: Metadata,
    decoded: Option<DecodedPayload>,
}
impl<R: Read + Seek> ArchiveReader<R> {
    pub fn new(mut source: R, options: ReadOptions) -> Result<Self, ArchiveError> {
        let length = source.seek(SeekFrom::End(0))?;
        if length > options.limits.archive_bytes {
            return Err(ArchiveError::LimitExceeded("archive size"));
        }
        let length =
            usize::try_from(length).map_err(|_| ArchiveError::LimitExceeded("archive size"))?;
        source.seek(SeekFrom::Start(0))?;
        let mut raw = zeroed(length)?;
        source.read_exact(&mut raw)?;
        let header = Header::parse(&raw)?;
        header.check_core(&raw)?;
        if header.unpacked_size > options.limits.decoded_bytes {
            return Err(ArchiveError::LimitExceeded("decoded size"));
        }
        if header.file_count > options.limits.members {
            return Err(ArchiveError::LimitExceeded("member count"));
        }
        let metadata = Metadata::read(&raw, &header, options.password.as_deref())?;
        header.decrypt(&mut raw, options.password.as_deref())?;
        let (members, directories) = header.entries(&raw)?;
        metadata.validate(&members)?;
        if header.file_count == 0 && header.unpacked_size != 0 {
            return Err(ArchiveError::Invalid("member sizes"));
        }
        Ok(Self {
            source,
            raw,
            header,
            members,
            directories,
            metadata,
            decoded: None,
        })
    }
    pub fn header(&self) -> &Header {
        &self.header
    }
    pub fn members(&self) -> &[Member] {
        &self.members
    }
    pub fn directories(&self) -> &[Vec<u8>] {
        &self.directories
    }
    pub fn metadata(&self) -> &Metadata {
        &self.metadata
    }
    pub fn into_inner(self) -> R {
        self.source
    }
    pub fn decode(&mut self, progress: &mut dyn ProgressSink) -> Result<&[u8], ArchiveError> {
        if self.decoded.is_none() {
            let h = &self.header;
            let options = DecoderOptions::from_header(h.version, h.family, h.order)?;
            let decoded = if h.version == 6 && h.order == 0 {
                // STORE bytes are already decrypted in raw. Entries validated
                // the member total; bound the payload before retaining its range.
                // Extra packed bytes are ignored, as in the owned STORE decoder.
                let payload = bytes(&self.raw[h.data.clone()], 0, h.unpacked_size as usize)?;
                DecodedPayload::Stored(h.data.start..h.data.start + payload.len())
            } else {
                DecodedPayload::Owned(dispatch::decode_payload(
                    &self.raw[h.data.clone()],
                    h.unpacked_size,
                    &self.members,
                    &options,
                    progress,
                )?)
            };
            let out = decoded.bytes(&self.raw);
            let mut start = 0;
            for (index, member) in self.members.iter().enumerate() {
                let end = start + member.size as usize;
                if member
                    .crc
                    .is_some_and(|expected| crc32::ieee(&out[start..end]) != expected)
                {
                    return Err(ArchiveError::MemberChecksum { index });
                }
                start = end;
            }
            self.decoded = Some(decoded);
        }
        Ok(self.decoded.as_ref().unwrap().bytes(&self.raw))
    }
    pub fn member(
        &mut self,
        index: usize,
        progress: &mut dyn ProgressSink,
    ) -> Result<&[u8], ArchiveError> {
        let member = self
            .members
            .get(index)
            .ok_or(ArchiveError::MemberIndex { index })?;
        let start: usize = self.members[..index].iter().map(|m| m.size as usize).sum();
        let end = start + member.size as usize;
        Ok(&self.decode(progress)?[start..end])
    }
}
/// Borrow all validated archive parts without copying solid data or metadata.
pub struct DecodedArchive<'a> {
    pub header: &'a Header,
    pub members: &'a [Member],
    pub directories: &'a [Vec<u8>],
    pub metadata: &'a Metadata,
    pub data: &'a [u8],
}
impl<R: Read + Seek> ArchiveReader<R> {
    pub fn decoded_parts(
        &mut self,
        progress: &mut dyn ProgressSink,
    ) -> Result<DecodedArchive<'_>, ArchiveError> {
        self.decode(progress)?;
        Ok(DecodedArchive {
            header: &self.header,
            members: &self.members,
            directories: &self.directories,
            metadata: &self.metadata,
            data: self.decoded.as_ref().unwrap().bytes(&self.raw),
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Cursor;

    #[test]
    fn store_members_borrow_the_validated_decrypted_archive_payload() {
        for index in 0..4 {
            let raw = std::fs::read(
                std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
                    .join("../../tests/fixtures/rust-native/archive")
                    .join(format!("core-{index}.uha")),
            )
            .unwrap();
            let mut reader = ArchiveReader::new(
                Cursor::new(raw),
                ReadOptions {
                    password: (index != 0).then(|| b"secret".to_vec()),
                    ..Default::default()
                },
            )
            .unwrap();
            let payload = reader.raw[reader.header.data.clone()].as_ptr();
            let second = reader.raw[reader.header.data.start + 4..].as_ptr();
            for _ in 0..2 {
                assert_eq!(reader.decode(&mut NoProgress).unwrap().as_ptr(), payload);
                assert_eq!(reader.member(0, &mut NoProgress).unwrap().as_ptr(), payload);
                assert_eq!(reader.member(1, &mut NoProgress).unwrap().as_ptr(), second);
                let parts = reader.decoded_parts(&mut NoProgress).unwrap();
                assert_eq!(parts.data.as_ptr(), payload);
                assert_eq!(parts.data, [0, 1, 2, 255, 0, 1, 2, 255]);
            }
        }
    }
}
