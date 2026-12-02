//! Typed settings preserving legacy switch precedence and environment tokenization.
use super::{AppError, names};
use crate::archive::PathMode;
use std::ffi::{OsStr, OsString};
use uharc_core::options::{CompressionMode, DictionarySetting, DictionarySize, EncoderOptions};
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Command {
    HelpFor(HelpTopic),
    Version,
    Help,
    Selftest,
    Add,
    Move,
    Extract,
    ExtractFlat,
    List,
    Test,
    Unsupported(u8),
}
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum HelpTopic {
    Create,
    Extract,
    List,
    Verify,
    Legacy,
    Selftest,
}
impl Command {
    pub fn creates(self) -> bool {
        matches!(self, Self::Add | Self::Move)
    }
}
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Overwrite {
    Prompt,
    Always,
    Never,
}
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Password {
    None,
    Inline(Vec<u8>),
    Prompt,
}
#[derive(Debug, Clone)]
pub struct Options {
    pub encoder: EncoderOptions,
    pub display: u8,
    pub overwrite: Overwrite,
    pub assume_yes: bool,
    pub paths: PathMode,
    pub encrypt_headers: bool,
    pub password: Password,
    pub recurse: bool,
    pub empty_directories: Option<bool>,
    pub clear_archive_attribute: bool,
    pub attribute_exclusions: Vec<u8>,
    pub bits_per_byte: bool,
    pub buffer_kib: u32,
    pub pause_exit: bool,
    pub sfx: Option<Vec<u8>>,
    pub target: Vec<u8>,
    pub log: Vec<u8>,
    pub list_prefix: Option<u8>,
    pub exclude_prefix: Option<u8>,
    pub unix_paths: bool,
    pub bare_list: bool,
    pub idle: bool,
    pub virtual_memory: bool,
    pub metadata: bool,
}
impl Default for Options {
    fn default() -> Self {
        Self {
            encoder: EncoderOptions::default(),
            display: 1,
            overwrite: Overwrite::Prompt,
            assume_yes: false,
            paths: PathMode::Canonical,
            encrypt_headers: true,
            password: Password::None,
            recurse: false,
            empty_directories: None,
            clear_archive_attribute: false,
            attribute_exclusions: Vec::new(),
            bits_per_byte: false,
            buffer_kib: 1024,
            pause_exit: false,
            sfx: None,
            target: b".".to_vec(),
            log: Vec::new(),
            list_prefix: Some(b'@'),
            exclude_prefix: Some(b'!'),
            unix_paths: false,
            bare_list: false,
            idle: false,
            virtual_memory: false,
            metadata: true,
        }
    }
}
#[derive(Debug, Clone)]
pub enum SelectionInput {
    Pattern(OsString),
    Exclude(OsString),
    ListFile(OsString),
}
#[derive(Debug, Clone)]
pub struct Invocation {
    pub modern_selection: Option<Vec<SelectionInput>>,
    pub command: Command,
    pub options: Options,
    pub archive: Option<OsString>,
    pub operands: Vec<OsString>,
    pub arguments: Vec<OsString>,
    pub environment: Option<OsString>,
}
impl Invocation {
    pub(super) fn has_selection(&self) -> bool {
        self.modern_selection
            .as_ref()
            .map_or(!self.operands.is_empty(), |selection| !selection.is_empty())
    }
}
fn truncated(value: &[u8], max: usize) -> Vec<u8> {
    value[..value.len().min(max)].to_vec()
}
fn decimal_prefix(value: &[u8]) -> u32 {
    value
        .iter()
        .take_while(|b| b.is_ascii_digit())
        .fold(0u32, |v, b| {
            v.saturating_mul(10).saturating_add(u32::from(b - b'0'))
        })
}
fn dictionary(value: &[u8]) -> Option<DictionarySetting> {
    match value {
        b"" | b"+" => Some(DictionarySetting::Default),
        b"-" => Some(DictionarySetting::Disabled),
        _ => {
            let kib = if value.len() == 1 && value[0].is_ascii_alphabetic() {
                let letter = value[0].to_ascii_lowercase();
                if !(b'a'..=b'p').contains(&letter) {
                    return None;
                }
                1 << (letter - b'a')
            } else {
                if value.is_empty() || !value.iter().all(u8::is_ascii_digit) {
                    return None;
                }
                decimal_prefix(value)
            };
            DictionarySize::from_kib(kib)
                .ok()
                .map(DictionarySetting::Limit)
        }
    }
}
impl Options {
    /// Returns true for `--`; the caller controls whether subsequent tokens are switches.
    pub fn switch(&mut self, argument: &OsStr) -> Result<bool, AppError> {
        let argument = names::bytes(argument)?;
        let invalid = || AppError::InvalidSwitch(argument.to_vec());
        let sw = argument.get(1..).ok_or_else(invalid)?;
        use CompressionMode::*;
        match sw {
            b"-" => return Ok(true),
            b"-metadata=on" => self.metadata = true,
            b"-metadata=off" | b"-legacy" => self.metadata = false,
            b"m0" => self.encoder.mode = Store,
            b"m1" => self.encoder.mode = Alz1,
            b"m2" => self.encoder.mode = Alz2,
            b"m3" => self.encoder.mode = Alz3,
            b"mx" => self.encoder.mode = Ppm,
            b"mz" => self.encoder.mode = Lzp,
            b"mm-" => self.encoder.multimedia = false,
            b"mm+" | b"mm" => self.encoder.multimedia = true,
            b"ph+" | b"ph" => self.encrypt_headers = true,
            b"ph-" => self.encrypt_headers = false,
            b"p-" => self.paths = PathMode::Strip,
            b"pr" => self.paths = PathMode::Relative,
            b"pf" => self.paths = PathMode::Full,
            b"pe" => self.paths = PathMode::Explicit,
            b"op" => self.overwrite = Overwrite::Prompt,
            b"o+" | b"o" => self.overwrite = Overwrite::Always,
            b"o-" => self.overwrite = Overwrite::Never,
            b"y+" | b"y" | b"yes" => self.assume_yes = true,
            b"y-" => self.assume_yes = false,
            b"ac+" | b"ac" => self.clear_archive_attribute = true,
            b"ac-" => self.clear_archive_attribute = false,
            b"bpb+" | b"bpb" => self.bits_per_byte = true,
            b"bpb-" => self.bits_per_byte = false,
            b"d0" => self.display = 0,
            b"d1" => self.display = 1,
            b"d2" => self.display = 2,
            b"ed+" | b"ed" => self.empty_directories = Some(true),
            b"ed-" => self.empty_directories = Some(false),
            b"idle" => self.idle = true,
            b"px" => self.pause_exit = true,
            b"r+" | b"r" => self.recurse = true,
            b"r-" => self.recurse = false,
            b"vm+" | b"vm" => self.virtual_memory = true,
            b"vm-" => self.virtual_memory = false,
            b"u" | b"-unix" => self.unix_paths = true,
            b"1" | b"-bare" => self.bare_list = true,
            _ => {
                if sw.eq_ignore_ascii_case(b"mr") {
                    self.encoder.mode = Rle;
                } else if sw.eq_ignore_ascii_case(b"mw") {
                    self.encoder.mode = Lz78;
                } else if let Some(value) = sw.strip_prefix(b"md") {
                    self.encoder.dictionary = dictionary(value).ok_or_else(invalid)?;
                } else if let Some(value) = sw.strip_prefix(b"pw") {
                    self.password = if value.is_empty() {
                        Password::Prompt
                    } else {
                        Password::Inline(truncated(value, 255))
                    };
                } else if let Some(value) = sw.strip_prefix(b"t") {
                    self.target = truncated(value, 1023);
                } else if let Some(value) = sw.strip_prefix(b"ae") {
                    self.attribute_exclusions = truncated(value, 63);
                } else if let Some(value) = sw
                    .strip_prefix(b"b")
                    .filter(|v| v.first().is_some_and(u8::is_ascii_digit))
                {
                    self.buffer_kib = decimal_prefix(value).max(50);
                } else if let Some(value) = sw.strip_prefix(b"lg") {
                    self.log = truncated(value, 1023);
                } else if let Some(value) = sw.strip_prefix(b"sfx") {
                    self.sfx = Some(truncated(value, 1023));
                } else if let Some(value) = sw.strip_prefix(b"@") {
                    self.list_prefix = value.first().copied();
                } else if let Some(value) = sw.strip_prefix(b"!") {
                    self.exclude_prefix = value.first().copied();
                } else {
                    return Err(invalid());
                }
            }
        }
        Ok(false)
    }
    pub fn retain_empty_directories(&self) -> bool {
        self.empty_directories.unwrap_or(self.metadata)
    }
}
/// Preserve quote handling and the historical 1023-byte token chunks.
pub fn environment_tokens(value: &OsStr) -> Result<Vec<OsString>, AppError> {
    let value = names::bytes(value)?;
    let mut i = 0;
    let mut tokens = Vec::new();
    while i < value.len() {
        while i < value.len() && value[i].is_ascii_whitespace() {
            i += 1;
        }
        if i == value.len() {
            break;
        }
        let quoted = value[i] == b'"';
        if quoted {
            i += 1;
        }
        let start = i;
        while i < value.len()
            && i - start < 1023
            && if quoted {
                value[i] != b'"'
            } else {
                !value[i].is_ascii_whitespace()
            }
        {
            i += 1;
        }
        let end = i;
        if quoted && value.get(i) == Some(&b'"') {
            i += 1;
        }
        if start != end {
            tokens.push(names::os(&value[start..end])?);
        }
    }
    Ok(tokens)
}
pub fn parse(
    args: impl IntoIterator<Item = OsString>,
    environment: Option<OsString>,
) -> Result<Invocation, AppError> {
    let arguments: Vec<_> = args.into_iter().collect();
    if super::modern::recognizes(&arguments) {
        return super::modern::parse(arguments, environment);
    }
    let mut options = Options::default();
    let mut command = Command::Help;
    if let Some(first) = arguments.get(1) {
        let first = names::bytes(first)?;
        command = match first {
            b"-h" | b"--help" | b"-?" | b"/?" | b"help" => Command::Help,
            b"--selftest" | b"--test" => Command::Selftest,
            _ => {
                if let Some(env) = environment.as_ref() {
                    for arg in environment_tokens(env)? {
                        if matches!(names::bytes(&arg)?.first(), Some(b'-' | b'/')) {
                            options.switch(&arg)?;
                        }
                    }
                }
                if first == b"-1" || first == b"--bare" {
                    options.bare_list = true;
                    Command::List
                } else if first.len() == 1 {
                    match first[0].to_ascii_lowercase() {
                        b'a' => Command::Add,
                        b'm' => Command::Move,
                        b'x' => Command::Extract,
                        b'e' => Command::ExtractFlat,
                        b'l' => Command::List,
                        b't' => Command::Test,
                        b'v' | b'h' => Command::Unsupported(first[0].to_ascii_lowercase()),
                        _ => return Err(AppError::InvalidCommand(first.to_vec())),
                    }
                } else {
                    return Err(AppError::InvalidCommand(first.to_vec()));
                }
            }
        };
    }
    let mut archive = None;
    let mut operands = Vec::new();
    if !matches!(command, Command::Help | Command::Selftest) {
        let mut stop = false;
        let mut args = arguments.iter().skip(2);
        while let Some(arg) = args.next() {
            let bytes = names::bytes(arg)?;
            let switch = !stop
                && (bytes.starts_with(b"-")
                    || bytes.starts_with(b"/") && !bytes[1..].contains(&b'/'));
            if switch {
                if matches!(bytes, b"-t" | b"/t" | b"-lg" | b"/lg")
                    && let Some(next) = args.next()
                {
                    let value = truncated(names::bytes(next)?, 1023);
                    if bytes[1] == b't' {
                        options.target = value;
                    } else {
                        options.log = value;
                    }
                    continue;
                }
                stop = options.switch(arg)?;
            } else if archive.is_none() {
                archive = Some(arg.clone());
            } else {
                operands.push(arg.clone());
            }
        }
        if archive.is_none() {
            return Err(AppError::MissingArchive);
        }
        if options.recurse && options.paths == PathMode::Canonical {
            options.paths = PathMode::Relative;
        }
    }
    Ok(Invocation {
        modern_selection: None,
        command,
        options,
        archive,
        operands,
        arguments,
        environment,
    })
}
