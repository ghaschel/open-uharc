//! Historical executable corpus, encoder parity and bounded corruption checks.
mod support;
use std::{collections::BTreeMap, fs, path::PathBuf};
use support::*;
use uharc_engine::archive::Header;
#[test]
fn all_reference_archives_test_and_extract_original_bytes() {
    let base = root();
    let input = base.join("corpus/input");
    let expected: BTreeMap<_, _> = fs::read_dir(input)
        .unwrap()
        .map(|e| e.unwrap().path())
        .filter(|p| p.is_file())
        .map(|p| (p.file_name().unwrap().to_owned(), fs::read(p).unwrap()))
        .collect();
    let mut archives: Vec<_> = fs::read_dir(base.join("corpus/archives"))
        .unwrap()
        .map(|e| e.unwrap().path())
        .filter(|p| p.extension().is_some_and(|s| s == "uha"))
        .collect();
    archives.sort();
    assert!(!archives.is_empty());
    for archive in archives {
        let work = Temp::new();
        let name = archive.file_name().unwrap().to_str().unwrap();
        let archive = archive.to_str().unwrap();
        let mut args = vec!["t", archive];
        if name.contains("_pw") {
            args.push("-pwsecret42");
        }
        work.ok(&args);
        args[0] = "x";
        args.push("-tout");
        work.ok(&args);
        let actual = files(&work.path("out"));
        if name == "all_pathfull.uha" {
            assert!(!actual.is_empty());
        }
        for (path, data) in actual {
            if let Some(expected) = expected.get(path.file_name().unwrap()) {
                assert_eq!(data, *expected, "{name}: {path:?}");
            }
        }
    }
}
#[test]
fn original_roundtrips_and_encoder_payload_crc_names_parity() {
    let base = root();
    let input = base.join("corpus/input");
    let archives = base.join("corpus/archives");
    let mut count = 0;
    for name in ["hello.txt", "code.c", "pattern.bin", "zeros.bin"] {
        let source = input.join(name);
        assert!(source.is_file());
        let data = fs::read(&source).unwrap();
        for mode in ["m0", "m1", "m2", "m3", "mx", "mz"] {
            let work = Temp::new();
            work.write(name, &data);
            work.ok(&["a", &format!("-{mode}"), "test.uha", name]);
            work.ok(&["t", "test.uha"]);
            work.ok(&["e", "-tout", "test.uha"]);
            assert_eq!(
                fs::read(work.path(PathBuf::from("out").join(name))).unwrap(),
                data
            );
        }
    }
    for mode in ["m0", "mz", "mx", "m1", "m2", "m3"] {
        for entry in fs::read_dir(&input).unwrap() {
            let source = entry.unwrap().path();
            if !source.is_file() {
                continue;
            }
            let name = source.file_name().unwrap().to_str().unwrap();
            let reference = archives.join(format!("{name}__{mode}.uha"));
            if !reference.exists() {
                continue;
            }
            let work = Temp::new();
            work.write(name, fs::read(&source).unwrap());
            work.ok(&["a", "--metadata=off", &format!("-{mode}"), "test.uha", name]);
            work.ok(&["t", "test.uha"]);
            let reference = fs::read(reference).unwrap();
            let actual = fs::read(work.path("test.uha")).unwrap();
            let a = Header::parse(&actual).unwrap();
            let r = Header::parse(&reference).unwrap();
            assert_eq!((a.version, a.flags & 6, a.file_count), (6, 0, 1));
            assert_eq!(a.core_end(), actual.len());
            assert_eq!(
                (a.unpacked_size, a.file_count),
                (r.unpacked_size, r.file_count)
            );
            assert_eq!(actual[a.data], reference[r.data], "payload {name}/{mode}");
            assert_eq!(actual[a.crcs], reference[r.crcs], "CRCs {name}/{mode}");
            assert_eq!(actual[a.names], reference[r.names], "names {name}/{mode}");
            count += 1;
        }
    }
    assert!(count > 0);
}
#[test]
fn all_codecs_reject_truncation_and_payload_damage_without_crashing() {
    let work = Temp::new();
    let mut unit = b"Repeated structured text\n".repeat(97);
    unit.extend(0..=255);
    work.write("data", unit.repeat(8));
    for mode in ["m0", "mr", "mw", "mz", "mx", "m1", "m2", "m3"] {
        work.ok(&[
            "a",
            "-y",
            "--metadata=off",
            "-d0",
            "-p-",
            &format!("-{mode}"),
            "good.uha",
            "data",
        ]);
        let raw = fs::read(work.path("good.uha")).unwrap();
        let h = Header::parse(&raw).unwrap();
        let size = h.packed_size as usize;
        let mut damaged = raw.clone();
        damaged[39 + size / 2] ^= 0xff;
        let mut variants: Vec<_> = [0, 3, 38, 39, 39 + size - 1, raw.len() - 1]
            .iter()
            .map(|&n| raw[..n].to_vec())
            .collect();
        variants.push(damaged);
        for body in variants {
            work.write("bad.uha", body);
            let out = work.fails(&["t", "-d0", "bad.uha"]);
            let err = String::from_utf8_lossy(&out.stderr);
            assert!(!err.contains("Sanitizer"));
            assert!(!err.contains("runtime error:"));
            assert!(!err.contains("panicked"));
        }
    }
}
