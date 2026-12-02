//! Readable commands must preserve the legacy archive/operation contracts.
mod support;
use std::{ffi::OsString, fs};
use support::*;
use uharc_core::options::CompressionMode;
use uharc_engine::app::options::{self, Command, Overwrite};

fn parse(args: &[&str], environment: Option<&str>) -> options::Invocation {
    options::parse(
        std::iter::once("uharc")
            .chain(args.iter().copied())
            .map(OsString::from),
        environment.map(OsString::from),
    )
    .unwrap()
}
#[test]
fn named_commands_and_scoped_options_map_to_existing_operations() {
    for (verb, command) in [
        ("create", Command::Add),
        ("extract", Command::Extract),
        ("list", Command::List),
        ("verify", Command::Test),
    ] {
        assert_eq!(parse(&[verb, "archive.uha"], None).command, command);
    }
    let value = parse(
        &[
            "create",
            "archive.uha",
            "source",
            "--method",
            "alz",
            "--level=best",
            "--recursive",
            "--metadata=off",
            "--remove-sources",
        ],
        None,
    );
    assert_eq!(value.command, Command::Move);
    assert_eq!(value.options.encoder.mode, CompressionMode::Alz3);
    assert!(value.options.recurse);
    assert!(!value.options.metadata);
    let value = parse(
        &[
            "extract",
            "archive.uha",
            "--directory",
            "out dir",
            "--flatten",
            "--overwrite=never",
            "--quiet",
        ],
        None,
    );
    assert_eq!(value.command, Command::ExtractFlat);
    assert_eq!(value.options.target, b"out dir");
    assert_eq!(value.options.overwrite, Overwrite::Never);
    assert_eq!(value.options.display, 0);
    assert!(
        parse(&["list", "archive.uha", "--names-only"], None)
            .options
            .bare_list
    );
}
#[test]
fn methods_levels_environment_and_stop_have_explicit_precedence() {
    for (method, mode) in [
        ("store", CompressionMode::Store),
        ("rle", CompressionMode::Rle),
        ("lz78", CompressionMode::Lz78),
        ("lzp", CompressionMode::Lzp),
        ("ppm", CompressionMode::Ppm),
        ("alz", CompressionMode::Alz2),
    ] {
        assert_eq!(
            parse(&["create", "--method", method, "archive", "file"], None)
                .options
                .encoder
                .mode,
            mode
        );
    }
    for args in [
        vec!["create", "--level", "fast", "--method", "alz", "archive"],
        vec!["create", "--method", "alz", "--level", "fast", "archive"],
    ] {
        assert_eq!(
            parse(&args, None).options.encoder.mode,
            CompressionMode::Alz1
        );
    }
    let value = parse(
        &[
            "create",
            "--method=store",
            "--verbose",
            "--",
            "-archive",
            "--method=ppm",
        ],
        Some("-m3 -d0"),
    );
    assert_eq!(value.archive.unwrap(), "-archive");
    assert_eq!(value.operands, ["--method=ppm"]);
    assert_eq!(value.options.encoder.mode, CompressionMode::Store);
    assert_eq!(value.options.display, 2);
}
#[test]
fn invalid_values_and_wrong_command_options_fail_without_work() {
    let work = Temp::new();
    work.write("sentinel", b"keep");
    for args in [
        vec!["create", "out.uha", "sentinel", "--method=unknown"],
        vec![
            "create",
            "out.uha",
            "sentinel",
            "--method=store",
            "--level=best",
        ],
        vec!["create", "out.uha", "sentinel", "--level=9"],
        vec!["create", "out.uha", "--method"],
        vec!["extract", "missing.uha", "--method=store"],
        vec!["verify", "missing.uha", "--remove-sources"],
        vec!["verify", "missing.uha", "--exclude=*.log"],
        vec!["verify", "missing.uha", "--files-from=list.txt"],
        vec!["verify", "missing.uha", "selected-file"],
        vec!["list", "missing.uha", "--flatten"],
        vec!["extract", "missing.uha", "--directory", "--verbose"],
        vec!["create", "out.uha", "sentinel", "--recursive=yes"],
    ] {
        assert_eq!(work.run(&args).status.code(), Some(255), "{args:?}");
        assert_eq!(fs::read(work.path("sentinel")).unwrap(), b"keep");
        assert!(!work.path("out.uha").exists());
    }
}
fn normalized(path: &std::path::Path) -> Vec<u8> {
    let mut raw = fs::read(path).unwrap();
    assert_eq!(&raw[..4], b"UHA\x06");
    let key = raw[37];
    for i in 0..31 {
        raw[4 + i] ^= key.wrapping_add((i * i) as u8);
    }
    raw[4..8].fill(0);
    raw[37..39].fill(0);
    raw
}
#[test]
fn every_named_method_matches_legacy_bytes_and_roundtrips() {
    let work = Temp::new();
    let data = b"UHARC named methods\0\n".repeat(128);
    work.write("input.bin", &data);
    for (method, level, flag) in [
        ("store", None, "-m0"),
        ("rle", None, "-mr"),
        ("lz78", None, "-mw"),
        ("lzp", None, "-mz"),
        ("ppm", None, "-mx"),
        ("alz", Some("fast"), "-m1"),
        ("alz", Some("normal"), "-m2"),
        ("alz", Some("best"), "-m3"),
    ] {
        let mut args = vec![
            "create",
            "modern.uha",
            "input.bin",
            "--method",
            method,
            "--metadata=off",
            "--yes",
        ];
        if let Some(level) = level {
            args.extend(["--level", level]);
        }
        work.ok(&args);
        work.ok(&["a", "-y", flag, "--metadata=off", "legacy.uha", "input.bin"]);
        assert_eq!(
            normalized(&work.path("modern.uha")),
            normalized(&work.path("legacy.uha")),
            "{method}/{level:?}"
        );
        work.ok(&["verify", "modern.uha"]);
        let names = work.ok(&["list", "modern.uha", "--names-only"]);
        assert!(
            String::from_utf8_lossy(&names.stdout)
                .lines()
                .any(|s| s.trim() == "input.bin")
        );
        work.ok(&[
            "extract",
            "modern.uha",
            "--directory=output",
            "--overwrite=always",
        ]);
        assert_eq!(fs::read(work.path("output/input.bin")).unwrap(), data);
    }
}
#[test]
fn named_lists_and_exclusions_work_for_creation_and_reading_with_custom_prefixes() {
    let work = Temp::new();
    work.write("source/keep.txt", b"keep");
    work.write("source/drop.log", b"drop");
    work.write("inputs.lst", b"source/keep.txt\nsource/drop.log\n");
    let output = execute(
        command(&work.0)
            .args([
                "create",
                "archive.uha",
                "--files-from",
                "inputs.lst",
                "--exclude",
                "*.log",
                "--metadata=off",
            ])
            .env("UHARC_OPT", "-@# -!%"),
    );
    assert!(output.status.success(), "{output:?}");
    work.write("read.lst", b"keep.txt\n");
    let output = execute(
        command(&work.0)
            .args([
                "list",
                "archive.uha",
                "--files-from",
                "read.lst",
                "--names-only",
            ])
            .env("UHARC_OPT", "-@# -!%"),
    );
    assert!(output.status.success(), "{output:?}");
    assert!(
        String::from_utf8_lossy(&output.stdout)
            .lines()
            .any(|s| s.trim() == "keep.txt")
    );
    work.ok(&[
        "extract",
        "archive.uha",
        "--directory",
        "out",
        "--files-from",
        "read.lst",
    ]);
    assert_eq!(fs::read(work.path("out/keep.txt")).unwrap(), b"keep");
    assert!(!work.path("out/drop.log").exists());
}
#[test]
fn flatten_and_overwrite_policies_keep_existing_destinations_safe() {
    let work = Temp::new();
    work.write("source/nested/file", b"new");
    work.ok(&[
        "create",
        "archive.uha",
        "source",
        "--recursive",
        "--method=store",
        "--metadata=off",
    ]);
    work.write("out/file", b"old");
    let result = work.run(&[
        "extract",
        "archive.uha",
        "--flatten",
        "--directory",
        "out",
        "--overwrite=never",
    ]);
    assert_eq!(
        fs::read(work.path("out/file")).unwrap(),
        b"old",
        "{result:?}"
    );
    work.ok(&[
        "extract",
        "archive.uha",
        "--flatten",
        "--directory",
        "out",
        "--overwrite=always",
    ]);
    assert_eq!(fs::read(work.path("out/file")).unwrap(), b"new");
    assert!(!work.path("out/source").exists());
}
#[test]
fn source_removal_requires_positive_selection_and_never_defaults_to_everything() {
    let work = Temp::new();
    work.write("sentinel", b"keep");
    work.write("empty.lst", b"");
    work.write("excludes.lst", b"!*.log\n");
    for args in [
        vec!["create", "archive.uha", "--remove-sources"],
        vec![
            "create",
            "archive.uha",
            "--remove-sources",
            "--exclude=*.log",
        ],
        vec![
            "create",
            "archive.uha",
            "--remove-sources",
            "--files-from=empty.lst",
        ],
        vec![
            "create",
            "archive.uha",
            "--remove-sources",
            "--files-from=excludes.lst",
        ],
    ] {
        assert!(!work.run(&args).status.success(), "{args:?}");
        assert_eq!(fs::read(work.path("sentinel")).unwrap(), b"keep");
        assert!(!work.path("archive.uha").exists());
    }
    work.write("selected", b"archive this");
    work.ok(&[
        "create",
        "archive.uha",
        "selected",
        "--remove-sources",
        "--metadata=off",
    ]);
    assert!(!work.path("selected").exists());
    assert!(work.path("sentinel").exists());
    work.ok(&["verify", "archive.uha"]);
}
#[test]
fn contextual_help_version_and_diagnostics_are_distinct() {
    let work = Temp::new();
    for args in [
        vec!["--help"],
        vec!["help", "create"],
        vec!["create", "--help"],
        vec!["help", "extract"],
        vec!["help", "list"],
        vec!["help", "verify"],
        vec!["help", "legacy"],
    ] {
        let output = work.run(&args);
        assert!(output.status.success(), "{args:?}: {output:?}");
        assert!(!output.stdout.is_empty());
    }
    let output = work.ok(&["--version"]);
    assert_eq!(
        String::from_utf8(output.stdout).unwrap().trim(),
        concat!("Open UHARC ", env!("CARGO_PKG_VERSION"))
    );
    let output = work.ok(&["extract", "--help"]);
    let text = String::from_utf8_lossy(&output.stdout);
    assert!(text.contains("--directory"));
    assert!(!text.contains("--method"));
    work.ok(&["self-test"]);
}
#[cfg(unix)]
#[test]
fn non_utf8_names_survive_modern_parsing() {
    use std::os::unix::ffi::{OsStrExt, OsStringExt};
    let name = OsString::from_vec(b"-raw-\xff".to_vec());
    let invocation = options::parse(
        [
            "uharc".into(),
            "create".into(),
            "--log".into(),
            name.clone(),
            "--".into(),
            name.clone(),
            name.clone(),
        ],
        None,
    )
    .unwrap();
    assert_eq!(invocation.archive, Some(name.clone()));
    assert_eq!(invocation.operands, [name.clone()]);
    assert_eq!(invocation.options.log, name.as_bytes());
}
#[test]
fn unicode_names_and_leading_dashes_roundtrip() {
    let work = Temp::new();
    let name = OsString::from("-café 東京");
    fs::write(work.path(&name), b"native bytes").unwrap();
    work.ok(&[
        OsString::from("create"),
        OsString::from("--metadata=off"),
        OsString::from("archive.uha"),
        OsString::from("--"),
        name.clone(),
    ]);
    work.ok(&["extract", "archive.uha", "--directory", "out"]);
    assert_eq!(
        fs::read(work.path("out").join(name)).unwrap(),
        b"native bytes"
    );
}

