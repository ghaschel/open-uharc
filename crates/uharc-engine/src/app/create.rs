//! Source capture, original member ordering and atomic archive publication.
use super::{
    AppError, CommandOutcome, console,
    extensions::EXTENSIONS,
    names,
    options::{Command, Invocation, Password},
    output::Output,
    selection,
};
use crate::{
    archive::{DirectoryLayout, MemberInput, PathMode, WriterOptions, encode_archive},
    metadata::format::{Metadata, Record, RecordKind},
    platform::{
        fs::{self, ExtractionRoot, MetadataReport},
        time,
    },
};
use std::{cmp::Ordering, io, path::Path};
use uharc_core::{options::CompressionMode, shared::ppm::frontier::member_priority};
struct Input {
    data: Vec<u8>,
    rank: usize,
    attributes: u8,
    modified: u32,
    priority: u32,
}
fn key(name: &[u8]) -> u32 {
    let mut ext = [0u8; 3];
    if let Some(dot) = name.iter().rposition(|&b| b == b'.') {
        for (out, &b) in ext.iter_mut().zip(&name[dot + 1..]) {
            *out = b.to_ascii_uppercase();
        }
    }
    let n = ext.iter().position(|&b| b == 0).unwrap_or(3);
    if n != 0
        && let Some(index) = EXTENSIONS.iter().position(|&v| v == &ext[..n])
    {
        return (if index < 68 { 0x0d } else { 0x0f }) << 24 | index as u32;
    }
    0x0e000000 | u32::from(ext[0]) << 16 | u32::from(ext[1]) << 8 | u32::from(ext[2])
}
fn case_order(a: &[u8], b: &[u8]) -> Ordering {
    a.iter()
        .map(u8::to_ascii_lowercase)
        .cmp(b.iter().map(u8::to_ascii_lowercase))
}
fn identity(a: &Record, b: &Record) -> bool {
    a.identity.zip(b.identity).is_some_and(|(a, b)| {
        (a.device, a.inode, a.inode_high) == (b.device, b.inode, b.inode_high)
    })
}
fn fail(out: &mut Output, parts: &[&[u8]]) -> Result<CommandOutcome, AppError> {
    out.pieces(0, parts);
    Ok(CommandOutcome::Failed)
}
fn mode(mode: CompressionMode) -> &'static str {
    match mode {
        CompressionMode::Store => "STORE",
        CompressionMode::Rle => "RLE",
        CompressionMode::Lz78 => "LZ78",
        CompressionMode::Lzp => "LZP",
        CompressionMode::Ppm => "PPM",
        CompressionMode::Alz1 => "ALZ-m1",
        CompressionMode::Alz2 => "ALZ-m2",
        CompressionMode::Alz3 => "ALZ-m3",
    }
}
pub(super) fn create(
    inv: &Invocation,
    archive: &Path,
    out: &mut Output,
) -> Result<CommandOutcome, AppError> {
    let o = &inv.options;
    if !console::archive_overwrite(archive, o.overwrite, o.assume_yes, out)? {
        return Ok(CommandOutcome::UsageError);
    }
    out.begin();
    out.banner();
    out.message(1, "Searching files ...\n");
    let collection = match selection::collect(inv, inv.modern_selection.is_some() && inv.command == Command::Move) {
        Ok(value) => value,
        Err(error @ AppError::InvalidArgument(_)) => return Err(error),
        Err(_) => return fail(out, &[b"Error: source scan failed (unreadable path, unsupported object, or conflicting archive names)\n"]),
    };
    if collection.sources.is_empty() {
        out.message(0, "\nNo matching files found !\n\nProcess aborted.\n");
        return Ok(CommandOutcome::UsageError);
    }
    let archive_absolute = fs::absolute(archive)?;
    let existing = if fs::kind(archive).is_ok() {
        match fs::capture(archive, Vec::new(), None, &mut MetadataReport::default()) {
            Ok(r) => Some(r),
            Err(_) => return fail(out, &[b"Error: cannot inspect existing output archive\n"]),
        }
    } else {
        None
    };
    let stub = if let Some(stub) = &o.sfx {
        let result = if stub.is_empty() {
            std::fs::read("UHARCSFX.EXE").or_else(|_| std::fs::read("uharcsfx.exe"))
        } else {
            std::fs::read(names::os(stub)?)
        };
        match result{Ok(bytes) if !bytes.is_empty()=>bytes,_=>return fail(out,&[b"Error: cannot read self-extractor stub; supply -sfx<path> or UHARCSFX.EXE in the current directory\n"])}
    } else {
        Vec::new()
    };
    let mut report = MetadataReport::default();
    let mut ignored = MetadataReport::default();
    let mut seen = 0;
    let mut metadata = Metadata {
        present: o.metadata,
        records: Vec::new(),
    };
    let mut inputs = Vec::new();
    let mut total = 0u64;
    out.progress(
        "Reading files",
        0,
        collection.sources.len() as u64,
        Some(0),
        1,
    );
    for (rank, source) in collection.sources.iter().enumerate() {
        let disk = names::bytes(source.disk.as_os_str())?;
        let mut record = match fs::capture_for_create(
            &source.disk,
            source.name.clone(),
            None,
            o.metadata,
            if o.metadata {
                &mut report
            } else {
                &mut ignored
            },
        ) {
            Ok(r) => r,
            Err(_) => return fail(out, &[b"Error: cannot capture source ", disk, b"\n"]),
        };
        out.issues(&report, &mut seen);
        if fs::absolute(&source.disk)? == archive_absolute
            || existing
                .as_ref()
                .is_some_and(|existing| identity(&record, existing))
        {
            return fail(
                out,
                &[
                    b"Error: output archive is also selected as a source (",
                    disk,
                    b"); exclude it or choose another output\n",
                ],
            );
        }
        if !o.metadata && record.kind != RecordKind::File {
            return fail(
                out,
                &[
                    b"Error: links require metadata preservation (",
                    disk,
                    b")\n",
                ],
            );
        }
        if record.kind == RecordKind::Symlink
            && matches!(o.paths, PathMode::Canonical | PathMode::Strip)
        {
            return fail(
                out,
                &[
                    b"Error: symbolic links need preserved paths; use -pr, -pf, or -pe (",
                    disk,
                    b")\n",
                ],
            );
        }
        if record.kind == RecordKind::File {
            let size = record.identity.unwrap().size;
            if size > u64::from(u32::MAX) || total + size > u64::from(u32::MAX) {
                return fail(
                    out,
                    &[
                        b"Error: total uncompressed size exceeds UHA 4 GiB limit (file: ",
                        disk,
                        b")\n",
                    ],
                );
            }
            let data = match fs::read_source(&source.disk, &record) {
                Ok(v) => v,
                Err(_) => {
                    return fail(
                        out,
                        &[
                            b"Error: cannot read source or source changed: ",
                            disk,
                            b"\n",
                        ],
                    );
                }
            };
            total += data.len() as u64;
            inputs.push(Input {
                data,
                rank,
                attributes: fs::dos_attributes(&source.disk),
                modified: if record.mtime.seconds > 0 {
                    record.mtime.seconds as u32
                } else {
                    0
                },
                priority: 0,
            });
            if o.metadata
                && record.identity.unwrap().links > 1
                && let Some(target) = metadata.records.iter().find(|r| {
                    r.kind == RecordKind::File
                        && r.identity.is_some_and(|i| i.links > 1)
                        && identity(r, &record)
                })
            {
                record.kind = RecordKind::Hardlink;
                record.link_target = target.path.clone();
                record.atime = target.atime;
            }
        }
        metadata.records.push(record);
        out.progress(
            "Reading files",
            rank as u64 + 1,
            collection.sources.len() as u64,
            Some(total),
            1,
        );
    }
    out.progress("Analyzing files", 0, 0, None, 0);
    if inputs.len() > 1 {
        for input in &mut inputs {
            let base = names::basename(&collection.sources[input.rank].name);
            let bonus = if o.encoder.mode == CompressionMode::Ppm {
                member_priority(&input.data).map_err(|e| io::Error::other(e.to_string()))?
            } else {
                0
            };
            input.priority = key(base).wrapping_sub(bonus);
        }
        inputs.sort_by(|a, b| {
            a.data
                .is_empty()
                .cmp(&b.data.is_empty())
                .reverse()
                .then_with(|| {
                    if a.data.is_empty() {
                        Ordering::Equal
                    } else {
                        a.priority
                            .cmp(&b.priority)
                            .then_with(|| b.data.len().cmp(&a.data.len()))
                    }
                })
                .then_with(|| {
                    case_order(
                        names::basename(&collection.sources[a.rank].name),
                        names::basename(&collection.sources[b.rank].name),
                    )
                })
                .then(a.rank.cmp(&b.rank))
        });
    }
    for (index, input) in inputs.iter().enumerate() {
        metadata.records[input.rank].member_index = Some(index as u32);
    }
    let members: Vec<_> = inputs
        .iter()
        .map(|i| MemberInput {
            name: &collection.sources[i.rank].name,
            data: &i.data,
            modified: time::member_time(i.modified),
            command_rank: i.rank as u32,
            dos_attributes: i.attributes,
        })
        .collect();
    let options = WriterOptions {
        encoder: o.encoder,
        paths: o.paths,
        directories: Some(DirectoryLayout {
            directories: collection.directories,
            member_directories: collection.sources.iter().map(|s| s.directory).collect(),
        }),
        password: match &o.password {
            Password::Inline(p) => Some(p.clone()),
            _ => None,
        },
        encrypt_headers: o.encrypt_headers,
        created: time::now(),
    };
    out.pieces(
        1,
        &[
            b"Creating archive \"",
            names::bytes(archive.as_os_str())?,
            b"\".\n\n",
        ],
    );
    let raw = match encode_archive(&members, &options, o.metadata.then_some(&metadata), out) {
        Ok(v) => v,
        Err(e) => {
            out.message(
                0,
                format!("Error: compression or metadata encoding failed ({e})\n"),
            );
            return Ok(CommandOutcome::Failed);
        }
    };
    let size = stub
        .len()
        .checked_add(raw.len())
        .ok_or_else(|| io::Error::other("archive size overflow"))?;
    let archive_data = if stub.is_empty() {
        raw
    } else {
        let mut archive_data = stub;
        archive_data
            .try_reserve_exact(raw.len())
            .map_err(|e| io::Error::other(e.to_string()))?;
        archive_data.extend_from_slice(&raw);
        archive_data
    };
    out.progress("Writing archive", 0, size as u64, None, 0);
    let parent = archive_absolute.parent().ok_or(AppError::InvalidName)?;
    let leaf = archive_absolute.file_name().ok_or(AppError::InvalidName)?;
    let written = ExtractionRoot::open(parent)
        .and_then(|mut root| root.write_legacy(leaf, &archive_data, true));
    if written.is_err() {
        return fail(
            out,
            &[
                b"Error: cannot write archive ",
                names::bytes(archive.as_os_str())?,
                b"\n",
            ],
        );
    }
    out.progress("Writing archive", size as u64, size as u64, None, 0);
    let mut outcome = if report.is_exact() {
        CommandOutcome::Success
    } else {
        CommandOutcome::MetadataIncomplete
    };
    let label = if outcome == CommandOutcome::Success {
        "Completed successfully"
    } else {
        "Archive saved with incomplete metadata"
    };
    let elapsed = out.elapsed();
    out.message(
        if outcome == CommandOutcome::Success {
            1
        } else {
            0
        },
        format!("{label} ({elapsed:.3} sec)\n"),
    );
    out.message(
        1,
        format!(
            "Files: {} | Input: {total} bytes | Archive: {size} bytes | {}\n",
            members.len(),
            if members.is_empty() {
                "STORE"
            } else {
                mode(o.encoder.mode)
            }
        ),
    );
    if o.metadata {
        out.message(
            1,
            format!(
                "Metadata: {} filesystem entry records saved\n",
                metadata.records.len()
            ),
        );
    }
    if !report.is_exact() {
        out.message(
            0,
            format!(
                "Metadata: {} unsupported, {} failed, {} different\n",
                report.unsupported, report.failed, report.different
            ),
        );
    }
    if total != 0 {
        out.message(
            1,
            format!(
                "Ratio: {:.2}% of input | Average: {:.2} MiB/s\n",
                100.0 * size as f64 / total as f64,
                if elapsed > 0.0 {
                    total as f64 / 1048576.0 / elapsed
                } else {
                    0.0
                }
            ),
        );
    } else {
        out.message(1, "Ratio: n/a (empty input)\n");
    }
    if outcome == CommandOutcome::Success && o.clear_archive_attribute {
        for source in &collection.sources {
            if fs::clear_archive_attribute(&source.disk).is_err() {
                out.pieces(
                    0,
                    &[
                        b"Warning: cannot clear archive attribute on ",
                        names::bytes(source.disk.as_os_str())?,
                        b"\n",
                    ],
                );
            }
        }
    }
    if outcome == CommandOutcome::Success && inv.command == Command::Move {
        for (source, saved) in collection.sources.iter().zip(&metadata.records) {
            let current = fs::capture(
                &source.disk,
                Vec::new(),
                None,
                &mut MetadataReport::default(),
            );
            let changed = current.as_ref().map_or(true, |current| {
                !identity(current, saved)
                    || current.kind
                        != if saved.kind == RecordKind::Hardlink {
                            RecordKind::File
                        } else {
                            saved.kind
                        }
                    || (saved.kind != RecordKind::Directory
                        && (current.identity.unwrap().size != saved.identity.unwrap().size
                            || current.mtime != saved.mtime))
                    || (saved.kind == RecordKind::Symlink
                        && current.link_target != saved.link_target)
            });
            if changed {
                out.pieces(
                    0,
                    &[
                        b"Warning: source changed; keeping ",
                        names::bytes(source.disk.as_os_str())?,
                        b"\n",
                    ],
                );
                outcome = CommandOutcome::MetadataIncomplete;
            } else if fs::remove(&source.disk).is_err() {
                out.pieces(
                    0,
                    &[
                        b"Warning: could not delete ",
                        names::bytes(source.disk.as_os_str())?,
                        b"\n",
                    ],
                );
                outcome = CommandOutcome::MetadataIncomplete;
            }
        }
    }
    Ok(outcome)
}
