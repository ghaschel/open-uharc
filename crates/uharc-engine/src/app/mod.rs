//! Owned command-line parsing and dispatch.
#![forbid(unsafe_code)]
#![warn(clippy::all)]
mod modern;
mod names;
pub mod options;
use std::{fmt, io};
#[derive(Debug)]
pub enum AppError {
    InvalidArgument(String),
    InvalidCommand(Vec<u8>),
    InvalidSwitch(Vec<u8>),
    MissingArchive,
    InvalidName,
    Io(io::Error),
}
impl fmt::Display for AppError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::InvalidArgument(message) => f.write_str(message),
            Self::InvalidCommand(v) => {
                write!(f, "invalid command {:?}", String::from_utf8_lossy(v))
            }
            Self::InvalidSwitch(v) => write!(f, "invalid switch {:?}", String::from_utf8_lossy(v)),
            Self::MissingArchive => f.write_str("no archive specified"),
            Self::InvalidName => f.write_str("name cannot be represented on this platform"),
            Self::Io(e) => e.fmt(f),
        }
    }
}
impl std::error::Error for AppError {}
impl From<io::Error> for AppError {
    fn from(e: io::Error) -> Self {
        Self::Io(e)
    }
}
mod console;
mod output;
pub mod selection;
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CommandOutcome {
    Success,
    Failed,
    MetadataIncomplete,
    UsageError,
}
impl CommandOutcome {
    pub fn exit_code(self) -> u8 {
        match self {
            Self::Success => 0,
            Self::Failed => 1,
            Self::MetadataIncomplete => 2,
            Self::UsageError => 255,
        }
    }
}
impl AppError {
    pub fn exit_code(&self) -> u8 {
        match self {
            Self::InvalidArgument(_)
            | Self::InvalidCommand(_)
            | Self::InvalidSwitch(_)
            | Self::MissingArchive
            | Self::InvalidName => 255,
            Self::Io(_) => 1,
        }
    }
}
mod create;
mod extensions;
mod read;
mod restore;
mod selftest;

/// Run one owned invocation. Codec, archive, selection and output state is local.
/// Environment lookup and console interaction are confined to this CLI boundary.
pub fn run(args: impl IntoIterator<Item = std::ffi::OsString>) -> Result<CommandOutcome, AppError> {
    use options::{Command, Password};
    use std::path::PathBuf;
    let mut inv = match options::parse(args, std::env::var_os("UHARC_OPT")) {
        Ok(inv) => inv,
        Err(error) => {
            let mut out = output::Output::new(1);
            match error {
                AppError::InvalidCommand(value) => {
                    out.banner();
                    out.pieces(
                        0,
                        &[
                            b"ERROR: Invalid command \"",
                            &value,
                            b"\"\n\nProcess aborted.\n",
                        ],
                    );
                }
                AppError::InvalidSwitch(value) => out.pieces(
                    0,
                    &[
                        b"\nERROR: Invalid switch \"",
                        &value,
                        b"\"\n\nProcess aborted.\n",
                    ],
                ),
                AppError::MissingArchive => {
                    out.banner();
                    out.message(0, "ERROR: No archive specified\n\nProcess aborted.\n");
                }
                other => return Err(other),
            }
            return Ok(CommandOutcome::UsageError);
        }
    };
    let mut out = output::Output::new(inv.options.display);
    match inv.command {
        Command::Help => {
            out.raw(modern::help(None).as_bytes());
            return Ok(CommandOutcome::Success);
        }
        Command::HelpFor(topic) => {
            if topic == options::HelpTopic::Legacy {
                out.usage();
            } else {
                out.raw(modern::help(Some(topic)).as_bytes());
            }
            return Ok(CommandOutcome::Success);
        }
        Command::Version => {
            out.raw(format!("Open UHARC {}\n", env!("CARGO_PKG_VERSION")).as_bytes());
            return Ok(CommandOutcome::Success);
        }
        Command::Selftest => return Ok(selftest::run(&mut out)),
        _ => (),
    }
    if !inv.options.log.is_empty() {
        let command = inv
            .arguments
            .iter()
            .map(|a| names::bytes(a))
            .collect::<Result<Vec<_>, _>>()?
            .join(&b' ');
        let environment = inv
            .environment
            .as_ref()
            .map(|v| names::bytes(v))
            .transpose()?
            .unwrap_or_default();
        out.open_log(
            &PathBuf::from(names::os(&inv.options.log)?),
            &command[..command.len().min(2047)],
            environment,
        );
    }
    if inv.options.idle {
        crate::platform::process::idle();
    }
    let raw = inv.archive.as_ref().ok_or(AppError::MissingArchive)?;
    let mut archive = names::bytes(raw)?.to_vec();
    if archive.len() >= 1024 {
        archive.truncate(1023);
    } else if (inv.command.creates() || !std::path::Path::new(raw).exists())
        && !names::basename(&archive).contains(&b'.')
        && archive.len() + 4 < 1024
    {
        archive.extend_from_slice(if inv.options.sfx.is_some() {
            b".exe"
        } else {
            b".uha"
        });
    }
    let archive = PathBuf::from(names::os(&archive)?);
    let result = if inv.options.password == Password::Prompt {
        match console::password(&mut out) {
            Ok(password) => {
                inv.options.password = Password::Inline(password);
                dispatch(&inv, &archive, &mut out)
            }
            Err(_) => Ok(CommandOutcome::UsageError),
        }
    } else {
        dispatch(&inv, &archive, &mut out)
    };
    out.break_line();
    drop(out);
    if inv.options.pause_exit {
        console::pause(&mut output::Output::new(1));
    }
    result
}
fn dispatch(
    inv: &options::Invocation,
    archive: &std::path::Path,
    out: &mut output::Output,
) -> Result<CommandOutcome, AppError> {
    use options::Command;
    match inv.command {
        Command::Add | Command::Move => create::create(inv, archive, out),
        Command::List | Command::Test | Command::Extract | Command::ExtractFlat => {
            read::run(inv, archive, out)
        }
        Command::Unsupported(command) => {
            out.pieces(
                0,
                &[
                    b"ERROR: Invalid command \"",
                    &[command],
                    b"\"\n\nProcess aborted.\n",
                ],
            );
            Ok(CommandOutcome::UsageError)
        }
        Command::Help | Command::HelpFor(_) | Command::Version | Command::Selftest => {
            unreachable!("handled before dispatch")
        }
    }
}
