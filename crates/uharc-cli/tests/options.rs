use std::ffi::OsString;
use uharc_engine::{
    app::{
        AppError,
        options::{self, Command, Overwrite, Password},
    },
    archive::PathMode,
};
fn parse(args: &[&str], env: Option<&str>) -> Result<options::Invocation, AppError> {
    options::parse(
        std::iter::once("uharc")
            .chain(args.iter().copied())
            .map(OsString::from),
        env.map(OsString::from),
    )
}
#[test]
fn defaults_environment_override_quotes_and_stop() {
    let value = parse(
        &["a", "-d2", "--", "-archive", "/file"],
        Some("ignored -d0 \"-twith space\" -r -ed-"),
    )
    .unwrap();
    assert_eq!(value.command, Command::Add);
    assert_eq!(value.options.display, 2);
    assert_eq!(value.options.target, b"with space");
    assert_eq!(value.options.paths, PathMode::Relative);
    assert!(!value.options.retain_empty_directories());
    assert_eq!(value.archive.unwrap(), "-archive");
    assert_eq!(value.operands, ["/file"]);
    assert_eq!(
        parse(&["--help"], Some("-invalid")).unwrap().command,
        Command::Help
    );
    assert!(matches!(
        parse(&["wrong"], Some("-invalid")),
        Err(AppError::InvalidSwitch(_))
    ));
    assert!(parse(&["a", "-t", "dest", "-lg", "log", "arc"], None).is_ok());
    assert!(matches!(
        parse(&["a", "-t"], None),
        Err(AppError::MissingArchive)
    ));
}
#[test]
fn every_switch_and_dictionary_boundaries() {
    for flag in [
        "-m0",
        "-m1",
        "-m2",
        "-m3",
        "-mx",
        "-mz",
        "-mr",
        "-mR",
        "-MR",
        "-mw",
        "-MW",
        "-md",
        "-md+",
        "-md-",
        "-mda",
        "-mdP",
        "-md1",
        "-md32768",
        "-mm-",
        "-mm+",
        "-mm",
        "-pw",
        "-pwsecret",
        "-ph",
        "-ph+",
        "-ph-",
        "-p-",
        "-pr",
        "-pf",
        "-pe",
        "-op",
        "-o",
        "-o+",
        "-o-",
        "-tfoo",
        "-y",
        "-yes",
        "-y+",
        "-y-",
        "-ac",
        "-ac+",
        "-ac-",
        "-aeH",
        "-bpb",
        "-bpb+",
        "-bpb-",
        "-b1",
        "-b100x",
        "-d0",
        "-d1",
        "-d2",
        "-ed",
        "-ed+",
        "-ed-",
        "-idle",
        "-lgfile",
        "-px",
        "-r",
        "-r+",
        "-r-",
        "-sfx",
        "-sfxstub",
        "-vm",
        "-vm+",
        "-vm-",
        "-@",
        "-@#",
        "-!",
        "-!%",
        "-u",
        "--unix",
        "-1",
        "--bare",
        "--metadata=on",
        "--metadata=off",
        "--legacy",
    ] {
        assert!(parse(&["a", flag, "archive"], None).is_ok(), "{flag}");
    }
    for flag in [
        "-md0",
        "-md3",
        "-md32769",
        "-md65536",
        "-md1x",
        "-mdq",
        "-md99999999999999999999999",
        "-MX",
        "-d3",
        "-unknown",
    ] {
        assert!(
            matches!(
                parse(&["a", flag, "archive"], None),
                Err(AppError::InvalidSwitch(_))
            ),
            "{flag}"
        );
    }
    let v = parse(&["a", "-o-", "-pwsecret", "--metadata=off", "arc"], None).unwrap();
    assert_eq!(v.options.overwrite, Overwrite::Never);
    assert_eq!(v.options.password, Password::Inline(b"secret".to_vec()));
    assert!(!v.options.retain_empty_directories());
}
#[cfg(unix)]
#[test]
fn raw_names_remain_bytes() {
    use std::os::unix::ffi::OsStringExt;
    let name = OsString::from_vec(b"invalid-\xff".to_vec());
    let value = options::parse(["uharc".into(), "a".into(), name.clone()], None).unwrap();
    assert_eq!(value.archive, Some(name));
}
