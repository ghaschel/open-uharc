//! Executable assertions formerly in test_cli_phase3.py, including SFX framing.
mod support;
use std::fs;
use support::*;
#[test]
fn listfiles_exclusions_overwrite_display_environment_and_selection() {
    let work = Temp::new();
    for (n, d) in [("a.txt", "A"), ("b.txt", "B"), ("c.log", "C")] {
        work.write(n, d);
    }
    work.write("files.lst", b"\"a.txt\"\n\"b.txt\"\n\"c.log\"\n");
    for (label, options, args) in [
        ("normal", vec![], vec!["@files.lst", "!*.log"]),
        ("custom", vec!["-@#", "-!%"], vec!["#files.lst", "%*.log"]),
    ] {
        let archive = format!("{label}.uha");
        let mut command = vec!["a", "-m0"];
        command.extend(options);
        command.push(&archive);
        command.extend(args);
        work.ok(&command);
        let listing = work.ok(&["-1", &archive]);
        let listing = String::from_utf8(listing.stdout).unwrap();
        assert!(listing.lines().any(|l| l.trim() == "a.txt"));
        assert!(listing.lines().any(|l| l.trim() == "b.txt"));
        assert!(!listing.contains("c.log"));
    }
    let before = fs::read(work.path("normal.uha")).unwrap();
    let denied = work.run(&["a", "-m0", "-o-", "normal.uha", "a.txt"]);
    assert_eq!(denied.status.code(), Some(255));
    assert_eq!(fs::read(work.path("normal.uha")).unwrap(), before);
    for overwrite in ["-o+", "-y"] {
        work.ok(&["a", "-m0", overwrite, "normal.uha", "a.txt"]);
    }
    for (option, expected) in [("-d2", "STORE-mode"), ("-bpb", "bpb")] {
        let out = work.ok(&["l", option, "normal.uha"]);
        assert!(String::from_utf8_lossy(&out.stdout).contains(expected));
    }
    assert!(
        !String::from_utf8_lossy(&work.ok(&["l", "-d0", "normal.uha"]).stdout)
            .contains("UHARC 0.6b")
    );
    let env = execute(
        command(&work.0)
            .args(["a", "env.uha", "a.txt"])
            .env("UHARC_OPT", "-m0"),
    );
    assert!(env.status.success());
    assert!(
        String::from_utf8_lossy(&work.ok(&["l", "-d2", "env.uha"]).stdout).contains("STORE-mode")
    );
    work.write("-dashfile.txt", "dash");
    work.ok(&["a", "-m0", "dash.uha", "--", "-dashfile.txt"]);
    let listing = work.ok(&["l", "normal.uha", "*.txt"]);
    assert!(String::from_utf8_lossy(&listing.stdout).contains("a.txt"));
    let absent = work.run(&["l", "normal.uha", "*.xyz"]);
    assert_eq!(absent.status.code(), Some(255));
    assert!(String::from_utf8_lossy(&absent.stdout).contains("No matching files found"));
}
#[test]
fn sfx_prefix_is_preserved_and_embedded_archive_lists_and_extracts() {
    let work = Temp::new();
    work.write("file.txt", b"hello sfx world");
    // The CLI embeds an opaque host stub. A local MZ witness tests framing without
    // executing Windows code or requiring an externally installed original binary.
    let stub = [b"MZ".as_slice(), &[0u8; 254]].concat();
    work.write("stub.exe", &stub);
    work.ok(&["a", "-m0", "-sfxstub.exe", "sfxarc.exe", "file.txt"]);
    let archive = fs::read(work.path("sfxarc.exe")).unwrap();
    assert!(archive.starts_with(&stub));
    assert!(archive.len() > stub.len());
    assert!(String::from_utf8_lossy(&work.ok(&["l", "sfxarc.exe"]).stdout).contains("file.txt"));
    work.ok(&["x", "sfxarc.exe", "-tout"]);
    assert_eq!(
        fs::read(work.path("out/file.txt")).unwrap(),
        b"hello sfx world"
    );
}
