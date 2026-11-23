//! Executable selection, path, hidden-name, exclusion and umask regressions.
mod support;
use std::{collections::BTreeMap, fs, path::PathBuf};
use support::*;
#[test]
fn recursive_dot_masks_unicode_and_extraction_mask() {
    let work = Temp::new();
    let members = [
        (
            "Demo.app/Contents/MacOS/Demo",
            b"extensionless launcher\n".as_slice(),
        ),
        (
            "Demo.app/Contents/_CodeSignature/CodeResources",
            b"signature resources\n",
        ),
        ("Demo.app/Contents/PkgInfo", b"APPL????"),
        ("Demo.app/Contents/Resources/LICENSE", b"license\n"),
        ("Demo.app/Contents/Resources/readme.txt", b"read me\n"),
        ("Demo.app/Contents/Resources/cafe.txt", b"cafe\n"),
        ("Demo.app/Contents/Resources/日本語-🍡", b"UTF-8 filename\n"),
        ("Demo.app/Contents/Info.plist", b"plist\n"),
    ];
    for (name, data) in members {
        work.write(name, data);
    }
    for (label, args, indices) in [
        ("directory", vec!["Demo.app"], vec![0, 1, 2, 3, 4, 5, 6, 7]),
        ("literal-dot", vec!["Demo.app/*.*"], vec![4, 5, 7]),
        ("star", vec!["Demo.app/*"], vec![0, 1, 2, 3, 4, 5, 6, 7]),
        ("extension", vec!["Demo.app/*.txt"], vec![4, 5]),
        ("exclude-extension", vec!["Demo.app/*.*", "!*.txt"], vec![7]),
    ] {
        let archive = format!("{label}.uha");
        let mut command = vec!["a", "-m0", "-pr", "-r+", "-y", &archive];
        command.extend(args);
        work.ok(&command);
        work.ok(&["x", "-y", &format!("-t{label}"), &archive]);
        let expected: BTreeMap<_, _> = indices
            .into_iter()
            .map(|i| (PathBuf::from(members[i].0), members[i].1.to_vec()))
            .collect();
        assert_eq!(files(&work.path(label)), expected);
    }
    work.ok(&["x", "-y", "-tselected", "directory.uha", "*.*"]);
    assert_eq!(
        files(&work.path("selected")),
        members
            .into_iter()
            .map(|(n, d)| (PathBuf::from(n), d.to_vec()))
            .collect()
    );
}
#[test]
fn hidden_redundant_and_colliding_names() {
    for pattern in [".settings", "./.settings", ".*", "./.*"] {
        let work = Temp::new();
        work.write(".settings", b"keep my name");
        work.ok(&["a", "-pe", "-m0", "--metadata=off", "archive.uha", pattern]);
        work.ok(&["x", "-y", "-toutput", "archive.uha"]);
        assert_eq!(
            files(&work.path("output")),
            BTreeMap::from([(PathBuf::from(".settings"), b"keep my name".to_vec())])
        );
    }
    for name in ["a/./sub/data", "a//sub/data", "./a/sub/data"] {
        let work = Temp::new();
        work.write("a/sub/data", b"contents");
        work.ok(&["a", "-pr", "-m0", "--metadata=off", "archive.uha", name]);
        work.ok(&["x", "-y", "-toutput", "archive.uha"]);
        assert_eq!(
            fs::read(work.path("output/a/sub/data")).unwrap(),
            b"contents"
        );
    }
    let work = Temp::new();
    for name in ["a/same", "b/same"] {
        work.write(name, name);
    }
    work.fails(&["a", "-pe", "archive.uha", "a/same", "b/same"]);
    assert!(!work.path("archive.uha").exists());
}
#[test]
fn full_paths_accept_current_directory_and_equivalent_arguments() {
    for selection in ["file.txt", "./file.txt", "*", "."] {
        for metadata in ["on", "off"] {
            let work = Temp::new();
            work.write("input/file.txt", b"current-directory member\n");
            let input = work.path("input");
            for args in [
                vec![
                    "a",
                    if metadata == "on" {
                        "--metadata=on"
                    } else {
                        "--metadata=off"
                    },
                    "-d0",
                    "-m0",
                    "-pf",
                    "../archive.uha",
                    selection,
                ],
                vec!["x", "-y", "-d0", "-t../output", "../archive.uha"],
            ] {
                let out = run(&input, &args);
                assert!(metadata_success(&out), "{out:?}");
            }
            let full = input
                .canonicalize()
                .unwrap()
                .join("file.txt")
                .to_string_lossy()
                .replace('\\', "/");
            let full = if full.as_bytes().get(1) == Some(&b':') {
                &full[2..]
            } else {
                &full
            };
            let full = full.trim_start_matches('/');
            assert_eq!(
                files(&work.path("output")),
                BTreeMap::from([(PathBuf::from(full), b"current-directory member\n".to_vec())])
            );
        }
    }
}
#[cfg(unix)]
#[test]
fn directories_and_new_archives_respect_child_umask() {
    use std::os::unix::{fs::PermissionsExt, process::CommandExt};
    unsafe extern "C" {
        fn umask(mask: u32) -> u32;
    }
    for mask in [0o022, 0o027] {
        let work = Temp::new();
        work.write("a/sub/data", b"contents");
        fs::create_dir_all(work.path("output/a")).unwrap();
        fs::set_permissions(work.path("output/a"), fs::Permissions::from_mode(0o711)).unwrap();
        for args in [
            vec![
                "a",
                "-pr",
                "-m0",
                "--metadata=off",
                "archive.uha",
                "a/sub/data",
            ],
            vec!["x", "-y", "-toutput", "archive.uha"],
        ] {
            let mut cmd = command(&work.0);
            cmd.args(args);
            // Child-only, async-signal-safe OS operation; never mutates the test process.
            unsafe {
                cmd.pre_exec(move || {
                    umask(mask);
                    Ok(())
                });
            }
            let out = execute(&mut cmd);
            assert!(out.status.success(), "{out:?}");
        }
        assert_eq!(
            fs::metadata(work.path("output/a"))
                .unwrap()
                .permissions()
                .mode()
                & 0o7777,
            0o711
        );
        assert_eq!(
            fs::metadata(work.path("output/a/sub"))
                .unwrap()
                .permissions()
                .mode()
                & 0o7777,
            0o755 & !mask
        );
        assert_eq!(
            fs::metadata(work.path("archive.uha"))
                .unwrap()
                .permissions()
                .mode()
                & 0o7777,
            0o666 & !mask
        );
    }
}
#[cfg(unix)]
#[test]
fn empty_directories_are_rooted_and_flat_extraction_omits_them() {
    let work = Temp::new();
    let archive = root().join("tests/fixtures/cli-selection/empty-directory-on.uha");
    fs::create_dir_all(work.path("out/tree")).unwrap();
    fs::create_dir(work.path("outside")).unwrap();
    std::os::unix::fs::symlink(work.path("outside"), work.path("out/tree/empty")).unwrap();
    work.fails(&["x", "-y", "-tout", archive.to_str().unwrap()]);
    assert!(fs::read_dir(work.path("outside")).unwrap().next().is_none());
    work.ok(&["e", "-y", "-tflat", archive.to_str().unwrap()]);
    assert_eq!(
        files(&work.path("flat"))
            .keys()
            .cloned()
            .collect::<Vec<_>>(),
        [std::path::Path::new("file.txt")]
    );
}
