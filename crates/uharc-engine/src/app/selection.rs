//! Byte-based wildcard selection and ordered, no-follow source enumeration.
use super::{
    AppError, names,
    options::{Invocation, Options, SelectionInput},
};
use crate::{
    archive::PathMode,
    metadata::format::{MAX_PATH, RecordKind},
    platform::fs,
};
use std::{
    collections::HashMap,
    ffi::OsString,
    fs::File,
    io::{self, BufRead, BufReader, Read},
    path::{Path, PathBuf},
};
#[derive(Debug)]
pub(super) struct Source {
    pub disk: PathBuf,
    pub name: Vec<u8>,
    pub directory: u32,
}
#[derive(Debug, Default)]
pub(super) struct Collection {
    pub sources: Vec<Source>,
    pub directories: Vec<Vec<u8>>,
}
pub fn wildcard(pattern: &[u8], text: &[u8]) -> bool {
    let (mut p, mut s, mut restart, mut star) = (0, 0, 0, None);
    while s < text.len() {
        let c = pattern.get(p).copied();
        if c == Some(b'?') && !b"/\\".contains(&text[s]) {
            p += 1;
            s += 1;
        } else if c == Some(b'*') {
            star = Some(p);
            p += 1;
            restart = s;
        } else if c.is_some_and(|c| {
            if c == b'/' || c == b'\\' {
                text[s] == b'/' || text[s] == b'\\'
            } else {
                c.eq_ignore_ascii_case(&text[s])
            }
        }) {
            p += 1;
            s += 1;
        } else if let Some(mark) = star {
            p = mark + 1;
            restart += 1;
            s = restart;
        } else {
            return false;
        }
    }
    while pattern.get(p) == Some(&b'*') {
        p += 1;
    }
    p == pattern.len()
}
pub(super) fn matches(name: &[u8], patterns: &[Vec<u8>], excludes: &[Vec<u8>]) -> bool {
    let base = names::basename(name);
    let hit = |p: &Vec<u8>| !p.is_empty() && (wildcard(p, name) || wildcard(p, base));
    !excludes.iter().any(hit) && (patterns.is_empty() || patterns.iter().any(hit))
}
fn excluded(attributes: u8, mask: &[u8]) -> bool {
    let mut i = 0;
    while i < mask.len() {
        let bit = match mask[i].to_ascii_uppercase() {
            b'A' => 32,
            b'H' => 2,
            b'R' => 1,
            b'S' => 4,
            _ => 0,
        };
        i += 1;
        let negative = mask.get(i) == Some(&b'-');
        if matches!(mask.get(i), Some(b'+' | b'-')) {
            i += 1;
        }
        if bit != 0 && (attributes & bit != 0) != negative {
            return true;
        }
    }
    false
}
pub(super) fn list_file(path: &Path) -> Result<Vec<Vec<u8>>, AppError> {
    let mut file = BufReader::new(File::open(path)?);
    let mut output = Vec::new();
    loop {
        let mut line = Vec::new();
        if file.by_ref().take(4095).read_until(b'\n', &mut line)? == 0 {
            break;
        }
        if let Some(n) = line.iter().position(|&b| b == 0) {
            line.truncate(n);
        }
        let mut i = 0;
        while i < line.len() {
            while i < line.len() && line[i].is_ascii_whitespace() {
                i += 1;
            }
            if i == line.len() {
                break;
            }
            let quoted = line[i] == b'"';
            if quoted {
                i += 1;
            }
            let start = i;
            while i < line.len()
                && if quoted {
                    !b"\"\r\n".contains(&line[i])
                } else {
                    !line[i].is_ascii_whitespace()
                }
            {
                i += 1;
            }
            if i > start {
                output.push(line[start..i].to_vec());
            }
            if quoted && line.get(i) == Some(&b'"') {
                i += 1;
            }
        }
    }
    Ok(output)
}
fn path(value: &[u8]) -> Result<PathBuf, AppError> {
    Ok(names::os(value)?.into())
}
fn invalid() -> AppError {
    io::Error::new(
        io::ErrorKind::InvalidInput,
        "unreadable path, unsupported object, or conflicting archive names",
    )
    .into()
}
fn member_name(disk: &[u8], prefix: Option<&[u8]>, mode: PathMode) -> Result<Vec<u8>, AppError> {
    let mut start = disk;
    let mut name = match mode {
        PathMode::Canonical | PathMode::Strip => names::basename(disk).to_vec(),
        PathMode::Full => {
            while start.starts_with(b"./") || start.starts_with(b".\\") {
                start = &start[2..];
            }
            let full = fs::absolute(&path(start)?)?;
            let mut name = names::bytes(full.as_os_str())?.to_vec();
            if start == b"." && name.ends_with(b"/.") {
                name.truncate(name.len() - 2);
            }
            name
        }
        _ => {
            if mode == PathMode::Explicit
                && let Some(prefix) = prefix.filter(|prefix| !prefix.is_empty())
                && start.starts_with(prefix)
                && (start.len() == prefix.len()
                    || matches!(start.get(prefix.len()), Some(b'/' | b'\\'))
                    || matches!(prefix.last(), Some(b'/' | b'\\')))
            {
                start = &start[prefix.len()..];
                while matches!(start.first(), Some(b'/' | b'\\')) {
                    start = &start[1..];
                }
            }
            while start.starts_with(b"./") || start.starts_with(b".\\") {
                start = &start[2..];
            }
            start.to_vec()
        }
    };
    for c in &mut name {
        if *c == b'\\' {
            *c = b'/';
        }
    }
    Ok(name)
}
struct Scanner<'a> {
    options: &'a Options,
    excludes: Vec<Vec<u8>>,
    result: Collection,
    seen: HashMap<Vec<u8>, PathBuf>,
}
impl Scanner<'_> {
    fn directory(&mut self, directory: &[u8], prefix: Option<&[u8]>) -> Result<u32, AppError> {
        let mut name = if matches!(self.options.paths, PathMode::Canonical | PathMode::Strip) {
            Vec::new()
        } else {
            member_name(directory, prefix, self.options.paths)?
        };
        if name == b"." {
            name.clear();
        }
        if !name.is_empty() && !name.ends_with(b"/") {
            name.push(b'/');
        }
        let index = u32::try_from(self.result.directories.len()).map_err(|_| invalid())?;
        self.result.directories.push(name);
        Ok(index)
    }
    fn add(
        &mut self,
        disk: &[u8],
        kind: RecordKind,
        prefix: Option<&[u8]>,
        directory: u32,
    ) -> Result<(), AppError> {
        if kind == RecordKind::Directory
            && (!self.options.metadata
                || matches!(self.options.paths, PathMode::Canonical | PathMode::Strip))
        {
            return Ok(());
        }
        let name = member_name(disk, prefix, self.options.paths)?;
        if name.is_empty() || name == b"." || name == b"./" {
            return Ok(());
        }
        let disk = path(disk)?;
        if let Some(previous) = self.seen.get(&name) {
            if fs::absolute(previous)? == fs::absolute(&disk)? {
                return Ok(());
            }
            return Err(invalid());
        }
        self.seen.insert(name.clone(), disk.clone());
        self.result.sources.push(Source {
            disk,
            name,
            directory,
        });
        Ok(())
    }
    fn scan(
        &mut self,
        directory: &[u8],
        pattern: Option<&[u8]>,
        prefix: Option<&[u8]>,
        depth: usize,
    ) -> Result<(), AppError> {
        if depth > 512 {
            return Err(invalid());
        }
        let directories_before = self.result.directories.len();
        let index = self.directory(directory, prefix)?;
        let before = self.result.sources.len();
        for base in fs::enumerate(&path(directory)?)? {
            let base = names::bytes(&base)?;
            if directory.len() + base.len() + 2 > MAX_PATH {
                return Err(invalid());
            }
            let mut disk = if directory == b"." {
                Vec::new()
            } else {
                let mut p = directory.to_vec();
                p.push(b'/');
                p
            };
            disk.extend_from_slice(base);
            let disk_path = path(&disk)?;
            let kind = fs::kind(&disk_path).map_err(|_| invalid())?;
            if !matches(&disk, &[], &self.excludes)
                || excluded(
                    fs::dos_attributes(&disk_path),
                    &self.options.attribute_exclusions,
                )
            {
                continue;
            }
            if kind == RecordKind::Directory {
                if self.options.recurse {
                    self.scan(&disk, pattern, prefix, depth + 1)?;
                }
            } else if pattern.is_none_or(|p| p.is_empty() || wildcard(p, base)) {
                self.add(&disk, kind, prefix, index)?;
            }
        }
        if self.options.retain_empty_directories() || self.result.sources.len() != before {
            self.add(directory, RecordKind::Directory, prefix, index)?;
        } else {
            self.result.directories.truncate(directories_before);
        }
        Ok(())
    }
}
pub(super) fn expand_lists(
    arguments: &[OsString],
    options: &Options,
) -> Result<Vec<Vec<u8>>, AppError> {
    let mut inputs = Vec::new();
    for argument in arguments {
        let bytes = names::bytes(argument)?;
        if bytes.len() > 1 && options.list_prefix == bytes.first().copied() {
            inputs.extend(list_file(&path(&bytes[1..])?)?);
        } else {
            inputs.push(bytes.to_vec());
        }
    }
    Ok(inputs)
}
/// Resolve named filters without changing the environment's positional prefixes.
pub(super) fn patterns(inv: &Invocation) -> Result<(Vec<Vec<u8>>, Vec<Vec<u8>>), AppError> {
    let mut positives = Vec::new();
    let mut excludes = Vec::new();
    let mut inputs = Vec::new();
    if let Some(selection) = &inv.modern_selection {
        for input in selection {
            match input {
                SelectionInput::Pattern(value) => {
                    inputs.extend(expand_lists(std::slice::from_ref(value), &inv.options)?)
                }
                SelectionInput::ListFile(value) => {
                    inputs.extend(list_file(&path(names::bytes(value)?)?)?)
                }
                SelectionInput::Exclude(value) => excludes.push(names::bytes(value)?.to_vec()),
            }
        }
    } else {
        inputs = expand_lists(&inv.operands, &inv.options)?;
    }
    for input in inputs {
        if input.len() > 1 && inv.options.exclude_prefix == input.first().copied() {
            excludes.push(input[1..].to_vec());
        } else {
            positives.push(input);
        }
    }
    Ok((positives, excludes))
}
pub(super) fn collect(inv: &Invocation, explicit_sources: bool) -> Result<Collection, AppError> {
    let options = &inv.options;
    let (positives, excludes) = patterns(inv)?;
    if explicit_sources && positives.is_empty() {
        return Err(AppError::InvalidArgument("--remove-sources requires a positive source selection; empty lists or exclusions alone are insufficient".into()));
    }
    let mut scanner = Scanner {
        options,
        excludes,
        result: Collection::default(),
        seen: HashMap::new(),
    };
    if positives.is_empty() {
        scanner.scan(b".", None, None, 0)?;
    }
    for mut item in positives {
        for b in &mut item {
            if *b == b'\\' {
                *b = b'/';
            }
        }
        while item.len() > 1 && item.ends_with(b"/") {
            item.pop();
        }
        let separator = item.iter().rposition(|&c| c == b'/');
        let directory = match separator {
            None => b".".as_slice(),
            Some(0) => b"/",
            Some(n) => &item[..n],
        };
        if item.iter().any(|&c| c == b'*' || c == b'?') {
            let pattern = &item[separator.map_or(0, |n| n + 1)..];
            if fs::kind(&path(directory)?).map_err(|_| invalid())? != RecordKind::Directory {
                return Err(invalid());
            }
            scanner.scan(
                directory,
                Some(pattern),
                (options.paths == PathMode::Explicit).then_some(directory),
                0,
            )?;
        } else {
            let item_path = path(&item)?;
            let kind = fs::kind(&item_path).map_err(|_| invalid())?;
            if !matches(&item, &[], &scanner.excludes)
                || excluded(
                    fs::dos_attributes(&item_path),
                    &options.attribute_exclusions,
                )
            {
                continue;
            }
            if kind == RecordKind::Directory {
                scanner.scan(
                    &item,
                    None,
                    (options.paths == PathMode::Explicit).then_some(item.as_slice()),
                    0,
                )?;
            } else {
                let prefix = (options.paths == PathMode::Explicit).then_some(directory);
                let index = scanner.directory(directory, prefix)?;
                scanner.add(&item, kind, prefix, index)?;
            }
        }
    }
    Ok(scanner.result)
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn wildcards_keep_dots_and_separator_rules() {
        for (p, s, expected) in [
            ("*.*", "README", false),
            ("*", "README", true),
            ("a?b", "a/b", false),
            ("a*b", "a/x/b", true),
            ("A\\*.TXT", "a/b.txt", true),
            ("a?", "ab", true),
            ("a?", "a", false),
            ("*a*b", "axab", true),
        ] {
            assert_eq!(wildcard(p.as_bytes(), s.as_bytes()), expected, "{p}/{s}");
        }
        assert!(matches(b"dir/name.bin", &[b"*.BIN".to_vec()], &[]));
        assert!(!matches(b"dir/name.bin", &[], &[b"NAME.*".to_vec()]));
    }
}
