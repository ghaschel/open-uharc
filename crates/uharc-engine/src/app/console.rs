//! Interactive decisions using owned input and scoped terminal modes.
use super::{AppError, names, options::Overwrite, output::Output};
use crate::platform::{fs, process};
use std::{
    io::{self, BufRead, IsTerminal, Read},
    path::Path,
};
fn line(max: usize) -> io::Result<Vec<u8>> {
    let mut input = io::stdin().lock();
    let mut bytes = Vec::new();
    let count = input
        .by_ref()
        .take(max as u64)
        .read_until(b'\n', &mut bytes)?;
    if count == 0 {
        return Err(io::ErrorKind::UnexpectedEof.into());
    }
    Ok(bytes)
}
pub(super) fn archive_overwrite(
    path: &Path,
    mode: Overwrite,
    yes: bool,
    out: &mut Output,
) -> Result<bool, AppError> {
    if fs::kind(path).is_err() {
        return Ok(true);
    }
    if mode == Overwrite::Never {
        out.message(
            0,
            "\nERROR: Can't create archive file\n\nProcess aborted.\n",
        );
        return Ok(false);
    }
    if mode == Overwrite::Always || yes {
        return Ok(true);
    }
    if std::fs::metadata(path).is_ok_and(|m| m.len() == 0) {
        return Ok(true);
    }
    out.pieces(
        0,
        &[
            b"\nArchive \"",
            names::bytes(path.as_os_str())?,
            b"\" already exists. Overwrite (y/n) ? ",
        ],
    );
    let value = line(63);
    match value {
        Ok(v) if v.first().is_some_and(|b| b.eq_ignore_ascii_case(&b'y')) => Ok(true),
        Ok(_) => {
            out.message(0, "Process aborted.\n");
            Ok(false)
        }
        Err(_) => {
            out.message(0, "\nProcess aborted.\n");
            Ok(false)
        }
    }
}
pub(super) fn file_overwrite(
    path: &[u8],
    exists: bool,
    mode: Overwrite,
    yes: bool,
    always: &mut bool,
    out: &mut Output,
) -> Result<bool, AppError> {
    if !exists || mode == Overwrite::Always || yes || *always {
        return Ok(true);
    }
    if mode == Overwrite::Never || !io::stdin().is_terminal() {
        return Ok(false);
    }
    out.pieces(
        0,
        &[
            b"File \"",
            path,
            b"\" already exists. Overwrite (y/n/a/c) ? ",
        ],
    );
    match line(63)?.first().map(u8::to_ascii_lowercase) {
        Some(b'y') => Ok(true),
        Some(b'a') => {
            *always = true;
            Ok(true)
        }
        Some(b'c') => Err(io::Error::new(io::ErrorKind::Interrupted, "Process aborted").into()),
        _ => Ok(false),
    }
}
pub(super) fn password(out: &mut Output) -> Result<Vec<u8>, AppError> {
    out.raw(b"Enter password: ");
    let first = {
        let _echo = process::EchoGuard::hide();
        line(127)?
    };
    out.raw(b"\nRe-enter password: ");
    let second = {
        let _echo = process::EchoGuard::hide();
        line(127)?
    };
    out.raw(b"\n");
    let trim = |mut v: Vec<u8>| {
        if let Some(n) = v.iter().position(|&b| b == b'\r' || b == b'\n') {
            v.truncate(n);
        }
        v
    };
    let first = trim(first);
    if first != trim(second) {
        out.message(0, "\nERROR: Passwords don't match !\n\nProcess aborted.\n");
        return Err(io::Error::from(io::ErrorKind::InvalidInput).into());
    }
    Ok(first)
}
pub(super) fn pause(out: &mut Output) {
    out.raw(b"Press any key to continue ...\n");
    let _ = process::key();
}
pub(super) fn page(lines: &mut u32, yes: bool, out: &mut Output) -> bool {
    if yes || !io::stdout().is_terminal() {
        return true;
    }
    *lines += 1;
    if *lines < 23 {
        return true;
    }
    *lines = 0;
    out.raw(b"Press RETURN for next line, ESCAPE to cancel, other key for next page ... ");
    process::key().unwrap_or(0) != 27
}
