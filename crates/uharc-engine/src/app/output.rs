//! One invocation's output, log lifetime and progress renderer.
use crate::platform::{fs::MetadataReport, process, time};
use std::{
    fs::{File, OpenOptions},
    io::{self, IsTerminal, Write},
    path::Path,
    time::Instant,
};
use uharc_core::{
    options::CompressionMode,
    progress::{ProgressEvent, ProgressSink, Stage},
};
pub(super) struct Output {
    pub display: u8,
    log: Option<File>,
    started: Option<Instant>,
    phase_started: Instant,
    last_render: Instant,
    stage: String,
    initial: u64,
    last_completed: u64,
    last_total: u64,
    terminal: bool,
    line_visible: bool,
}
impl Output {
    pub fn new(display: u8) -> Self {
        let now = Instant::now();
        Self {
            display,
            log: None,
            started: None,
            phase_started: now,
            last_render: now,
            stage: String::new(),
            initial: 0,
            last_completed: 0,
            last_total: 0,
            terminal: io::stdout().is_terminal(),
            line_visible: false,
        }
    }
    pub fn open_log(&mut self, path: &Path, command: &[u8], environment: &[u8]) {
        if path.as_os_str().eq_ignore_ascii_case("NUL") || path == Path::new("/dev/null") {
            return;
        }
        if let Ok(mut file) = OpenOptions::new().create(true).append(true).open(path) {
            let _ = writeln!(
                file,
                "\n=== UHARC 0.6 LOG =================================== {} ===",
                time::log_time()
            );
            let _ = file.write_all(b"Environment: \"");
            let _ = file.write_all(environment);
            let _ = file.write_all(b"\"\nCommandline: \"");
            let _ = file.write_all(command);
            let _ = file.write_all(b"\"\n\n");
            let _ = file.flush();
            self.log = Some(file);
        }
    }
    fn stdout(bytes: &[u8]) {
        let mut out = io::stdout().lock();
        let _ = out.write_all(bytes);
        let _ = out.flush();
    }
    pub fn raw(&mut self, bytes: &[u8]) {
        self.break_line();
        Self::stdout(bytes);
    }
    pub fn message(&mut self, level: u8, text: impl AsRef<[u8]>) {
        let text = text.as_ref();
        if self.display >= level {
            self.break_line();
            Self::stdout(text);
        }
        if let Some(log) = &mut self.log {
            let _ = log.write_all(text);
        }
    }
    pub fn pieces(&mut self, level: u8, parts: &[&[u8]]) {
        let bytes: Vec<_> = parts.iter().flat_map(|p| p.iter().copied()).collect();
        self.message(level, bytes);
    }
    pub fn banner(&mut self) {
        self.message(1,b"\nUHARC 0.6b  -----   high compression multimedia archiver   -----   BETA version\nCopyright (c) 1997-2005 by Uwe Herklotz     All rights reserved     01 Oct 2005\n****  Freeware for non-commercial use  ****  contact: uwe.herklotz@gmx.de  ****\n\n");
    }
    pub fn usage(&mut self) {
        self.banner();
        self.raw(include_bytes!("usage.txt"));
    }
    pub fn begin(&mut self) {
        let now = Instant::now();
        self.started = Some(now);
        self.phase_started = now;
        self.last_render = now;
        self.stage.clear();
        self.initial = 0;
        self.last_completed = 0;
        self.last_total = 0;
    }
    pub fn elapsed(&self) -> f64 {
        self.started.map_or(0.0, |t| t.elapsed().as_secs_f64())
    }
    pub fn break_line(&mut self) {
        if self.line_visible {
            Self::stdout(b"\n");
            self.line_visible = false;
        }
    }
    pub fn progress(
        &mut self,
        stage: &str,
        completed: u64,
        total: u64,
        packed: Option<u64>,
        unit: u8,
    ) {
        if self.started.is_none() || self.display == 0 {
            return;
        }
        let now = Instant::now();
        let changed =
            stage != self.stage || completed < self.last_completed || total != self.last_total;
        if changed {
            self.stage = stage.into();
            self.phase_started = now;
            self.initial = completed;
        }
        let finished = total > 0 && completed >= total && self.last_completed < total;
        self.last_completed = completed;
        self.last_total = total;
        if !changed
            && !finished
            && now.duration_since(self.last_render).as_secs_f64()
                < if self.terminal { 0.15 } else { 1.0 }
        {
            return;
        }
        self.last_render = now;
        let duration = |seconds: f64| {
            let whole = seconds.max(0.0) as u64;
            format!("{}:{:02}", whole / 60, whole % 60)
        };
        let phase = now.duration_since(self.phase_started).as_secs_f64();
        let rate = if phase > 0.0 {
            completed.saturating_sub(self.initial) as f64 / phase
        } else {
            0.0
        };
        let eta = if total > completed && rate > 0.0 {
            format!(" | ETA {}", duration((total - completed) as f64 / rate))
        } else {
            String::new()
        };
        let mib = 1048576.0;
        let size = match unit {
            2 => format!("{completed}/{total} entries"),
            1 => format!(
                "{completed}/{total} files | {:.1} MiB",
                packed.unwrap_or(0) as f64 / mib
            ),
            _ if total > 0 => format!(
                "{:5.1}% | {:.1}/{:.1} MiB | {:.2} MiB/s",
                (100.0 * completed as f64 / total as f64).min(100.0),
                completed as f64 / mib,
                total as f64 / mib,
                rate / mib
            ),
            _ => "working".into(),
        };
        let packed = if unit == 0 && total > 0 && self.display >= 2 {
            packed.map_or(String::new(), |v| {
                format!(" | {:.1} MiB packed", v as f64 / mib)
            })
        } else {
            String::new()
        };
        let line = format!(
            "{stage} {size} | {} elapsed{eta}{packed}",
            duration(self.elapsed())
        );
        if self.terminal {
            let mut bytes = line.as_bytes();
            if let Some(width) = process::terminal_width() {
                bytes = &bytes[..bytes.len().min(width - 1)];
            }
            Self::stdout(b"\r");
            Self::stdout(bytes);
            #[cfg(unix)]
            Self::stdout(b"\x1b[K");
            #[cfg(windows)]
            {
                Self::stdout(b"                    \r");
                Self::stdout(bytes);
            }
            self.line_visible = true;
        } else {
            Self::stdout(line.as_bytes());
            Self::stdout(b"\n");
        }
    }
    pub fn issues(&mut self, report: &MetadataReport, seen: &mut usize) {
        for (index, issue) in report.issues.iter().enumerate().skip(*seen) {
            if index >= 20 {
                if index == 20 {
                    self.message(
                        0,
                        "Further metadata warnings suppressed; totals follow below.\n",
                    );
                }
                continue;
            }
            self.pieces(
                0,
                &[
                    b"Metadata warning: ",
                    &issue.path,
                    b": ",
                    &issue.field,
                    b": ",
                    issue.detail.as_bytes(),
                    b"\n",
                ],
            );
        }
        *seen = report.issues.len();
    }
}
impl Drop for Output {
    fn drop(&mut self) {
        self.break_line();
        if let Some(log) = &mut self.log {
            let _=log.write_all(b"===============================================================================\n\n");
            let _ = log.flush();
        }
    }
}
impl ProgressSink for Output {
    fn update(&mut self, event: ProgressEvent) {
        let stage = match event.stage {
            Stage::Storing => "Storing",
            Stage::ReadingFiles => "Reading files",
            Stage::ReadingArchive => "Reading archive",
            Stage::WritingArchive => "Writing archive",
            Stage::WritingMetadata => "Writing metadata",
            Stage::Decompressing => "Decompressing",
            Stage::Compressing(mode) => match mode {
                CompressionMode::Store => "Storing",
                CompressionMode::Rle => "Compressing RLE",
                CompressionMode::Lz78 => "Compressing LZ78",
                CompressionMode::Lzp => "Compressing LZP",
                CompressionMode::Ppm => "Compressing PPM",
                _ => "Compressing ALZ",
            },
            Stage::Analysing { .. } => "Processing",
        };
        self.progress(
            stage,
            event.completed,
            event.total.unwrap_or(0),
            Some(event.packed),
            0,
        );
    }
}
