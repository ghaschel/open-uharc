//! Plan every metadata destination before creating links or applying attributes.
use super::{
    AppError, CommandOutcome, console, names,
    options::{Command, Invocation},
    output::Output,
    read::Filters,
};
use crate::{
    archive::DecodedArchive,
    metadata::format::{LINK_DIRECTORY, RecordKind, relative_path},
    platform::fs::{ExtractionRoot, IssueKind, MetadataReport},
};
use std::{
    collections::{HashMap, HashSet},
    ffi::OsString,
    path::Path,
};
struct Item {
    path: Vec<u8>,
    native: OsString,
    selected: bool,
    written: bool,
    target: Option<usize>,
}
fn failure(out: &mut Output, prefix: &[u8], path: &[u8]) -> Result<CommandOutcome, AppError> {
    out.pieces(0, &[prefix, path, b"\n"]);
    Ok(CommandOutcome::Failed)
}
fn confirm(
    root: &mut ExtractionRoot,
    item: &Item,
    inv: &Invocation,
    always: &mut bool,
    out: &mut Output,
) -> Result<bool, AppError> {
    let exists = root
        .exists(&item.native)
        .map_err(|e| std::io::Error::other(e.to_string()))?;
    let mut full = inv.options.target.clone();
    full.push(b'/');
    full.extend_from_slice(&item.path);
    console::file_overwrite(
        &full,
        exists,
        inv.options.overwrite,
        inv.options.assume_yes,
        always,
        out,
    )
}
pub(super) fn extract(
    inv: &Invocation,
    archive: &DecodedArchive<'_>,
    filters: &Filters,
    out: &mut Output,
) -> Result<CommandOutcome, AppError> {
    let o = &inv.options;
    let flat = inv.command == Command::ExtractFlat;
    let records = &archive.metadata.records;
    let mut items = Vec::new();
    let mut originals = HashMap::new();
    for (i, r) in records.iter().enumerate() {
        originals.insert(
            relative_path(&r.path).map_err(|e| std::io::Error::other(e.to_string()))?,
            i,
        );
        let mut path = match relative_path(if flat {
            names::basename(&r.path)
        } else {
            &r.path
        }) {
            Ok(v) => v,
            Err(_) => {
                return failure(
                    out,
                    b"Error: invalid metadata paths or payload layout; nothing extracted",
                    b"",
                );
            }
        };
        if o.unix_paths {
            path.make_ascii_lowercase();
        }
        let selected = !(flat && r.kind == RecordKind::Directory) && filters.matches(&r.path);
        if selected
            && (flat || o.unix_paths)
            && matches!(r.kind, RecordKind::Hardlink | RecordKind::Symlink)
        {
            return failure(out,b"Error: flattening or lowercasing selected links changes their targets; use x without -u",b"");
        }
        items.push(Item {
            native: names::os(&path)?,
            path,
            selected,
            written: false,
            target: None,
        });
    }
    for (item, record) in items.iter_mut().zip(records) {
        if record.kind == RecordKind::Hardlink {
            item.target = relative_path(&record.link_target)
                .ok()
                .and_then(|path| originals.get(&path).copied());
            if item.target.is_none() {
                return failure(
                    out,
                    b"Error: invalid metadata paths or payload layout; nothing extracted",
                    b"",
                );
            }
        }
    }
    if !flat {
        let directories: HashMap<_, _> = items
            .iter()
            .enumerate()
            .filter(|(i, _)| records[*i].kind == RecordKind::Directory)
            .map(|(i, item)| (item.path.clone(), i))
            .collect();
        let mut ancestors = HashSet::new();
        for item in &items {
            if item.selected {
                for (at, &b) in item.path.iter().enumerate() {
                    if b == b'/'
                        && let Some(&index) = directories.get(&item.path[..at])
                        && !filters.excluded(&records[index].path)
                    {
                        ancestors.insert(index);
                    }
                }
            }
        }
        for i in ancestors {
            items[i].selected = true;
        }
    }
    let mut selected_names = HashSet::new();
    let mut matched = 0;
    for item in &items {
        if item.selected {
            matched += 1;
            if !selected_names.insert(item.path.clone()) {
                return failure(
                    out,
                    b"Error: invalid metadata paths or payload layout; nothing extracted",
                    b"",
                );
            }
        }
    }
    if matched == 0 && !inv.operands.is_empty() {
        out.message(0, "No matching files found !\n");
        return Ok(CommandOutcome::UsageError);
    }
    let mut offsets = vec![0usize];
    for member in archive.members {
        offsets.push(offsets.last().unwrap() + member.size as usize);
    }
    let payload = |record: usize| {
        let index = records[record].member_index.unwrap() as usize;
        &archive.data[offsets[index]..offsets[index + 1]]
    };
    out.banner();
    out.message(
        1,
        format!(
            "Extracting {matched} filesystem entries ({} bytes)\n",
            archive.header.unpacked_size
        ),
    );
    let target = names::os(&o.target)?;
    let mut root = match ExtractionRoot::open(Path::new(&target)) {
        Ok(r) => r,
        Err(_) => {
            return failure(
                out,
                b"Error: cannot safely open output directory ",
                &o.target,
            );
        }
    };
    for item in &items {
        if item.selected && root.exists(&item.native).is_err() {
            return failure(
                out,
                b"Error: unsafe or unsupported destination ",
                &item.path,
            );
        }
    }
    let (mut written, mut always) = (0u64, false);
    let mut directories = Vec::new();
    for (i, item) in items.iter_mut().enumerate() {
        if !item.selected || records[i].kind != RecordKind::Directory {
            continue;
        }
        if root.create_directory(&item.native, false).is_err() {
            return failure(out, b"Error: cannot create directory ", &item.path);
        }
        item.written = true;
        written += 1;
        out.progress("Restoring files", written, matched, None, 2);
        directories.push(i);
    }
    for i in 0..items.len() {
        let record = &records[i];
        if !items[i].selected || !matches!(record.kind, RecordKind::File | RecordKind::Hardlink) {
            continue;
        }
        if record.kind == RecordKind::Hardlink && items[items[i].target.unwrap()].selected {
            continue;
        }
        match confirm(&mut root, &items[i], inv, &mut always, out) {
            Ok(true) => (),
            Ok(false) => continue,
            Err(_) => {
                return failure(
                    out,
                    b"Extraction aborted: unsafe destination or overwrite declined",
                    b"",
                );
            }
        };
        if root.write(&items[i].native, payload(i), true).is_err() {
            return failure(out, b"Error: cannot write ", &items[i].path);
        }
        items[i].written = true;
        written += 1;
        out.progress("Restoring files", written, matched, None, 2);
    }
    for i in 0..items.len() {
        let record = &records[i];
        if !items[i].selected
            || items[i].written
            || !matches!(record.kind, RecordKind::Hardlink | RecordKind::Symlink)
        {
            continue;
        }
        match confirm(&mut root, &items[i], inv, &mut always, out) {
            Ok(true) => (),
            Ok(false) => continue,
            Err(_) => {
                return failure(
                    out,
                    b"Extraction aborted: unsafe destination or overwrite declined",
                    b"",
                );
            }
        };
        let result = if record.kind == RecordKind::Symlink {
            root.symlink(
                &items[i].native,
                &names::os(&record.link_target)?,
                record.present & LINK_DIRECTORY != 0,
                true,
            )
        } else {
            let target = items[i].target.unwrap();
            if items[target].written {
                root.hardlink(&items[i].native, &items[target].native, true)
            } else {
                root.write(&items[i].native, payload(i), true)
            }
        };
        if result.is_err() {
            return failure(out, b"Error: cannot restore link ", &items[i].path);
        }
        items[i].written = true;
        written += 1;
        out.progress("Restoring files", written, matched, None, 2);
    }
    let mut report = MetadataReport::default();
    let mut seen = 0;
    if o.metadata {
        for (i, item) in items.iter().enumerate() {
            let record = &records[i];
            if !item.written
                || record.kind == RecordKind::Directory
                || record.kind == RecordKind::Hardlink && items[item.target.unwrap()].written
            {
                continue;
            }
            let result = root.apply(&item.native, record, &mut report);
            out.issues(&report, &mut seen);
            if result.is_err() {
                return failure(out, b"Error: cannot access metadata for ", &item.path);
            }
        }
        directories.sort_by(|&a, &b| {
            items[b]
                .path
                .len()
                .cmp(&items[a].path.len())
                .then_with(|| items[a].path.cmp(&items[b].path))
        });
        for i in directories {
            let result = root.apply(&items[i].native, &records[i], &mut report);
            out.issues(&report, &mut seen);
            if result.is_err() {
                return failure(
                    out,
                    b"Error: cannot restore directory metadata for ",
                    &items[i].path,
                );
            }
        }
        out.progress("Verifying metadata", 0, written, None, 2);
        let mut verified = 0;
        for (i, item) in items.iter().enumerate() {
            if !item.written {
                continue;
            }
            if root.verify(&item.native, &records[i], &mut report).is_err() {
                report.issue(
                    &item.path,
                    b"verification",
                    IssueKind::Failed,
                    "cannot inspect restored object",
                );
            }
            out.issues(&report, &mut seen);
            verified += 1;
            out.progress("Verifying metadata", verified, written, None, 2);
        }
    }
    let exact = report.is_exact();
    out.message(
        if exact { 1 } else { 0 },
        format!(
            "{} ({:.3} sec) | {matched} selected entries\n",
            if exact {
                "Completed successfully"
            } else {
                "Contents extracted; metadata restoration incomplete"
            },
            out.elapsed()
        ),
    );
    if !exact {
        out.message(
            0,
            format!(
                "Metadata: {} unsupported, {} failed, {} different after restoration\n",
                report.unsupported, report.failed, report.different
            ),
        );
    }
    Ok(if exact {
        CommandOutcome::Success
    } else {
        CommandOutcome::MetadataIncomplete
    })
}
