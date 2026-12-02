//! Readable command syntax, normalized into the existing operation settings.
use super::{
    AppError, names,
    options::{
        Command, HelpTopic, Invocation, Options, Overwrite, SelectionInput, environment_tokens,
    },
};
use crate::archive::PathMode;
use std::ffi::OsString;
use uharc_core::options::CompressionMode;

pub(super) fn recognizes(arguments: &[OsString]) -> bool {
    arguments.get(1).is_some_and(|arg| {
        matches!(
            arg.to_str(),
            Some("create" | "extract" | "list" | "verify" | "self-test" | "--version")
        ) || arg == "help" && arguments.len() > 2
    })
}
fn invalid(message: impl Into<String>) -> AppError {
    AppError::InvalidArgument(message.into())
}
fn topic(name: &str) -> Result<HelpTopic, AppError> {
    match name {
        "create" => Ok(HelpTopic::Create),
        "extract" => Ok(HelpTopic::Extract),
        "list" => Ok(HelpTopic::List),
        "verify" => Ok(HelpTopic::Verify),
        "legacy" => Ok(HelpTopic::Legacy),
        "self-test" => Ok(HelpTopic::Selftest),
        _ => Err(invalid("unknown help topic")),
    }
}
fn value(
    arguments: &[OsString],
    index: &mut usize,
    inline: Option<&[u8]>,
) -> Result<OsString, AppError> {
    let result = if let Some(value) = inline {
        names::os(value)?
    } else {
        *index += 1;
        let next = arguments
            .get(*index)
            .ok_or_else(|| invalid("option requires a value"))?;
        if names::bytes(next)?.starts_with(b"--") {
            return Err(invalid(
                "option requires a value; use --option=value for a value starting with --",
            ));
        }
        next.clone()
    };
    if result.is_empty() {
        return Err(invalid("option value must not be empty"));
    }
    Ok(result)
}
fn scope(allowed: bool, name: &[u8]) -> Result<(), AppError> {
    if allowed {
        Ok(())
    } else {
        Err(invalid(format!(
            "{} does not apply to this command",
            String::from_utf8_lossy(name)
        )))
    }
}
pub(super) fn parse(
    arguments: Vec<OsString>,
    environment: Option<OsString>,
) -> Result<Invocation, AppError> {
    let verb = arguments[1].to_str().ok_or(AppError::InvalidName)?;
    let mut command = match verb {
        "create" => Command::Add,
        "extract" => Command::Extract,
        "list" => Command::List,
        "verify" => Command::Test,
        "self-test" => Command::Selftest,
        "--version" => Command::Version,
        "help" => {
            if arguments.len() != 3 {
                return Err(invalid("use: uharc help COMMAND"));
            }
            Command::HelpFor(topic(arguments[2].to_str().ok_or(AppError::InvalidName)?)?)
        }
        _ => return Err(invalid("unknown command")),
    };
    if arguments.get(2).is_some_and(|a| a == "--help") {
        command = Command::HelpFor(topic(verb)?);
    }
    let mut options = Options::default();
    if matches!(
        command,
        Command::HelpFor(_) | Command::Version | Command::Selftest
    ) {
        if !matches!(command, Command::HelpFor(_)) && arguments.len() != 2 {
            return Err(invalid("this command takes no arguments"));
        }
        return Ok(Invocation {
            command,
            options,
            archive: None,
            operands: Vec::new(),
            arguments,
            environment,
            modern_selection: Some(Vec::new()),
        });
    }
    if let Some(env) = environment.as_ref() {
        for arg in environment_tokens(env)? {
            if matches!(names::bytes(&arg)?.first(), Some(b'-' | b'/')) {
                options.switch(&arg)?;
            }
        }
    }
    let mut archive = None;
    let mut operands = Vec::new();
    let mut selection = Vec::new();
    let mut stop = false;
    let mut level = None;
    let mut i = 2;
    while i < arguments.len() {
        let bytes = names::bytes(&arguments[i])?;
        if !stop && bytes == b"--" {
            stop = true;
            i += 1;
            continue;
        }
        if !stop && bytes.starts_with(b"-") {
            let split = bytes.iter().position(|&b| b == b'=');
            let (flag, inline) =
                split.map_or((bytes, None), |at| (&bytes[..at], Some(&bytes[at + 1..])));
            let creates = command.creates();
            let extracts = matches!(command, Command::Extract | Command::ExtractFlat);
            if matches!(
                flag,
                b"--recursive"
                    | b"--remove-sources"
                    | b"--flatten"
                    | b"--quiet"
                    | b"--verbose"
                    | b"--yes"
                    | b"--names-only"
                    | b"--help"
            ) && inline.is_some()
            {
                return Err(invalid("this flag does not take a value"));
            }
            match flag {
                b"--help" => {
                    command = Command::HelpFor(topic(verb)?);
                    archive = None;
                    break;
                }
                b"--method" => {
                    scope(creates, flag)?;
                    let v = value(&arguments, &mut i, inline)?;
                    options.encoder.mode = match names::bytes(&v)? {
                        b"store" => CompressionMode::Store,
                        b"rle" => CompressionMode::Rle,
                        b"lz78" => CompressionMode::Lz78,
                        b"lzp" => CompressionMode::Lzp,
                        b"ppm" => CompressionMode::Ppm,
                        b"alz" => match options.encoder.mode {
                            v @ (CompressionMode::Alz1
                            | CompressionMode::Alz2
                            | CompressionMode::Alz3) => v,
                            _ => CompressionMode::Alz2,
                        },
                        _ => {
                            return Err(invalid(
                                "method must be store, rle, lz78, lzp, ppm or alz",
                            ));
                        }
                    };
                }
                b"--level" => {
                    scope(creates, flag)?;
                    let v = value(&arguments, &mut i, inline)?;
                    level = Some(match names::bytes(&v)? {
                        b"fast" => CompressionMode::Alz1,
                        b"normal" => CompressionMode::Alz2,
                        b"best" => CompressionMode::Alz3,
                        _ => return Err(invalid("ALZ level must be fast, normal or best")),
                    });
                }
                b"--recursive" => {
                    scope(creates, flag)?;
                    options.recurse = true;
                }
                b"--remove-sources" => {
                    scope(creates, flag)?;
                    command = Command::Move;
                }
                b"--flatten" => {
                    scope(extracts, flag)?;
                    command = Command::ExtractFlat;
                }
                b"--directory" => {
                    scope(extracts, flag)?;
                    options.target = names::bytes(&value(&arguments, &mut i, inline)?)?.to_vec();
                }
                b"--overwrite" => {
                    scope(creates || extracts, flag)?;
                    let v = value(&arguments, &mut i, inline)?;
                    options.overwrite = match names::bytes(&v)? {
                        b"ask" => Overwrite::Prompt,
                        b"always" => Overwrite::Always,
                        b"never" => Overwrite::Never,
                        _ => return Err(invalid("overwrite must be ask, always or never")),
                    };
                }
                b"--metadata" => {
                    let v = value(&arguments, &mut i, inline)?;
                    options.metadata = match names::bytes(&v)? {
                        b"on" => true,
                        b"off" => false,
                        _ => return Err(invalid("metadata must be on or off")),
                    };
                }
                b"--quiet" => options.display = 0,
                b"--verbose" => options.display = 2,
                b"--yes" => options.assume_yes = true,
                b"--log" => {
                    options.log = names::bytes(&value(&arguments, &mut i, inline)?)?.to_vec()
                }
                b"--names-only" => {
                    scope(command == Command::List, flag)?;
                    options.bare_list = true;
                }
                b"--exclude" => {
                    scope(command != Command::Test, flag)?;
                    let v = value(&arguments, &mut i, inline)?;
                    selection.push(SelectionInput::Exclude(v));
                }
                b"--files-from" => {
                    scope(command != Command::Test, flag)?;
                    let v = value(&arguments, &mut i, inline)?;
                    selection.push(SelectionInput::ListFile(v));
                }
                _ => return Err(AppError::InvalidSwitch(bytes.to_vec())),
            }
        } else if archive.is_none() {
            archive = Some(arguments[i].clone());
        } else {
            if command == Command::Test {
                return Err(invalid(
                    "verify checks the entire archive and takes no file selection",
                ));
            }
            operands.push(arguments[i].clone());
            selection.push(SelectionInput::Pattern(arguments[i].clone()));
        }
        i += 1;
    }
    if !matches!(command, Command::HelpFor(_)) {
        if archive.is_none() {
            return Err(AppError::MissingArchive);
        }
        if let Some(level) = level {
            if !matches!(
                options.encoder.mode,
                CompressionMode::Alz1 | CompressionMode::Alz2 | CompressionMode::Alz3
            ) {
                return Err(invalid("--level only applies to --method alz"));
            }
            options.encoder.mode = level;
        }
        if options.recurse && options.paths == PathMode::Canonical {
            options.paths = PathMode::Relative;
        }
    }
    Ok(Invocation {
        command,
        options,
        archive,
        operands,
        arguments,
        environment,
        modern_selection: Some(selection),
    })
}

