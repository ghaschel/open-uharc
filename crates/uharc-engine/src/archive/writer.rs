//! Archive assembly with explicit options, directory provenance and owned output.
#![forbid(unsafe_code)]
#![warn(clippy::all)]
use super::{ArchiveError, DosTimestamp, Header, MemberInput, wire::*};
use crate::{encoders::dispatch, metadata::format::Metadata};
use std::{
    collections::HashMap,
    io::{Seek, SeekFrom, Write},
};
use uharc_core::{
    options::EncoderOptions,
    progress::{ProgressEvent, ProgressSink, Stage},
    shared::{
        crc32,
        crypto::{CryptoKey, DEFAULT_PASSWORD},
    },
};

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub enum PathMode {
    #[default]
    Canonical,
    Strip,
    Relative,
    Full,
    Explicit,
}
impl PathMode {
    fn preserves(self) -> bool {
        matches!(self, Self::Relative | Self::Full | Self::Explicit)
    }
}
#[derive(Debug, Clone)]
pub struct DirectoryLayout {
    pub directories: Vec<Vec<u8>>,
    pub member_directories: Vec<u32>,
}
#[derive(Debug, Clone)]
pub struct WriterOptions {
    pub encoder: EncoderOptions,
    pub paths: PathMode,
    pub directories: Option<DirectoryLayout>,
    pub password: Option<Vec<u8>>,
    pub encrypt_headers: bool,
    pub created: DosTimestamp,
}
impl Default for WriterOptions {
    fn default() -> Self {
        Self {
            encoder: EncoderOptions::default(),
            paths: PathMode::default(),
            directories: None,
            password: None,
            encrypt_headers: true,
            created: DosTimestamp::default(),
        }
    }
}
pub struct ArchiveWriter<W> {
    destination: W,
    options: WriterOptions,
}
impl<W: Write + Seek> ArchiveWriter<W> {
    /// A new destination avoids silently retaining bytes from an older archive.
    pub fn new(mut destination: W, options: WriterOptions) -> Result<Self, ArchiveError> {
        if destination.seek(SeekFrom::End(0))? != 0 {
            return Err(ArchiveError::Invalid("nonempty output"));
        }
        destination.seek(SeekFrom::Start(0))?;
        Ok(Self {
            destination,
            options,
        })
    }
    pub fn write(
        mut self,
        members: &[MemberInput<'_>],
        metadata: Option<&Metadata>,
        progress: &mut dyn ProgressSink,
    ) -> Result<W, ArchiveError> {
        let raw = encode_archive(members, &self.options, metadata, progress)?;
        progress.update(ProgressEvent {
            stage: Stage::WritingArchive,
            completed: 0,
            total: Some(raw.len() as u64),
            packed: raw.len() as u64,
        });
        self.destination.write_all(&raw)?;
        self.destination.flush()?;
        progress.update(ProgressEvent {
            stage: Stage::WritingArchive,
            completed: raw.len() as u64,
            total: Some(raw.len() as u64),
            packed: raw.len() as u64,
        });
        Ok(self.destination)
    }
}
/// Assemble a validated archive into an owned buffer without copying it into a
/// writer. Compression/metadata progress is reported here; the caller owns the
/// eventual output write and its progress. No archive is returned on failure.
pub fn encode_archive(
    members: &[MemberInput<'_>],
    options: &WriterOptions,
    metadata: Option<&Metadata>,
    progress: &mut dyn ProgressSink,
) -> Result<Vec<u8>, ArchiveError> {
    let mut raw = if members.is_empty() {
        if metadata.is_none() {
            return Err(ArchiveError::Invalid("empty member list"));
        }
        empty_core(options.password.as_deref())?
    } else {
        let payload = dispatch::encode_payload(members, &options.encoder, progress)?;
        let size = total_size(members)?;
        let descriptor = options.encoder.decoder_options(u64::from(size))?;
        progress.update(ProgressEvent {
            stage: Stage::WritingMetadata,
            completed: 0,
            total: None,
            packed: payload.len() as u64,
        });
        assemble_core(
            members,
            descriptor.filters.bits(),
            descriptor.order.value(),
            payload,
            options,
        )?
    };
    let password = options.password.as_deref().filter(|p| !p.is_empty());
    if metadata.is_some() || password.is_some() {
        let header = Header::parse(&raw)?;
        if let Some(metadata) = metadata {
            // Validate against the authoritative stored names while the core is
            // still unencrypted, avoiding a full archive copy and decryption.
            let (entries, _) = header.entries(&raw)?;
            metadata.validate(&entries)?;
        }
        // This symmetric cipher restarts independently for each section.
        header.decrypt(&mut raw, password)?;
    }
    if let Some(metadata) = metadata {
        raw = metadata.append(raw, password)?;
    }
    Ok(raw)
}
fn total_size(members: &[MemberInput<'_>]) -> Result<u32, ArchiveError> {
    let total = members
        .iter()
        .try_fold(0u64, |n, m| n.checked_add(m.data.len() as u64))
        .ok_or(ArchiveError::LimitExceeded("payload size"))?;
    u32::try_from(total).map_err(|_| ArchiveError::LimitExceeded("payload size"))
}
fn split(name: &[u8]) -> (&[u8], &[u8]) {
    match name.iter().rposition(|&b| b == b'/' || b == b'\\') {
        Some(at) => (&name[..at + 1], &name[at + 1..]),
        None => (&[], name),
    }
}
fn directory(name: &[u8]) -> Result<Vec<u8>, ArchiveError> {
    let mut out = copy(name)?;
    for b in &mut out {
        if *b == b'/' {
            *b = b'\\';
        }
    }
    Ok(out)
}
fn append_name(out: &mut Vec<u8>, name: &[u8]) -> Result<(), ArchiveError> {
    if name.len() > 255 || name.contains(&0) {
        return Err(ArchiveError::Invalid("name length or NUL"));
    }
    if out.len() + name.len() + 1 > 0xff_ffff {
        return Err(ArchiveError::LimitExceeded("name table"));
    }
    out.try_reserve(name.len() + 1)?;
    out.push(name.len() as u8);
    out.extend_from_slice(name);
    Ok(())
}
fn names(
    members: &[MemberInput<'_>],
    options: &WriterOptions,
) -> Result<(Vec<u8>, Vec<u16>, u16), ArchiveError> {
    let mut dirs: Vec<Vec<u8>> = Vec::new();
    let mut indices = Vec::new();
    indices.try_reserve_exact(members.len())?;
    let source = options
        .directories
        .as_ref()
        .filter(|d| options.paths == PathMode::Strip || d.directories.len() <= u16::MAX as usize);
    if let Some(layout) = source {
        if layout.directories.is_empty() {
            return Err(ArchiveError::Invalid("directory layout"));
        }
        let count = if options.paths == PathMode::Strip {
            1
        } else {
            layout.directories.len()
        };
        dirs.try_reserve_exact(count)?;
        for d in &layout.directories[..count] {
            dirs.push(if options.paths.preserves() {
                directory(d)?
            } else {
                Vec::new()
            });
        }
        for m in members {
            let index = *layout
                .member_directories
                .get(m.command_rank as usize)
                .ok_or(ArchiveError::Invalid("directory rank"))? as usize;
            let selected = layout
                .directories
                .get(index)
                .ok_or(ArchiveError::Invalid("directory index"))?;
            if options.paths.preserves() && directory(selected)? != directory(split(m.name).0)? {
                return Err(ArchiveError::Invalid("directory provenance"));
            }
            indices.push(if options.paths == PathMode::Strip {
                0
            } else {
                index as u16
            });
        }
    } else if options.paths.preserves() {
        let mut known = HashMap::new();
        known.try_reserve(members.len().min(u16::MAX as usize))?;
        dirs.try_reserve(members.len().min(u16::MAX as usize))?;
        for m in members {
            let d = directory(split(m.name).0)?;
            let index = if let Some(&i) = known.get(&d) {
                i
            } else {
                if dirs.len() == u16::MAX as usize {
                    return Err(ArchiveError::LimitExceeded("directory count"));
                }
                let i = dirs.len() as u16;
                dirs.push(copy(&d)?);
                known.insert(d, i);
                i
            };
            indices.push(index);
        }
    } else {
        let count = if options.paths == PathMode::Strip || members.len() > u16::MAX as usize {
            1
        } else {
            members.len()
        };
        dirs.try_reserve_exact(count)?;
        dirs.resize_with(count, Vec::new);
        for (f, m) in members.iter().enumerate() {
            indices.push(if count == 1 {
                0
            } else if (m.command_rank as usize) < count {
                m.command_rank as u16
            } else {
                f as u16
            });
        }
    }
    let mut names = Vec::new();
    for d in &dirs {
        append_name(&mut names, d)?;
    }
    for m in members {
        let name = split(m.name).1;
        let name = if name.is_empty() && !options.paths.preserves() {
            b"file"
        } else {
            name
        };
        append_name(&mut names, name)?;
    }
    Ok((names, indices, dirs.len() as u16))
}
fn assemble_core(
    members: &[MemberInput<'_>],
    mut family: u8,
    mut order: u8,
    payload: Vec<u8>,
    options: &WriterOptions,
) -> Result<Vec<u8>, ArchiveError> {
    if members.is_empty() || members.len() > 0xff_ffff {
        return Err(ArchiveError::Invalid("member count"));
    }
    let total = total_size(members)?;
    if payload.len() > u32::MAX as usize {
        return Err(ArchiveError::LimitExceeded("packed size"));
    }
    if total == 0 {
        if !payload.is_empty() {
            return Err(ArchiveError::Invalid("empty stream"));
        }
        family = 1;
        order = 0;
    }
    let count = members.len();
    let (names, indices, ndirs) = names(members, options)?;
    let mut attrs = zeroed(11 * count)?;
    let mut crcs = zeroed(4 * count)?;
    let mut previous = 0u32;
    for (i, m) in members.iter().enumerate() {
        attrs[2 * i..2 * i + 2].copy_from_slice(&m.modified.date.to_le_bytes());
        attrs[2 * count + 2 * i..2 * count + 2 * i + 2]
            .copy_from_slice(&m.modified.time.to_le_bytes());
        attrs[4 * count + i] = indices[i] as u8;
        attrs[5 * count + i] = (indices[i] >> 8) as u8;
        attrs[10 * count + i] = if m.dos_attributes == 0 {
            0x20
        } else {
            m.dos_attributes
        };
        let size = m.data.len() as u32;
        let delta = previous.wrapping_sub(size).to_le_bytes();
        previous = size;
        for j in 0..4 {
            attrs[(6 + j) * count + i] = delta[j];
        }
        crcs[4 * i..4 * i + 4].copy_from_slice(&crc32::ieee(m.data).to_le_bytes());
    }
    let checksum = (!crc32::update(crc32::update(u32::MAX, &crcs), &names)) as u16;
    let attr_checksum = crc32::ieee(&attrs) as u16;
    let mut packed_names = dispatch::encode_metadata(&names)?;
    let mut packed_attrs = dispatch::encode_metadata(&attrs)?;
    if packed_names.len() > 0xff_ffff || packed_attrs.len() > 0xff_ffff {
        return Err(ArchiveError::LimitExceeded("packed metadata"));
    }
    let key = CryptoKey::new(DEFAULT_PASSWORD);
    key.apply_section(&mut crcs);
    key.apply_section(&mut packed_names);
    key.apply_section(&mut packed_attrs);
    let mut header = [0u8; 39];
    header[..4].copy_from_slice(b"UHA\x06");
    header[4..8].copy_from_slice(&options.created.packed().to_le_bytes());
    let password = options.password.as_deref().filter(|p| !p.is_empty());
    header[8] = if password.is_some() {
        if options.encrypt_headers { 6 } else { 2 }
    } else {
        0
    };
    header[9] = family;
    header[10] = order;
    header[11..13].copy_from_slice(&ndirs.to_le_bytes());
    header[13..17].copy_from_slice(&total.to_le_bytes());
    header[17..21].copy_from_slice(&(payload.len() as u32).to_le_bytes());
    for (offset, value) in [
        (21, count),
        (24, names.len()),
        (27, packed_names.len()),
        (30, packed_attrs.len()),
    ] {
        header[offset..offset + 3].copy_from_slice(&(value as u32).to_le_bytes()[..3]);
    }
    header[33..35].copy_from_slice(&checksum.to_le_bytes());
    header[35..37].copy_from_slice(&attr_checksum.to_le_bytes());
    let length = 39usize
        .checked_add(payload.len())
        .and_then(|n| n.checked_add(crcs.len() + packed_names.len() + packed_attrs.len()))
        .ok_or(ArchiveError::LimitExceeded("archive size"))?;
    // Reuse the codec's allocation. Only the small header needs space before
    // the payload; the checked move supports overlapping source/destination.
    let mut raw = payload;
    let packed_length = raw.len();
    raw.try_reserve_exact(length - packed_length)?;
    raw.resize(packed_length + header.len(), 0);
    raw.copy_within(..packed_length, header.len());
    raw[..header.len()].copy_from_slice(&mask_header(header));
    raw.extend_from_slice(&crcs);
    raw.extend_from_slice(&packed_names);
    raw.extend_from_slice(&packed_attrs);
    Ok(raw)
}
pub(crate) fn empty_core(password: Option<&[u8]>) -> Result<Vec<u8>, ArchiveError> {
    let mut header = [0u8; 39];
    header[..4].copy_from_slice(b"UHA\x06");
    if password.is_some_and(|p| !p.is_empty()) {
        header[8] = 6;
    }
    copy(&mask_header(header))
}
