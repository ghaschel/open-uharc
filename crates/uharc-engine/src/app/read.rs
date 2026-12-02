//! Listing, integrity testing and rooted extraction over safe archive views.
use super::{
    AppError, CommandOutcome, console, names,
    options::{Command, Invocation, Password},
    output::Output,
    selection,
};
use crate::{
    archive::{ArchiveReader, DecodedArchive, DosTimestamp, Member, ReadOptions},
    metadata::format::RecordKind,
    platform::{fs, time},
};
use std::{
    fs::File,
    io::{self, Write},
    path::Path,
};
pub(super) const RULE: &str =
    "-------------------------------------------------------------------------------\n";
fn pad(bytes: &[u8], width: usize) -> Vec<u8> {
    let mut result = bytes.to_vec();
    result.resize(bytes.len().max(width), b' ');
    result
}
fn display(name: &[u8], unix: bool) -> Vec<u8> {
    name.iter()
        .take(1023)
        .map(|&b| {
            if unix {
                if b == b'\\' {
                    b'/'
                } else {
                    b.to_ascii_lowercase()
                }
            } else {
                b
            }
        })
        .collect()
}
fn datetime(date: u16, time: u16, verbose: bool) -> (String, String) {
    let months = [
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
    ];
    let month = (date >> 5 & 15).clamp(1, 12);
    let day = (date & 31).clamp(1, 31);
    let date = format!(
        "{day:02}-{}-{:04}",
        months[month as usize - 1],
        (date >> 9) + 1980
    );
    let time = if verbose {
        format!(
            "{:02}:{:02}:{:02}",
            time >> 11,
            time >> 5 & 63,
            (time & 31) * 2
        )
    } else {
        format!("{:02}:{:02}", time >> 11, time >> 5 & 63)
    };
    (date, time)
}
pub(super) struct Filters {
    positive: Vec<Vec<u8>>,
    excluded: Vec<Vec<u8>>,
}
impl Filters {
    fn new(inv: &Invocation) -> Result<Self, AppError> {
        let mut result = Self {
            positive: Vec::new(),
            excluded: Vec::new(),
        };
        if inv.modern_selection.is_some() {
            let (positive, excluded) = selection::patterns(inv)?;
            return Ok(Self { positive, excluded });
        }
        let inputs = inv
            .operands
            .iter()
            .map(|arg| names::bytes(arg).map(|b| b.to_vec()))
            .collect::<Result<Vec<_>, _>>()?;
        let prefix = Some(b'!');
        for bytes in inputs {
            if bytes.len() > 1 && prefix == bytes.first().copied() {
                result.excluded.push(bytes[1..].to_vec());
            } else {
                result.positive.push(bytes.to_vec());
            }
        }
        Ok(result)
    }
    pub fn matches(&self, name: &[u8]) -> bool {
        selection::matches(name, &self.positive, &self.excluded)
    }
    pub fn excluded(&self, name: &[u8]) -> bool {
        !selection::matches(name, &[], &self.excluded)
    }
}
fn processing(path: &Path, out: &mut Output) -> Result<(), AppError> {
    out.pieces(
        1,
        &[
            b"Processing archive \"",
            names::bytes(path.as_os_str())?,
            b"\" (created: ",
            time::archive_created(path).as_bytes(),
            b").\n\n",
        ],
    );
    Ok(())
}
fn no_match(out: &mut Output) -> CommandOutcome {
    out.message(0, "\nNo matching files found !\n\nProcess aborted.\n");
    CommandOutcome::UsageError
}
pub(super) fn run(
    inv: &Invocation,
    path: &Path,
    out: &mut Output,
) -> Result<CommandOutcome, AppError> {
    if inv.command != Command::List {
        out.begin();
        out.progress("Reading archive", 0, 0, None, 0);
    }
    let source = match File::open(path) {
        Ok(file) => file,
        Err(_) => {
            out.pieces(
                0,
                &[
                    b"Error: cannot open archive ",
                    names::bytes(path.as_os_str())?,
                    b"\n",
                ],
            );
            return Ok(CommandOutcome::Failed);
        }
    };
    let options = ReadOptions {
        password: match &inv.options.password {
            Password::Inline(p) => Some(p.clone()),
            _ => None,
        },
        ..Default::default()
    };
    let mut reader = match ArchiveReader::new(source, options) {
        Ok(reader) => reader,
        Err(e) => {
            out.pieces(
                0,
                &[
                    b"Error: ",
                    e.to_string().as_bytes(),
                    b" in ",
                    names::bytes(path.as_os_str())?,
                    b"\n",
                ],
            );
            return Ok(CommandOutcome::Failed);
        }
    };
    let filters = Filters::new(inv)?;
    if inv.command == Command::List {
        return list(inv, path, &reader, &filters, out);
    }
    if inv.command == Command::Test && reader.metadata().present {
        out.message(
            1,
            format!(
                "Metadata validated: {} filesystem entries\n",
                reader.metadata().records.len()
            ),
        );
    }
    if !reader.metadata().present
        && inv.command != Command::Test
        && inv.has_selection()
        && !reader.members().iter().any(|m| filters.matches(&m.name))
    {
        return Ok(no_match(out));
    }
    // Decode and check all CRCs before a filesystem write.
    if reader.header().unpacked_size != 0 {
        out.progress("Decompressing archive", 0, 0, None, 0);
    }
    let archive = match reader.decoded_parts(out) {
        Ok(archive) => archive,
        Err(e) => {
            out.message(
                0,
                format!(
                    "Error: payload decoding or CRC validation failed ({e}); nothing extracted\n"
                ),
            );
            return Ok(CommandOutcome::Failed);
        }
    };
    if inv.command == Command::Test {
        out.banner();
        processing(path, out)?;
        out.message(
            1,
            format!(
                "Testing {} file{} ({} bytes)\n",
                archive.members.len(),
                if archive.members.len() == 1 { "" } else { "s" },
                archive.header.unpacked_size
            ),
        );
        out.message(1, RULE);
        for member in archive.members {
            out.pieces(
                1,
                &[
                    b"Testing ",
                    &pad(&member.name, 40),
                    b"                                       OK\n",
                ],
            );
        }
        out.message(1,format!("Completed successfully ({:.3} sec)                                   All files OK\n",out.elapsed()));
        return Ok(CommandOutcome::Success);
    }
    if archive.metadata.present {
        return super::restore::extract(inv, &archive, &filters, out);
    }
    legacy(inv, path, &archive, &filters, out)
}
fn list(
    inv: &Invocation,
    path: &Path,
    reader: &ArchiveReader<File>,
    filters: &Filters,
    out: &mut Output,
) -> Result<CommandOutcome, AppError> {
    let mut members = reader.members().to_vec();
    for record in &reader.metadata().records {
        if record.member_index.is_some() {
            continue;
        }
        let mut name = record.path.clone();
        if record.kind == RecordKind::Directory {
            name.push(b'/');
        }
        members.push(Member {
            name,
            size: 0,
            crc: None,
            dos_date: 0,
            dos_time: 0,
            dos_attributes: if record.kind == RecordKind::Directory {
                16
            } else {
                0
            },
        });
    }
    let selected: Vec<_> = members
        .iter()
        .filter(|m| filters.matches(&m.name))
        .collect();
    if inv.has_selection() && selected.is_empty() {
        return Ok(no_match(out));
    }
    let o = &inv.options;
    if o.bare_list {
        for m in selected {
            let mut line = display(&m.name, o.unix_paths);
            line.push(b'\n');
            out.raw(&line);
        }
        return Ok(CommandOutcome::Success);
    }
    let verbose = o.display == 2;
    out.banner();
    processing(path, out)?;
    out.message(
        1,
        if verbose {
            "file                                size     date        time    attr   crc-32 \n"
        } else {
            "file                                             size     date      time   attr\n"
        },
    );
    out.message(1, RULE);
    let mut total = 0u64;
    let mut lines = 0;
    for m in &selected {
        let name = display(&m.name, o.unix_paths);
        let (date, time) = datetime(m.dos_date, m.dos_time, verbose);
        let attrs: String = [(1, 'R'), (2, 'H'), (4, 'S'), (32, 'A')]
            .iter()
            .map(|&(mask, ch)| {
                if m.dos_attributes & mask != 0 {
                    ch
                } else {
                    '-'
                }
            })
            .collect();
        total += u64::from(m.size);
        if verbose {
            out.pieces(1, &[&name, b"\n"]);
            out.message(
                1,
                format!(
                    "                               {:10}  {date}  {time}  {attrs}  {:08X}\n",
                    m.size,
                    m.crc.unwrap_or(0)
                ),
            );
        } else {
            let short = if name.len() > 48 {
                [&name[..45], b"..."].concat()
            } else {
                pad(&name, 48)
            };
            out.pieces(
                1,
                &[
                    &short,
                    format!(" {:9}  {date}  {time}  {attrs}\n", m.size).as_bytes(),
                ],
            );
        }
        if !console::page(&mut lines, o.assume_yes, out) {
            out.message(1, "\nListing cancelled.\n");
            break;
        }
    }
    out.message(1, RULE);
    out.message(
        1,
        format!(
            "{} file{}                               {total:10}\n",
            selected.len(),
            if selected.len() == 1 { "" } else { "s" }
        ),
    );
    let packed = reader.header().packed_size;
    let mode = if verbose {
        format!(" ({}-mode)", reader.header().codec_name())
    } else {
        String::new()
    };
    let ratio = if o.bits_per_byte {
        format!(
            "{:.3} bpb",
            if total == 0 {
                0.0
            } else {
                f64::from(packed) * 8.0 / total as f64
            }
        )
    } else {
        format!(
            "{:.1}%",
            if total == 0 {
                0.0
            } else {
                f64::from(packed) * 100.0 / total as f64
            }
        )
    };
    out.message(
        1,
        format!("                               {packed:10} packed{mode}, ratio: {ratio}\n\n"),
    );
    Ok(CommandOutcome::Success)
}
fn legacy(
    inv: &Invocation,
    path: &Path,
    archive: &DecodedArchive<'_>,
    filters: &Filters,
    out: &mut Output,
) -> Result<CommandOutcome, AppError> {
    let o = &inv.options;
    let target = names::os(&o.target)?;
    let target = Path::new(&target);
    let flat = inv.command == Command::ExtractFlat;
    let selected = archive
        .members
        .iter()
        .filter(|m| filters.matches(&m.name))
        .count();
    if fs::create_legacy_directory(target).is_err() {
        out.pieces(
            0,
            &[b"Error: cannot create target directory ", &o.target, b"\n"],
        );
        return Ok(CommandOutcome::Failed);
    }
    let mut root = match fs::ExtractionRoot::open(target) {
        Ok(r) => r,
        Err(_) => {
            out.message(0, "Error: cannot safely restore archive directories\n");
            return Ok(CommandOutcome::Failed);
        }
    };
    if !flat {
        for directory in archive.directories {
            let mut clean = match names::legacy_relative(directory) {
                Ok(v) => v,
                Err(_) => {
                    out.message(0, "Error: cannot safely restore archive directories\n");
                    return Ok(CommandOutcome::Failed);
                }
            };
            if clean.is_empty() {
                continue;
            }
            if o.unix_paths {
                clean.make_ascii_lowercase();
            }
            if clean.len() >= 1024 || root.create_directory(&names::os(&clean)?, true).is_err() {
                out.message(0, "Error: cannot safely restore archive directories\n");
                return Ok(CommandOutcome::Failed);
            }
        }
    }
    out.banner();
    processing(path, out)?;
    out.message(
        1,
        format!(
            "Extracting {selected} file{} ({} bytes)\n",
            if selected == 1 { "" } else { "s" },
            archive.header.unpacked_size
        ),
    );
    out.message(1, RULE);
    let (mut offset, mut errors, mut always) = (0usize, 0usize, false);
    for member in archive.members {
        let data = &archive.data[offset..offset + member.size as usize];
        offset += member.size as usize;
        if !filters.matches(&member.name) {
            continue;
        }
        let raw = if flat {
            names::basename(&member.name)
        } else {
            &member.name
        };
        let mut clean = match names::legacy_relative(raw) {
            Ok(v) if !v.is_empty() => v,
            Ok(_) | Err(_) => {
                out.break_line();
                let mut err = io::stderr().lock();
                let _ = err.write_all(b"Security warning: skipping unsafe path traversal: ");
                let _ = err.write_all(&member.name);
                let _ = err.write_all(b"\n");
                errors += 1;
                continue;
            }
        };
        if o.unix_paths {
            clean.make_ascii_lowercase();
        }
        clean.truncate(1023);
        let name = names::os(&clean)?;
        let full = target.join(&name);
        let full = names::bytes(full.as_os_str())?;
        let exists = match root.exists(&name) {
            Ok(v) => v,
            Err(_) => {
                out.pieces(
                    0,
                    &[
                        b"Error: failed to create parent directory for ",
                        full,
                        b"\n",
                    ],
                );
                return Ok(CommandOutcome::Failed);
            }
        };
        match console::file_overwrite(full, exists, o.overwrite, o.assume_yes, &mut always, out) {
            Ok(true) => (),
            Ok(false) => continue,
            Err(_) => {
                out.message(0, "Process aborted.\n");
                return Ok(CommandOutcome::UsageError);
            }
        }
        if root.write_legacy(&name, data, true).is_err() {
            out.pieces(0, &[b"Error: failed to write ", full, b"\n"]);
            return Ok(CommandOutcome::Failed);
        }
        root.restore_legacy(
            &name,
            DosTimestamp {
                date: member.dos_date,
                time: member.dos_time,
            },
            member.dos_attributes,
        );
        out.pieces(
            1,
            &[
                b"Extracting ",
                &pad(&clean, 40),
                b"                                     OK\n",
            ],
        );
    }
    if errors > 0 {
        out.message(
            0,
            format!("\nExtraction FAILED: {errors} error(s) detected.\n"),
        );
        Ok(CommandOutcome::Failed)
    } else {
        out.message(1,format!("Completed successfully ({:.3} sec)                                   All files OK\n",out.elapsed()));
        Ok(CommandOutcome::Success)
    }
}
