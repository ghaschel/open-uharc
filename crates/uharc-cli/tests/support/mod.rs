//! Shared executable fixtures. Child I/O is drained while a bounded wait runs.
#![allow(dead_code)] // Integration test binaries each use a different subset.
use std::{
    collections::BTreeMap,
    ffi::OsStr,
    fs,
    io::Read,
    path::{Path, PathBuf},
    process::{Command, Output, Stdio},
    sync::atomic::{AtomicU64, Ordering},
    time::{Duration, Instant},
};
static NEXT: AtomicU64 = AtomicU64::new(0);
pub struct Temp(pub PathBuf);
impl Temp {
    pub fn new() -> Self {
        let path = std::env::temp_dir().join(format!(
            "uha-native-{}-{}",
            std::process::id(),
            NEXT.fetch_add(1, Ordering::Relaxed)
        ));
        fs::create_dir(&path).unwrap();
        Self(path)
    }
    pub fn path(&self, name: impl AsRef<Path>) -> PathBuf {
        self.0.join(name)
    }
    pub fn write(&self, name: impl AsRef<Path>, data: impl AsRef<[u8]>) {
        let path = self.path(name);
        fs::create_dir_all(path.parent().unwrap()).unwrap();
        fs::write(path, data).unwrap();
    }
    pub fn run<S: AsRef<OsStr>>(&self, args: &[S]) -> Output {
        run(&self.0, args)
    }
    pub fn ok<S: AsRef<OsStr>>(&self, args: &[S]) -> Output {
        let out = self.run(args);
        assert!(metadata_success(&out), "{out:?}");
        out
    }
    pub fn fails<S: AsRef<OsStr>>(&self, args: &[S]) -> Output {
        let out = self.run(args);
        assert!(out.status.code().is_some_and(|c| c > 0), "{out:?}");
        out
    }
}
impl Drop for Temp {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}
pub fn root() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("../..")
        .canonicalize()
        .unwrap()
}
pub fn command(directory: &Path) -> Command {
    let mut command = Command::new(env!("CARGO_BIN_EXE_uharc"));
    for (key, _) in std::env::vars_os() {
        if key.as_encoded_bytes().starts_with(b"UHA_")
            || key.as_encoded_bytes().starts_with(b"UHARC_")
        {
            command.env_remove(key);
        }
    }
    command
        .current_dir(directory)
        .env("TZ", "UTC")
        .env("LC_ALL", "C")
        .env("LANG", "C")
        .stdin(Stdio::null());
    command
}
pub fn execute(command: &mut Command) -> Output {
    let mut child = command
        .stdout(Stdio::piped())
        .stderr(Stdio::piped())
        .spawn()
        .unwrap();
    let mut stdout = child.stdout.take().unwrap();
    let mut stderr = child.stderr.take().unwrap();
    let a = std::thread::spawn(move || {
        let mut data = Vec::new();
        stdout.read_to_end(&mut data).unwrap();
        data
    });
    let b = std::thread::spawn(move || {
        let mut data = Vec::new();
        stderr.read_to_end(&mut data).unwrap();
        data
    });
    let start = Instant::now();
    let status = loop {
        if let Some(status) = child.try_wait().unwrap() {
            break status;
        }
        if start.elapsed() > Duration::from_secs(90) {
            let _ = child.kill();
            let _ = child.wait();
            panic!("CLI timed out: {command:?}");
        }
        std::thread::sleep(Duration::from_millis(5));
    };
    Output {
        status,
        stdout: a.join().unwrap(),
        stderr: b.join().unwrap(),
    }
}
pub fn run<S: AsRef<OsStr>>(directory: &Path, args: &[S]) -> Output {
    execute(command(directory).args(args))
}
pub fn metadata_success(output: &Output) -> bool {
    if output.status.success() {
        return true;
    }
    if !cfg!(target_os = "linux") || output.status.code() != Some(2) || !output.stderr.is_empty() {
        return false;
    }
    let text = String::from_utf8_lossy(&output.stdout);
    let warnings: Vec<_> = text
        .lines()
        .filter(|s| s.starts_with("Metadata warning:"))
        .collect();
    !warnings.is_empty()
        && !text.contains("Further metadata warnings suppressed")
        && text.contains("0 failed, 0 different")
        && warnings
            .iter()
            .all(|s| s.contains(": birthtime: creation time cannot be restored"))
}
pub fn files(directory: &Path) -> BTreeMap<PathBuf, Vec<u8>> {
    fn visit(root: &Path, at: &Path, result: &mut BTreeMap<PathBuf, Vec<u8>>) {
        if !at.exists() {
            return;
        }
        for entry in fs::read_dir(at).unwrap() {
            let path = entry.unwrap().path();
            let kind = fs::symlink_metadata(&path).unwrap().file_type();
            if kind.is_dir() {
                visit(root, &path, result);
            } else if kind.is_file() {
                result.insert(
                    path.strip_prefix(root).unwrap().to_owned(),
                    fs::read(path).unwrap(),
                );
            }
        }
    }
    let mut result = BTreeMap::new();
    visit(directory, directory, &mut result);
    result
}
