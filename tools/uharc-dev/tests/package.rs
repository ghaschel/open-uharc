use std::{fs, path::Path};
use uharc_dev::{
    package::{self, Entry},
    paths::Scratch,
};

#[test]
fn containers_have_reproducible_content_permissions_and_checksums() {
    let entries = [
        Entry {
            name: "uharc".into(),
            data: b"binary\0bytes".to_vec(),
            mode: 0o755,
        },
        Entry {
            name: "README.md".into(),
            data: b"docs\n".to_vec(),
            mode: 0o644,
        },
    ];
    let tar = package::tar(&entries).unwrap();
    assert_eq!(&tar[..6], b"uharc\0");
    assert_eq!(&tar[100..108], b"0000755\0");
    assert_eq!(&tar[512..524], b"binary\0bytes");
    assert_eq!(&tar[1124..1132], b"0000644\0");
    assert!(tar[2048..].iter().all(|&b| b == 0));
    for header in [&tar[..512], &tar[1024..1536]] {
        let expected =
            u64::from_str_radix(std::str::from_utf8(&header[148..154]).unwrap(), 8).unwrap();
        let actual: u64 = header
            .iter()
            .enumerate()
            .map(|(i, &b)| {
                if (148..156).contains(&i) {
                    32
                } else {
                    u64::from(b)
                }
            })
            .sum();
        assert_eq!(expected, actual);
    }
    let gz = package::gzip(&tar);
    assert_eq!(gz, package::gzip(&tar));
    assert_eq!(
        miniz_oxide::inflate::decompress_to_vec(&gz[10..gz.len() - 8]).unwrap(),
        tar
    );
    let zip = package::zip(&entries).unwrap();
    assert_eq!(&zip[..4], b"PK\x03\x04");
    assert_eq!(&zip[zip.len() - 22..zip.len() - 18], b"PK\x05\x06");
    assert_eq!(
        u16::from_le_bytes(zip[zip.len() - 12..zip.len() - 10].try_into().unwrap()),
        2
    );
    assert_eq!(zip, package::zip(&entries).unwrap());
    let ar = package::ar(&[Entry {
        name: "debian-binary".into(),
        data: b"2.0\n".to_vec(),
        mode: 0o644,
    }])
    .unwrap();
    assert_eq!(&ar[..8], b"!<arch>\n");
    assert_eq!(&ar[68..], b"2.0\n");
    assert!(
        package::tar(&[Entry {
            name: "../escape".into(),
            data: vec![],
            mode: 0o644
        }])
        .is_err()
    );
}

#[test]
fn target_names_and_binary_architectures_must_agree() {
    let arm = [0xcf, 0xfa, 0xed, 0xfe, 12, 0, 0, 1];
    package::verify_binary(&arm, "aarch64-apple-darwin").unwrap();
    assert!(package::verify_binary(&arm, "x86_64-apple-darwin").is_err());
    assert!(package::target_info("x86_64-pc-windows-gnu").is_err());
    for data in [&[][..], &[0x4d, 0x5a], &[0xff; 64]] {
        assert!(package::verify_binary(data, "x86_64-pc-windows-msvc").is_err());
    }
    assert_eq!(
        package::target_info("x86_64-unknown-linux-gnu").unwrap(),
        ("linux-x86_64", "amd64")
    );
}

#[test]
fn packaging_has_explicit_members_and_never_replaces_an_existing_output() {
    let work = Scratch::new("uha-package").unwrap();
    let root = Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("../..")
        .canonicalize()
        .unwrap();
    let binary = work.path().join("linux");
    let mut elf = vec![0; 64];
    elf[..6].copy_from_slice(b"\x7fELF\x02\x01");
    elf[18] = 62;
    fs::write(&binary, elf).unwrap();
    let options = package::Options {
        root,
        binary: Some(binary),
        target: Some("x86_64-unknown-linux-gnu".into()),
        version: "0.6b.1".into(),
        output: work.path().join("out"),
        deb_depends: Some("libc6 (>= 2.28), libgcc-s1".into()),
    };
    assert!(package::run(&options).unwrap());
    let report: serde_json::Value =
        serde_json::from_slice(&fs::read(options.output.join("package.json")).unwrap()).unwrap();
    assert_eq!(report["members"].as_array().unwrap().len(), 4);
    assert_eq!(report["assets"].as_object().unwrap().len(), 2);
    assert!(options.output.join("uharc_0.6b.1_amd64.deb").exists());
    assert!(
        options
            .output
            .join("uharc-v0.6b.1-linux-x86_64.tar.gz")
            .exists()
    );
    assert!(package::run(&options).is_err());
}