#[test]
fn read_exclusions_use_configured_or_disabled_prefixes() {
    let work = Temp::new();
    work.write("keep.txt", b"keep");
    work.write("drop.log", b"drop");
    work.write("selected.lst", b"keep.txt\ndrop.log\n");
    work.ok(&[
        "create",
        "both.uha",
        "keep.txt",
        "drop.log",
        "--method=store",
        "--metadata=off",
    ]);
    for (index, environment) in ["-@# -!%", "-@ -!"].iter().enumerate() {
        let directory = format!("out-{index}");
        let output = execute(
            command(&work.0)
                .args([
                    "extract",
                    "both.uha",
                    "--files-from=selected.lst",
                    "--exclude=*.log",
                    "--directory",
                    &directory,
                ])
                .env("UHARC_OPT", environment),
        );
        assert!(output.status.success(), "{environment}: {output:?}");
        assert_eq!(
            fs::read(work.path(&directory).join("keep.txt")).unwrap(),
            b"keep"
        );
        assert!(!work.path(&directory).join("drop.log").exists());
    }
}

#[test]
fn explicit_filters_do_not_reinterpret_disabled_prefix_operands() {
    for (environment, literal, option) in [
        ("-@", "@literal", "--files-from=selected.lst"),
        ("-!", "!literal", "--exclude=*.log"),
    ] {
        let work = Temp::new();
        work.write(literal, b"literal payload");
        work.write("literal", b"unintended\n");
        work.write("unintended", b"keep this");
        work.write("selected", b"chosen");
        work.write("selected.lst", b"selected\n");
        let output = execute(
            command(&work.0)
                .args([
                    "create",
                    "archive.uha",
                    literal,
                    "selected",
                    option,
                    "--method=store",
                    "--metadata=off",
                    "--remove-sources",
                ])
                .env("UHARC_OPT", environment),
        );
        assert!(output.status.success(), "{environment}: {output:?}");
        assert!(
            !work.path(literal).exists(),
            "explicit literal source not archived/removed"
        );
        assert_eq!(fs::read(work.path("unintended")).unwrap(), b"keep this");
        work.ok(&["extract", "archive.uha", "--directory=restored"]);
        assert_eq!(
            fs::read(work.path("restored").join(literal)).unwrap(),
            b"literal payload"
        );
    }
    let work = Temp::new();
    work.write("keep", b"keep");
    work.write("drop", b"drop");
    work.write("selected.lst", b"keep\ndrop\n");
    let output = execute(
        command(&work.0)
            .args([
                "create",
                "archive.uha",
                "--files-from=selected.lst",
                "--exclude=drop",
                "--metadata=off",
            ])
            .env("UHARC_OPT", "-@ -!@"),
    );
    assert!(output.status.success(), "{output:?}");
    work.ok(&["extract", "archive.uha", "--directory=restored"]);
    assert_eq!(fs::read(work.path("restored/keep")).unwrap(), b"keep");
    assert!(!work.path("restored/drop").exists());
}

#[test]
fn named_filters_with_no_matches_preserve_usage_status() {
    let work = Temp::new();
    work.write("input", b"contents");
    work.write("missing.lst", b"not-present\n");
    for metadata in ["on", "off"] {
        let archive = format!("{metadata}.uha");
        work.ok(&[
            "create",
            &archive,
            "input",
            "--method=store",
            "--metadata",
            metadata,
        ]);
        for verb in ["list", "extract"] {
            for selection in ["--files-from=missing.lst", "--exclude=*"] {
                let output = work.run(&[verb, &archive, selection]);
                assert_eq!(
                    output.status.code(),
                    Some(255),
                    "{metadata}/{verb}/{selection}: {output:?}"
                );
            }
        }
        assert_eq!(fs::read(work.path("input")).unwrap(), b"contents");
    }
}
