//! Process-level contracts; each child gets an isolated environment and directory.
use std::{
    fs,
    io::Write,
    path::PathBuf,
    process::{Command, Stdio},
    sync::atomic::{AtomicU64, Ordering},
};
static NEXT: AtomicU64 = AtomicU64::new(0);
struct Scratch(PathBuf);
impl Scratch {
    fn new() -> Self {
        let path = std::env::temp_dir().join(format!(
            "uharc-process-{}-{}",
            std::process::id(),
            NEXT.fetch_add(1, Ordering::Relaxed)
        ));
        fs::create_dir(&path).unwrap();
        Self(path)
    }
}
impl Drop for Scratch {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}
fn command() -> Command {
    let mut command = Command::new(env!("CARGO_BIN_EXE_uharc"));
    for (key, _) in std::env::vars_os() {
        if key.to_string_lossy().starts_with("UHARC_") || key.to_string_lossy().starts_with("UHA_")
        {
            command.env_remove(key);
        }
    }
    command.stdin(Stdio::null());
    command
}
#[test]
fn help_errors_selftest_and_redirection() {
    for arg in ["--help", "help", "--selftest", "--test"] {
        let output = command()
            .arg(arg)
            .env("UHARC_OPT", "-invalid")
            .output()
            .unwrap();
        assert!(output.status.success(), "{arg}: {:?}", output);
        assert!(!output.stdout.is_empty());
        assert!(output.stderr.is_empty());
    }
    for args in [
        vec!["badcmd"],
        vec!["a"],
        vec!["t", "-bad", "missing"],
        vec!["v", "missing"],
    ] {
        assert_eq!(
            command().args(args).output().unwrap().status.code(),
            Some(255)
        );
    }
    let scratch = Scratch::new();
    let output = command()
        .args(["t", "missing.uha"])
        .current_dir(&scratch.0)
        .output()
        .unwrap();
    assert_eq!(output.status.code(), Some(1));
    assert!(String::from_utf8_lossy(&output.stdout).contains("cannot open archive"));
    let file = fs::File::create(scratch.0.join("help.txt")).unwrap();
    assert!(
        command()
            .arg("--help")
            .stdout(file)
            .status()
            .unwrap()
            .success()
    );
    assert!(
        fs::read(scratch.0.join("help.txt"))
            .unwrap()
            .starts_with(concat!("Open UHARC ", env!("CARGO_PKG_VERSION")).as_bytes())
    );
    let legacy = command().args(["help", "legacy"]).output().unwrap();
    assert!(legacy.status.success());
    assert!(legacy.stdout.starts_with(b"\nUHARC 0.6b"));
}
#[test]
fn pipe_input_password_logging_and_pause() {
    let scratch = Scratch::new();
    fs::write(scratch.0.join("source.txt"), b"owned command state").unwrap();
    let mut child = command()
        .args([
            "a",
            "-m0",
            "--metadata=off",
            "-pw",
            "-d0",
            "-lgactivity.log",
            "archive",
            "source.txt",
        ])
        .current_dir(&scratch.0)
        .stdin(Stdio::piped())
        .stdout(Stdio::piped())
        .stderr(Stdio::piped())
        .spawn()
        .unwrap();
    child
        .stdin
        .take()
        .unwrap()
        .write_all(b"secret\nsecret\n")
        .unwrap();
    let output = child.wait_with_output().unwrap();
    assert!(output.status.success(), "{:?}", output);
    assert!(scratch.0.join("archive.uha").exists());
    assert!(
        command()
            .args(["t", "-pwsecret", "archive"])
            .current_dir(&scratch.0)
            .output()
            .unwrap()
            .status
            .success()
    );
    assert!(
        !command()
            .args(["t", "-pwwrong", "archive"])
            .current_dir(&scratch.0)
            .output()
            .unwrap()
            .status
            .success()
    );
    let log = fs::read_to_string(scratch.0.join("activity.log")).unwrap();
    assert!(log.contains("Commandline:"));
    assert!(log.contains("Completed successfully"));
    // EOF at the pause must return without hanging or changing the command's code.
    let output = command()
        .args(["t", "-px", "-pwsecret", "archive"])
        .current_dir(&scratch.0)
        .output()
        .unwrap();
    assert!(output.status.success(), "{:?}", output);
    assert!(String::from_utf8_lossy(&output.stdout).contains("Press any key"));
}
#[cfg(unix)]
#[test]
fn inherited_default_and_ignored_sigpipe() {
    use std::os::{
        fd::OwnedFd,
        unix::{
            net::UnixStream,
            process::{CommandExt, ExitStatusExt},
        },
    };
    unsafe extern "C" {
        fn signal(number: i32, handler: usize) -> usize;
    }
    for ignored in [false, true] {
        let (reader, writer) = UnixStream::pair().unwrap();
        drop(reader);
        let mut cmd = command();
        cmd.arg("--help")
            .stdout(Stdio::from(OwnedFd::from(writer)))
            .stderr(Stdio::piped());
        // Only the async-signal-safe signal syscall runs between fork and exec.
        unsafe {
            cmd.pre_exec(move || {
                signal(13, usize::from(ignored));
                Ok(())
            });
        }
        let output = cmd.output().unwrap();
        if ignored {
            assert!(output.status.success(), "{:?}", output);
        } else {
            assert_eq!(output.status.signal(), Some(13));
        }
    }
}
#[cfg(unix)]
#[test]
fn invalid_utf8_argument_is_reported_losslessly() {
    use std::os::unix::ffi::OsStringExt;
    let raw = b"invalid-\xff-command";
    let output = command()
        .arg(std::ffi::OsString::from_vec(raw.to_vec()))
        .output()
        .unwrap();
    assert_eq!(output.status.code(), Some(255));
    assert!(output.stdout.windows(raw.len()).any(|w| w == raw));
    assert!(!output.stdout.windows(3).any(|w| w == [0xef, 0xbf, 0xbd]));
}
