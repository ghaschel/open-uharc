//! Directory field boundaries and the original 1,815-member bundle regression.
mod support;
use std::{
    collections::BTreeMap,
    fs,
    io::Cursor,
    path::{Path, PathBuf},
};
use support::*;
use uharc_core::{
    options::{CompressionMode, EncoderOptions},
    progress::NoProgress,
};
use uharc_dev::comparator;
use uharc_engine::archive::*;

fn wrap(names: &[Vec<u8>], paths: PathMode) -> Result<Vec<u8>, ArchiveError> {
    let members: Vec<_> = names
        .iter()
        .enumerate()
        .map(|(i, n)| MemberInput {
            name: n,
            data: &[],
            modified: DosTimestamp::default(),
            command_rank: i as u32,
            dos_attributes: 0,
        })
        .collect();
    ArchiveWriter::new(
        Cursor::new(Vec::new()),
        WriterOptions {
            paths,
            encoder: EncoderOptions {
                mode: CompressionMode::Store,
                ..Default::default()
            },
            ..Default::default()
        },
    )?
    .write(&members, None, &mut NoProgress)
    .map(Cursor::into_inner)
}
#[test]
fn writer_rejects_unrepresentable_names_and_preserves_high_directory_indices() {
    let work = Temp::new();
    let unique: Vec<_> = (0..65536)
        .map(|i| format!("d{i:05}/f").into_bytes())
        .collect();
    let accepted = wrap(&unique[..65535], PathMode::Relative).unwrap();
    assert_eq!(
        comparator::parse(&accepted).unwrap().header["directories"],
        65535
    );
    work.write("maximum.uha", accepted);
    let listing = work.ok(&["l", "maximum.uha"]);
    assert!(String::from_utf8_lossy(&listing.stdout).contains("d65534/f"));
    assert!(wrap(&unique, PathMode::Relative).is_err());
    let shared: Vec<_> = (0..65536)
        .map(|i| format!("shared/f{i:05}").into_bytes())
        .collect();
    for paths in [PathMode::Relative, PathMode::Canonical, PathMode::Strip] {
        let raw = wrap(&shared, paths).unwrap();
        let header = comparator::parse(&raw).unwrap().header;
        assert_eq!(header["directories"], 1);
        assert_eq!(header["members"], 65536);
        work.write("shared.uha", raw);
        work.ok(&["t", "shared.uha"]);
    }
    for (n, paths, ok) in [
        (vec![b'f'; 255], PathMode::Canonical, true),
        (vec![b'f'; 256], PathMode::Canonical, false),
        (
            [vec![b'd'; 254], b"/f".to_vec()].concat(),
            PathMode::Relative,
            true,
        ),
        (
            [vec![b'd'; 255], b"/f".to_vec()].concat(),
            PathMode::Relative,
            false,
        ),
    ] {
        assert_eq!(wrap(&[n], paths).is_ok(), ok);
    }
    assert!(wrap(&vec![vec![b'f'; 255]; 65536], PathMode::Canonical).is_err());
    assert!(wrap(&[], PathMode::Canonical).is_err());
}
fn archive_case(fileset: BTreeMap<String, Vec<u8>>, options: &[&str], count: u64) {
    let work = Temp::new();
    for (name, data) in &fileset {
        work.write(Path::new("inputs").join(name), data);
    }
    let mut args = vec!["a", "-m0", "-y"];
    args.extend(options);
    args.push("../archive.uha");
    if options.contains(&"-r+") {
        args.push("*.*");
    } else {
        args.extend(fileset.keys().rev().map(String::as_str));
    }
    let result = run(&work.path("inputs"), &args);
    assert!(metadata_success(&result), "{result:?}");
    let header = Header::parse(&fs::read(work.path("archive.uha")).unwrap()).unwrap();
    assert_eq!(u64::from(header.directory_count), count);
    assert_eq!(header.file_count as usize, fileset.len());
    work.ok(&["t", "archive.uha"]);
    work.ok(&["x", "-y", "-o+", "-toutput", "archive.uha"]);
    let flat = !options.iter().any(|o| ["-pr", "-pf", "-pe"].contains(o))
        || options.contains(&"-pe") && !options.contains(&"-r+");
    let expected = fileset
        .into_iter()
        .map(|(name, data)| {
            let path = if options.contains(&"-pf") {
                let p = work
                    .path("inputs")
                    .canonicalize()
                    .unwrap()
                    .join(name)
                    .to_string_lossy()
                    .replace('\\', "/");
                let p = if p.as_bytes().get(1) == Some(&b':') {
                    &p[2..]
                } else {
                    &p
                };
                PathBuf::from(p.trim_start_matches('/'))
            } else if flat {
                PathBuf::from(Path::new(&name).file_name().unwrap())
            } else {
                PathBuf::from(name)
            };
            (path, data)
        })
        .collect();
    assert_eq!(files(&work.path("output")), expected);
}
#[test]
fn directory_count_boundaries_and_sorted_mixed_paths() {
    for count in [255, 256, 257] {
        for mode in [vec!["-pr"], vec!["-p-"], vec![]] {
            archive_case(
                (0..count)
                    .map(|i| {
                        (
                            format!("d{i:03}/f{i:03}.txt"),
                            format!("member {i}\n").repeat(1 + i % 5).into_bytes(),
                        )
                    })
                    .collect(),
                &mode,
                if mode == ["-p-"] { 1 } else { count as u64 },
            );
        }
    }
    let mixed = BTreeMap::from([
        ("one/duplicate.txt".into(), b"one".repeat(7)),
        ("two/duplicate.txt".into(), b"two".repeat(19)),
        ("one/a.bin".into(), (0..97).collect()),
        ("three/zero.txt".into(), vec![]),
        ("three/nested/z.txt".into(), b"last".to_vec()),
        ("two/b.txt".into(), b"second".repeat(10)),
        ("root.txt".into(), b"root".to_vec()),
    ]);
    for mode in ["-pr", "-pf", "-pe"] {
        let mut selected = mixed.clone();
        if mode == "-pe" {
            selected = selected
                .into_iter()
                .map(|(n, d): (String, Vec<u8>)| {
                    let parent = n.split('/').next().unwrap();
                    (
                        n.replace("duplicate.txt", &format!("{parent}-duplicate.txt")),
                        d,
                    )
                })
                .collect();
        }
        archive_case(selected, &[mode], 7);
    }
    archive_case(
        (0..300)
            .map(|i| {
                (
                    format!("shared/f{i:03}.txt"),
                    vec![(i % 256) as u8; 1 + i % 7],
                )
            })
            .collect(),
        &["-pr"],
        300,
    );
}
#[test]
fn bundle_with_1815_members_preserves_full_paths_and_all_contents() {
    archive_case(
        (0..1815)
            .map(|i| {
                let data = [format!("resource {i}\n").into_bytes(), (0..128).collect()]
                    .concat()
                    .repeat(1 + i % 31);
                (format!("section{:02}/resource{i:04}.bin", i % 19), data)
            })
            .collect(),
        &[
            "-ph+", "-d2", "-ed+", "-pf", "-r+", "-m3", "-mm+", "-md+", "-md32768", "-b32768",
        ],
        20,
    );
}
#[test]
fn absolute_paths_are_rebased_and_traversal_never_writes() {
    let work = Temp::new();
    work.write("original/unchanged.txt", b"Keep the source untouched");
    let sentinel = work
        .path("original/unchanged.txt")
        .to_str()
        .unwrap()
        .to_owned();
    let mut cases = vec![
        (
            "/absolute/safe.txt".to_owned(),
            Some("absolute/safe.txt".to_owned()),
        ),
        (
            "C:\\absolute\\safe.txt".into(),
            Some("absolute/safe.txt".into()),
        ),
        (
            "normal/sub/safe.txt".into(),
            Some("normal/sub/safe.txt".into()),
        ),
    ];
    for name in [
        "../../escaped.txt",
        "/../escaped.txt",
        "C:\\..\\escaped.txt",
        "sub/../../escaped.txt",
    ] {
        cases.push((name.into(), None));
    }
    cases.push((
        sentinel.clone(),
        Some(sentinel.trim_start_matches('/').to_owned()),
    ));
    for (index, (name, expected)) in cases.iter().enumerate() {
        work.write(
            "paths.uha",
            wrap(&[name.as_bytes().to_vec()], PathMode::Relative).unwrap(),
        );
        let target = format!("output-{index}");
        let result = work.run(&["x", "-y", "-d0", &format!("-t{target}"), "paths.uha"]);
        let actual = files(&work.path(&target));
        if let Some(expected) = expected {
            assert!(result.status.success(), "{result:?}");
            assert_eq!(actual, BTreeMap::from([(PathBuf::from(expected), vec![])]));
        } else {
            assert!(!result.status.success());
            assert!(actual.is_empty());
        }
        assert!(!work.path("escaped.txt").exists());
        assert_eq!(
            fs::read(work.path("original/unchanged.txt")).unwrap(),
            b"Keep the source untouched"
        );
    }
}
