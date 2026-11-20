use std::{
    ffi::OsStr,
    path::Path,
    process::{Command, Output},
};

fn invoke(directory: &Path, args: &[&OsStr]) -> Output {
    let mut command = Command::new(env!("CARGO_BIN_EXE_uharc"));
    for (key, _) in std::env::vars_os() {
        if key.as_encoded_bytes().starts_with(b"UHA_")
            || key.as_encoded_bytes().starts_with(b"UHARC_")
        {
            command.env_remove(key);
        }
    }
    command.current_dir(directory).args(args).output().unwrap()
}

#[test]
fn help_and_invalid_command_preserve_cli_status() {
    let directory = std::env::temp_dir();
    let help = invoke(&directory, &[OsStr::new("--help")]);
    assert!(help.status.success());
    assert!(String::from_utf8_lossy(&help.stdout).contains("UHARC"));
    let invalid = invoke(&directory, &[OsStr::new("invalid-command")]);
    assert_eq!(invalid.status.code(), Some(255));
}

#[cfg(unix)]
#[test]
fn archive_roundtrip_preserves_unicode_filename_and_data() {
    let directory = std::env::temp_dir().join(format!("uharc-rust-cli-{}", std::process::id()));
    std::fs::create_dir(&directory).unwrap();
    struct Cleanup(std::path::PathBuf);
    impl Drop for Cleanup {
        fn drop(&mut self) {
            let _ = std::fs::remove_dir_all(&self.0);
        }
    }
    let _cleanup = Cleanup(directory.clone());
    let name = OsStr::new("input-🦀.bin");
    let data = vec![0xed; 131071];
    std::fs::write(directory.join(name), &data).unwrap();
    for arguments in [
        vec![
            OsStr::new("a"),
            OsStr::new("--metadata=off"),
            OsStr::new("-mr"),
            OsStr::new("-d0"),
            OsStr::new("test.uha"),
            name,
        ],
        vec![OsStr::new("t"), OsStr::new("-d0"), OsStr::new("test.uha")],
        vec![
            OsStr::new("x"),
            OsStr::new("-d0"),
            OsStr::new("-tout"),
            OsStr::new("test.uha"),
        ],
    ] {
        let output = invoke(&directory, &arguments);
        assert!(output.status.success(), "{arguments:?}: {output:?}");
    }
    assert_eq!(
        std::fs::read(directory.join("out").join(name)).unwrap(),
        data
    );
}

#[cfg(unix)]
#[test]
fn non_utf8_arguments_reach_c_without_rust_unicode_panic() {
    use std::os::unix::ffi::OsStrExt;
    let output = invoke(&std::env::temp_dir(), &[OsStr::from_bytes(b"invalid-\xff")]);
    assert_eq!(output.status.code(), Some(255));
    assert!(
        output
            .stdout
            .windows(9)
            .any(|value| value == b"invalid-\xff")
    );
}

#[cfg(unix)]
#[test]
fn inherited_sigpipe_behavior_matches_the_c_process_entry() {
    let script = Path::new(env!("CARGO_MANIFEST_DIR")).join("../../tests/test_rust_process.py");
    let output = Command::new("python3")
        .arg(script)
        .arg(env!("CARGO_BIN_EXE_uharc"))
        .output()
        .unwrap();
    assert!(output.status.success(), "{output:?}");
}