pub(super) fn help(topic: Option<HelpTopic>) -> String {
    let title = format!("Open UHARC {}\n", env!("CARGO_PKG_VERSION"));
    let common = "\nCommon options:\n  --quiet / --verbose          Control displayed detail\n  --metadata on|off            Preserve extended metadata (default: on)\n  --log FILE                   Append output to a log\n  --yes                        Answer yes to prompts\n  --                           End options; subsequent tokens are operands\n\nMetadata off retains legacy DOS timestamp/attribute behavior. Values accept\n--option=value or --option value. Existing defaults and exit statuses are unchanged.\nLegacy a/m/x/e/l/t commands retain their original switches; see help legacy.\n";
    let text = match topic {
        None => {
            "Usage: uharc COMMAND [OPTIONS] ARCHIVE [FILES/PATTERNS...]\n\nCommands:\n  create     Create a new archive from files\n  extract    Extract an archive, retaining directories\n  list       List archive contents\n  verify     Decode and validate archive integrity without extracting\n\nDiagnostics: self-test, --version\nHelp: uharc help COMMAND or uharc COMMAND --help\nLegacy syntax: uharc help legacy (a/m/x/e/l/t remain supported)\n\nExamples:\n  uharc create backup.uha photos --recursive --method alz --level best\n  uharc extract backup.uha --directory restored\n  uharc list backup.uha\n  uharc verify backup.uha\n"
        }
        Some(HelpTopic::Create) => {
            "Usage: uharc create [OPTIONS] ARCHIVE [FILES...]\n\n  --method store|rle|lz78|lzp|ppm|alz  Compression method (default: alz)\n  --level fast|normal|best             ALZ level only (default: normal)\n  --recursive                         Include subdirectories\n  --remove-sources                    Remove selected sources after archiving;\n                                      requires a positive source selection\n  --overwrite ask|always|never         Existing archive policy (default: ask)\n\nCreates a new archive; it does not append to or update an existing archive.\nExample: uharc create backup.uha photos --recursive --method alz --level best\n"
        }
        Some(HelpTopic::Extract) => {
            "Usage: uharc extract [OPTIONS] ARCHIVE [PATTERNS...]\n\n  --directory PATH                    Destination directory (default: .)\n  --flatten                           Extract without directory structure\n  --overwrite ask|always|never         Existing file policy (default: ask)\n\nExample: uharc extract backup.uha --directory restored\n"
        }
        Some(HelpTopic::List) => {
            "Usage: uharc list [OPTIONS] ARCHIVE [PATTERNS...]\n\n  --names-only                        Print selected member names\n\nExample: uharc list backup.uha --names-only\n"
        }
        Some(HelpTopic::Verify) => {
            "Usage: uharc verify [OPTIONS] ARCHIVE\n\nValidate the entire archive and all checksums without extracting files.\nFile-selection options apply to create, extract and list only.\nThis is archive verification; self-test exercises built-in diagnostic cases.\nExample: uharc verify backup.uha\n"
        }
        Some(HelpTopic::Selftest) => {
            "Usage: uharc self-test\n\nRun built-in diagnostics. Use verify ARCHIVE to check an archive.\n"
        }
        Some(HelpTopic::Legacy) => unreachable!("legacy help uses the unchanged help resource"),
    };
    if matches!(
        topic,
        Some(HelpTopic::Create | HelpTopic::Extract | HelpTopic::List | HelpTopic::Verify)
    ) {
        let selection = if topic == Some(HelpTopic::Verify) {
            ""
        } else {
            "\nSelection options:\n  --exclude PATTERN            Exclude matching paths\n  --files-from FILE            Read paths/patterns from a list (quote spaces)\n"
        };
        title + text + selection + common
    } else {
        title + text
    }
}
