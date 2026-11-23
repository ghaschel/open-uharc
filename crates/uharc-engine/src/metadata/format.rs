//! Portable UHAMETA v1 records. Wire integers never depend on Rust layouts.
#![forbid(unsafe_code)]
#![warn(clippy::all)]
use crate::{
    archive::{ArchiveError, Header, Member, wire::*},
    decoders::dispatch,
};
use uharc_core::{
    options::DecoderOptions,
    progress::NoProgress,
    shared::{crc32, crypto::metadata_crypt},
};

pub const MAX_BYTES: usize = 256 * 1024 * 1024;
pub const MAX_RECORDS: usize = 1_000_000;
pub const MAX_PATH: usize = 65_535;
pub const MODE: u32 = 1;
pub const OWNER: u32 = 2;
pub const ATIME: u32 = 4;
pub const MTIME: u32 = 8;
pub const BTIME: u32 = 16;
pub const FLAGS: u32 = 32;
pub const WINATTR: u32 = 64;
pub const LINK_DIRECTORY: u32 = 128;

macro_rules! wire_enum {
    ($name:ident { $($variant:ident = $value:literal),+ }) => {
        #[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord)]
        pub enum $name { $($variant),+ }
        impl $name {
            pub(crate) fn from_wire(value: u32) -> Result<Self, ArchiveError> {
                match value { $($value => Ok(Self::$variant),)+ _ => Err(ArchiveError::Invalid(stringify!($name))) }
            }
            pub(crate) fn wire(self) -> u32 { match self { $(Self::$variant => $value),+ } }
        }
    }
}
wire_enum!(RecordKind { File = 1, Directory = 2, Symlink = 3, Hardlink = 4 });
wire_enum!(Platform { Posix = 1, Macos = 2, Linux = 3, Windows = 4 });
wire_enum!(AttributeKind { Xattr = 1, Acl = 2, Security = 3, Stream = 4 });

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub struct Timestamp {
    pub seconds: i64,
    pub nanoseconds: u32,
}
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Attribute {
    pub platform: Platform,
    pub kind: AttributeKind,
    pub name: Vec<u8>,
    pub data: Vec<u8>,
}
/// Used during capture only. Filesystem identity is never serialized.
#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub struct FileIdentity {
    pub device: u64,
    pub inode: u64,
    pub inode_high: u64,
    pub links: u64,
    pub size: u64,
}
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Record {
    pub path: Vec<u8>,
    pub kind: RecordKind,
    pub platform: Platform,
    pub present: u32,
    pub member_index: Option<u32>,
    pub mode: u32,
    pub uid: u32,
    pub gid: u32,
    pub windows_attributes: u32,
    pub native_flags: u64,
    pub atime: Timestamp,
    pub mtime: Timestamp,
    pub btime: Timestamp,
    pub link_target: Vec<u8>,
    pub attributes: Vec<Attribute>,
    pub identity: Option<FileIdentity>,
}
impl Record {
    pub fn new(path: Vec<u8>, kind: RecordKind, platform: Platform) -> Self {
        Self {
            path,
            kind,
            platform,
            present: 0,
            member_index: None,
            mode: 0,
            uid: 0,
            gid: 0,
            windows_attributes: 0,
            native_flags: 0,
            atime: Timestamp::default(),
            mtime: Timestamp::default(),
            btime: Timestamp::default(),
            link_target: Vec::new(),
            attributes: Vec::new(),
            identity: None,
        }
    }
    pub fn validate(&self) -> Result<(), ArchiveError> {
        if self.present & !255 != 0
            || self.present & MODE != 0 && self.mode & !0o7777 != 0
            || [self.atime, self.mtime, self.btime]
                .iter()
                .any(|t| t.nanoseconds >= 1_000_000_000)
            || self.attributes.len() > MAX_RECORDS
        {
            return Err(ArchiveError::Invalid("metadata record"));
        }
        relative_path(&self.path)?;
        match self.kind {
            RecordKind::Symlink | RecordKind::Hardlink => {
                check_string(&self.link_target, false)?;
                if self.kind == RecordKind::Hardlink {
                    relative_path(&self.link_target)?;
                }
            }
            _ if !self.link_target.is_empty() => return Err(ArchiveError::Invalid("link target")),
            _ => (),
        }
        if self.present & LINK_DIRECTORY != 0 && self.kind != RecordKind::Symlink
            || matches!(self.kind, RecordKind::File | RecordKind::Hardlink)
                != self.member_index.is_some()
        {
            return Err(ArchiveError::Invalid("metadata member index"));
        }
        let mut keys = Vec::new();
        keys.try_reserve_exact(self.attributes.len())?;
        for attr in &self.attributes {
            check_string(&attr.name, false)?;
            if attr.data.len() > MAX_BYTES {
                return Err(ArchiveError::LimitExceeded("attribute size"));
            }
            keys.push((attr.platform, attr.kind, &attr.name));
        }
        keys.sort_unstable();
        if keys.windows(2).any(|w| w[0] == w[1]) {
            return Err(ArchiveError::Invalid("duplicate attribute"));
        }
        Ok(())
    }
}
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct Metadata {
    pub present: bool,
    pub records: Vec<Record>,
}
impl Metadata {
    pub fn serialize_body(&self) -> Result<Vec<u8>, ArchiveError> {
        if self.records.len() > MAX_RECORDS {
            return Err(ArchiveError::LimitExceeded("metadata record count"));
        }
        let mut body = Vec::new();
        for r in &self.records {
            r.validate()?;
            let start = body.len();
            let mut fixed = [0u8; 92];
            for (offset, value) in [
                (4, r.kind.wire()),
                (8, r.platform.wire()),
                (12, r.present),
                (16, r.member_index.unwrap_or(u32::MAX)),
                (20, r.mode),
                (24, r.uid),
                (28, r.gid),
                (32, r.windows_attributes),
                (80, r.path.len() as u32),
                (84, r.link_target.len() as u32),
                (88, r.attributes.len() as u32),
            ] {
                fixed[offset..offset + 4].copy_from_slice(&value.to_le_bytes());
            }
            fixed[36..44].copy_from_slice(&r.native_flags.to_le_bytes());
            for (offset, t) in [(44, r.atime), (56, r.mtime), (68, r.btime)] {
                fixed[offset..offset + 8].copy_from_slice(&t.seconds.to_le_bytes());
                fixed[offset + 8..offset + 12].copy_from_slice(&t.nanoseconds.to_le_bytes());
            }
            append(&mut body, &fixed)?;
            append(&mut body, &r.path)?;
            append(&mut body, &r.link_target)?;
            for a in &r.attributes {
                let mut fixed = [0u8; 20];
                fixed[..4].copy_from_slice(&a.platform.wire().to_le_bytes());
                fixed[4..8].copy_from_slice(&a.kind.wire().to_le_bytes());
                fixed[8..12].copy_from_slice(&(a.name.len() as u32).to_le_bytes());
                fixed[12..20].copy_from_slice(&(a.data.len() as u64).to_le_bytes());
                append(&mut body, &fixed)?;
                append(&mut body, &a.name)?;
                append(&mut body, &a.data)?;
            }
            let length = (body.len() - start) as u32;
            body[start..start + 4].copy_from_slice(&length.to_le_bytes());
        }
        Ok(body)
    }
    /// Attach metadata after core encryption. No output is exposed on failure.
    pub fn append(
        &self,
        mut core: Vec<u8>,
        password: Option<&[u8]>,
    ) -> Result<Vec<u8>, ArchiveError> {
        let header = Header::parse(&core)?;
        if header.version != 6 || header.has_metadata() || header.core_end() != core.len() {
            return Err(ArchiveError::Invalid("metadata core"));
        }
        let encrypted = password.is_some_and(|p| !p.is_empty());
        if header.needs_password() != encrypted {
            return Err(if encrypted {
                ArchiveError::Invalid("metadata password")
            } else {
                ArchiveError::PasswordRequired
            });
        }
        let body = self.serialize_body()?;
        let mut packed = if body.is_empty() {
            Vec::new()
        } else {
            crate::encoders::dispatch::encode_metadata(&body)?
        };
        if packed.len() > MAX_BYTES {
            return Err(ArchiveError::LimitExceeded("packed metadata"));
        }
        let offset = header.offset;
        let mut plain: [u8; 39] = core[offset..offset + 39].try_into().unwrap();
        for i in 0..31 {
            plain[4 + i] ^= core[offset + 37].wrapping_add((i * i) as u8);
        }
        plain[8] |= 8;
        core[offset..offset + 39].copy_from_slice(&mask_header(plain));
        let core_crc = crc32::ieee(&core[offset..]);
        if encrypted {
            metadata_crypt(&mut packed, password.unwrap(), core_crc)?;
        }
        let mut ext = [0u8; 52];
        ext[..8].copy_from_slice(b"UHAMETA\0");
        ext[8] = 1;
        ext[10] = 52;
        ext[12..16].copy_from_slice(&u32::from(encrypted).to_le_bytes());
        ext[16..24].copy_from_slice(&(packed.len() as u64).to_le_bytes());
        ext[24..32].copy_from_slice(&(body.len() as u64).to_le_bytes());
        for (at, value) in [
            (32, self.records.len() as u32),
            (36, core_crc),
            (40, crc32::ieee(&body)),
            (44, crc32::ieee(&packed)),
        ] {
            ext[at..at + 4].copy_from_slice(&value.to_le_bytes());
        }
        let crc = crc32::ieee(&ext[..48]);
        ext[48..52].copy_from_slice(&crc.to_le_bytes());
        core.try_reserve_exact(52 + packed.len())?;
        core.extend_from_slice(&ext);
        core.extend_from_slice(&packed);
        Ok(core)
    }
    /// Read before decrypting the core: the extension checksum covers its stored bytes.
    pub fn read(
        raw: &[u8],
        header: &Header,
        password: Option<&[u8]>,
    ) -> Result<Self, ArchiveError> {
        if !header.has_metadata() {
            return Ok(Self::default());
        }
        header.check_core(raw)?;
        let end = header.core_end();
        let ext = bytes(raw, end, 52)?;
        if &ext[..8] != b"UHAMETA\0" || ext[8..12] != [1, 0, 52, 0] {
            return Err(ArchiveError::Invalid("metadata header"));
        }
        if crc32::ieee(&ext[..48]) != u32le(ext, 48)? {
            return Err(ArchiveError::Checksum("metadata header"));
        }
        let flags = u32le(ext, 12)?;
        let stored = u64le(ext, 16)?;
        let plain = u64le(ext, 24)?;
        let count = u32le(ext, 32)? as usize;
        let core_crc = u32le(ext, 36)?;
        if flags & !1 != 0
            || stored > MAX_BYTES as u64
            || plain > MAX_BYTES as u64
            || count > MAX_RECORDS
            || stored != (raw.len() - end - 52) as u64
            || count as u64 * 92 > plain
            || (plain == 0) != (stored == 0)
            || count == 0 && plain != 0
            || (flags & 1 != 0) != header.needs_password()
        {
            return Err(ArchiveError::Invalid("metadata lengths or flags"));
        }
        if core_crc != crc32::ieee(&raw[header.offset..end])
            || u32le(ext, 44)? != crc32::ieee(&raw[end + 52..])
        {
            return Err(ArchiveError::Checksum("metadata stored data"));
        }
        let mut packed = copy(&raw[end + 52..])?;
        if flags & 1 != 0 {
            metadata_crypt(
                &mut packed,
                password
                    .filter(|p| !p.is_empty())
                    .ok_or(ArchiveError::PasswordRequired)?,
                core_crc,
            )?;
        }
        let body = dispatch::decode_section(
            &packed,
            plain as usize,
            &[],
            &DecoderOptions::from_header(6, 0, 17)?,
            &mut NoProgress,
        )?;
        if crc32::ieee(&body) != u32le(ext, 40)? {
            return Err(ArchiveError::Checksum("metadata plaintext"));
        }
        Self::parse_body(&body, count)
    }
    pub fn parse_body(body: &[u8], count: usize) -> Result<Self, ArchiveError> {
        if body.len() > MAX_BYTES || count > MAX_RECORDS || count as u64 * 92 > body.len() as u64 {
            return Err(ArchiveError::Invalid("metadata lengths"));
        }
        let mut records = Vec::new();
        records.try_reserve_exact(count)?;
        let mut cursor = 0;
        for _ in 0..count {
            let fixed = bytes(body, cursor, 92)?;
            let length = u32le(fixed, 0)? as usize;
            if length < 92 {
                return Err(ArchiveError::Invalid("metadata record size"));
            }
            let record_bytes = bytes(body, cursor, length)?;
            let path_len = u32le(fixed, 80)? as usize;
            let link_len = u32le(fixed, 84)? as usize;
            let attr_count = u32le(fixed, 88)? as usize;
            if path_len == 0
                || path_len > MAX_PATH
                || link_len > MAX_PATH
                || attr_count > MAX_RECORDS
            {
                return Err(ArchiveError::Invalid("metadata record lengths"));
            }
            let path = copy(bytes(record_bytes, 92, path_len)?)?;
            let link_target = copy(bytes(record_bytes, 92 + path_len, link_len)?)?;
            check_string(&path, false)?;
            check_string(&link_target, true)?;
            let mut at = 92 + path_len + link_len;
            if attr_count * 21 > record_bytes.len() - at {
                return Err(ArchiveError::Invalid("metadata attribute count"));
            }
            let mut attributes = Vec::new();
            attributes.try_reserve_exact(attr_count)?;
            for _ in 0..attr_count {
                let a = bytes(record_bytes, at, 20)?;
                at += 20;
                let name_len = u32le(a, 8)? as usize;
                let data_len = u64le(a, 12)?;
                if name_len == 0 || name_len > MAX_PATH || data_len > MAX_BYTES as u64 {
                    return Err(ArchiveError::Invalid("metadata attribute lengths"));
                }
                let name = copy(bytes(record_bytes, at, name_len)?)?;
                at += name_len;
                check_string(&name, false)?;
                let data = copy(bytes(record_bytes, at, data_len as usize)?)?;
                at += data_len as usize;
                attributes.push(Attribute {
                    platform: Platform::from_wire(u32le(a, 0)?)?,
                    kind: AttributeKind::from_wire(u32le(a, 4)?)?,
                    name,
                    data,
                });
            }
            if at != length {
                return Err(ArchiveError::Invalid("metadata record trailing bytes"));
            }
            let time = |offset| -> Result<Timestamp, ArchiveError> {
                Ok(Timestamp {
                    seconds: u64le(fixed, offset)? as i64,
                    nanoseconds: u32le(fixed, offset + 8)?,
                })
            };
            let member_index = match u32le(fixed, 16)? {
                u32::MAX => None,
                index => Some(index),
            };
            let record = Record {
                path,
                kind: RecordKind::from_wire(u32le(fixed, 4)?)?,
                platform: Platform::from_wire(u32le(fixed, 8)?)?,
                present: u32le(fixed, 12)?,
                member_index,
                mode: u32le(fixed, 20)?,
                uid: u32le(fixed, 24)?,
                gid: u32le(fixed, 28)?,
                windows_attributes: u32le(fixed, 32)?,
                native_flags: u64le(fixed, 36)?,
                atime: time(44)?,
                mtime: time(56)?,
                btime: time(68)?,
                link_target,
                attributes,
                identity: None,
            };
            record.validate()?;
            records.push(record);
            cursor += length;
        }
        if cursor != body.len() {
            return Err(ArchiveError::Invalid("metadata trailing bytes"));
        }
        Ok(Self {
            present: true,
            records,
        })
    }
    pub fn validate(&self, members: &[Member]) -> Result<(), ArchiveError> {
        if !self.present {
            return Ok(());
        }
        if self.records.len() > MAX_RECORDS {
            return Err(ArchiveError::LimitExceeded("metadata record count"));
        }
        let mut refs = Vec::new();
        refs.try_reserve_exact(self.records.len())?;
        let mut covered = zeroed(members.len())?;
        for record in &self.records {
            record.validate()?;
            let path = relative_path(&record.path)?;
            if let Some(index) = record.member_index {
                let index = index as usize;
                let member = members
                    .get(index)
                    .ok_or(ArchiveError::Invalid("metadata member index"))?;
                if covered[index] != 0 || relative_path(&member.name)? != path {
                    return Err(ArchiveError::Invalid("metadata member coverage"));
                }
                covered[index] = 1;
            }
            refs.push((path, record));
        }
        if covered.contains(&0) {
            return Err(ArchiveError::Invalid("metadata member coverage"));
        }
        refs.sort_unstable_by(|a, b| a.0.cmp(&b.0));
        let find = |path: &[u8]| {
            refs.binary_search_by(|r| r.0.as_slice().cmp(path))
                .ok()
                .map(|i| refs[i].1)
        };
        for (index, (path, record)) in refs.iter().enumerate() {
            if index != 0 && refs[index - 1].0 == *path {
                return Err(ArchiveError::Invalid("duplicate metadata path"));
            }
            for (i, b) in path.iter().enumerate() {
                if *b == b'/' && find(&path[..i]).is_some_and(|r| r.kind != RecordKind::Directory) {
                    return Err(ArchiveError::Invalid("metadata ancestor type"));
                }
            }
            if record.kind == RecordKind::Hardlink {
                let target = find(&relative_path(&record.link_target)?)
                    .filter(|r| r.kind == RecordKind::File)
                    .ok_or(ArchiveError::Invalid("hardlink target"))?;
                let a = &members[record.member_index.unwrap() as usize];
                let b = &members[target.member_index.unwrap() as usize];
                if a.crc.is_none() || b.crc.is_none() || a.size != b.size || a.crc != b.crc {
                    return Err(ArchiveError::Invalid("hardlink contents"));
                }
            }
        }
        Ok(())
    }
}
fn append(destination: &mut Vec<u8>, data: &[u8]) -> Result<(), ArchiveError> {
    if data.len() > MAX_BYTES - destination.len() {
        return Err(ArchiveError::LimitExceeded("metadata bytes"));
    }
    destination.try_reserve(data.len())?;
    destination.extend_from_slice(data);
    Ok(())
}
fn check_string(value: &[u8], empty: bool) -> Result<(), ArchiveError> {
    if !empty && value.is_empty() || value.len() > MAX_PATH || value.contains(&0) {
        return Err(ArchiveError::Invalid("metadata name"));
    }
    Ok(())
}
/// Rebase absolute/drive prefixes; reject traversal and Windows stream syntax.
pub fn relative_path(path: &[u8]) -> Result<Vec<u8>, ArchiveError> {
    check_string(path, false)?;
    let path = if path.len() >= 2 && path[0].is_ascii_alphabetic() && path[1] == b':' {
        &path[2..]
    } else {
        path
    };
    let mut result = Vec::new();
    result.try_reserve_exact(path.len())?;
    for part in path.split(|b| *b == b'/' || *b == b'\\') {
        if part.is_empty() || part == b"." {
            continue;
        }
        if part == b".." || part.contains(&b':') {
            return Err(ArchiveError::Invalid("unsafe path"));
        }
        if !result.is_empty() {
            result.push(b'/');
        }
        result.extend_from_slice(part);
    }
    if result.is_empty() {
        return Err(ArchiveError::Invalid("empty path"));
    }
    Ok(result)
}
