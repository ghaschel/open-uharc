use std::{
    cell::Cell,
    io::{self, Cursor, Seek, SeekFrom, Write},
    path::Path,
    rc::Rc,
};
use uharc_core::{
    options::{CompressionMode, EncoderOptions},
    progress::{NoProgress, Stage},
};
use uharc_engine::{archive::*, metadata::format::Metadata};
fn fixture(name: &str) -> Vec<u8> {
    std::fs::read(
        Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../tests/fixtures/rust-native/archive")
            .join(name),
    )
    .unwrap()
}
#[test]
fn twenty_independent_name_layout_order_attribute_and_empty_archives() {
    for (mode, paths) in [
        PathMode::Canonical,
        PathMode::Strip,
        PathMode::Relative,
        PathMode::Full,
        PathMode::Explicit,
    ]
    .into_iter()
    .enumerate()
    {
        for provenance in 0..2 {
            for empty in 0..2 {
                let expected = fixture(&format!("writer-{mode}-{provenance}-{empty}.uha"));
                let header = Header::parse(&expected).unwrap();
                let members = [
                    MemberInput {
                        name: b"a/c",
                        data: if empty != 0 { &[] } else { &[1, 2, 3] },
                        modified: DosTimestamp::default(),
                        command_rank: 2,
                        dos_attributes: 0,
                    },
                    MemberInput {
                        name: b"z/a",
                        data: &[],
                        modified: DosTimestamp::default(),
                        command_rank: 0,
                        dos_attributes: 0x21,
                    },
                    MemberInput {
                        name: b"z/b",
                        data: if empty != 0 { &[] } else { &[4, 0, 5, 6] },
                        modified: DosTimestamp::default(),
                        command_rank: 1,
                        dos_attributes: 0x22,
                    },
                ];
                let options = WriterOptions {
                    paths,
                    created: DosTimestamp::from_packed(header.created),
                    directories: (provenance != 0).then(|| DirectoryLayout {
                        directories: vec![
                            b"z/".to_vec(),
                            b"a/".to_vec(),
                            b"z/".to_vec(),
                            b"empty/".to_vec(),
                        ],
                        member_directories: vec![2, 0, 1],
                    }),
                    encoder: EncoderOptions {
                        mode: CompressionMode::Store,
                        ..Default::default()
                    },
                    ..Default::default()
                };
                assert_eq!(
                    encode_archive(&members, &options, None, &mut NoProgress).unwrap(),
                    expected
                );
                let out = ArchiveWriter::new(Cursor::new(Vec::new()), options)
                    .unwrap()
                    .write(&members, None, &mut NoProgress)
                    .unwrap()
                    .into_inner();
                assert_eq!(
                    out, expected,
                    "mode={mode} provenance={provenance} empty={empty}"
                );
                let mut reader =
                    ArchiveReader::new(Cursor::new(out), ReadOptions::default()).unwrap();
                reader.decode(&mut NoProgress).unwrap();
            }
        }
    }
}
#[test]
fn independent_metadata_serialization_and_encrypted_archive_bytes() {
    let reader = ArchiveReader::new(
        Cursor::new(fixture("metadata-0.uha")),
        ReadOptions::default(),
    )
    .unwrap();
    let metadata = reader.metadata();
    assert_eq!(
        metadata.serialize_body().unwrap(),
        fixture("metadata-body.bin")
    );
    for i in 0..4 {
        let core = fixture(&format!("core-{i}.uha"));
        let header = Header::parse(&core).unwrap();
        let password = (i != 0).then(|| b"secret".to_vec());
        assert_eq!(
            metadata.append(core.clone(), password.as_deref()).unwrap(),
            fixture(&format!("metadata-{i}.uha"))
        );
        if i == 3 {
            continue;
        } // SFX prefix is independently covered by metadata append.
        let input: Vec<_> = reader
            .members()
            .iter()
            .enumerate()
            .map(|(i, m)| MemberInput {
                name: &m.name,
                data: &[0, 1, 2, 255],
                modified: DosTimestamp {
                    time: m.dos_time,
                    date: m.dos_date,
                },
                command_rank: i as u32,
                dos_attributes: m.dos_attributes,
            })
            .collect();
        let options = WriterOptions {
            paths: PathMode::Relative,
            password,
            encrypt_headers: i == 1,
            created: DosTimestamp::from_packed(header.created),
            encoder: EncoderOptions {
                mode: CompressionMode::Store,
                ..Default::default()
            },
            ..Default::default()
        };
        assert_eq!(
            encode_archive(&input, &options, Some(metadata), &mut NoProgress).unwrap(),
            fixture(&format!("metadata-{i}.uha"))
        );
        let out = ArchiveWriter::new(Cursor::new(Vec::new()), options)
            .unwrap()
            .write(&input, Some(metadata), &mut NoProgress)
            .unwrap()
            .into_inner();
        assert_eq!(
            out,
            fixture(&format!("metadata-{i}.uha")),
            "encrypted framing {i}"
        );
    }
    for i in 0..2 {
        let expected = fixture(&format!("empty-{i}.uha"));
        let password = (i != 0).then(|| b"directory password".to_vec());
        let m = Metadata::read(
            &expected,
            &Header::parse(&expected).unwrap(),
            password.as_deref(),
        )
        .unwrap();
        assert_eq!(
            encode_archive(
                &[],
                &WriterOptions {
                    password: password.clone(),
                    ..Default::default()
                },
                Some(&m),
                &mut NoProgress,
            )
            .unwrap(),
            expected
        );
        let out = ArchiveWriter::new(
            Cursor::new(Vec::new()),
            WriterOptions {
                password,
                ..Default::default()
            },
        )
        .unwrap()
        .write(&[], Some(&m), &mut NoProgress)
        .unwrap()
        .into_inner();
        assert_eq!(out, expected);
    }
}
#[test]
fn all_modes_solid_boundaries_passwords_empty_members_and_final_progress() {
    let data = b"first text member\n".repeat(400);
    let data2: Vec<u8> = (0..4096).map(|i| (i * 37) as u8).collect();
    for mode in [
        CompressionMode::Store,
        CompressionMode::Rle,
        CompressionMode::Lz78,
        CompressionMode::Lzp,
        CompressionMode::Ppm,
        CompressionMode::Alz1,
        CompressionMode::Alz2,
        CompressionMode::Alz3,
    ] {
        let members = [
            MemberInput {
                name: b"first",
                data: &data,
                modified: DosTimestamp::default(),
                command_rank: 0,
                dos_attributes: 0x20,
            },
            MemberInput {
                name: b"empty",
                data: &[],
                modified: DosTimestamp::default(),
                command_rank: 1,
                dos_attributes: 0x20,
            },
            MemberInput {
                name: b"last",
                data: &data2,
                modified: DosTimestamp::default(),
                command_rank: 2,
                dos_attributes: 0x20,
            },
        ];
        let mut events = Vec::new();
        let options = WriterOptions {
            password: Some(b"separate password".to_vec()),
            encoder: EncoderOptions {
                mode,
                ..Default::default()
            },
            ..Default::default()
        };
        let out = ArchiveWriter::new(Cursor::new(Vec::new()), options)
            .unwrap()
            .write(&members, None, &mut |e| events.push(e))
            .unwrap()
            .into_inner();
        let last = events.last().unwrap();
        assert_eq!(last.stage, Stage::WritingArchive);
        assert_eq!(last.completed, out.len() as u64);
        assert_eq!(last.total, Some(out.len() as u64));
        let mut reader = ArchiveReader::new(
            Cursor::new(out),
            ReadOptions {
                password: Some(b"separate password".to_vec()),
                ..Default::default()
            },
        )
        .unwrap();
        assert_eq!(reader.member(0, &mut NoProgress).unwrap(), data, "{mode:?}");
        assert!(reader.member(1, &mut NoProgress).unwrap().is_empty());
        assert_eq!(reader.member(2, &mut NoProgress).unwrap(), data2);
    }
}
#[test]
fn write_seek_flush_and_validation_failures_propagate() {
    struct Fail {
        cursor: Cursor<Vec<u8>>,
        remaining: usize,
        flush: bool,
        seek: bool,
    }
    impl Write for Fail {
        fn write(&mut self, b: &[u8]) -> io::Result<usize> {
            if self.remaining == 0 {
                return Err(io::ErrorKind::StorageFull.into());
            }
            let n = b.len().min(self.remaining);
            self.remaining -= n;
            self.cursor.write(&b[..n])
        }
        fn flush(&mut self) -> io::Result<()> {
            if self.flush {
                Err(io::ErrorKind::Other.into())
            } else {
                Ok(())
            }
        }
    }
    impl Seek for Fail {
        fn seek(&mut self, pos: SeekFrom) -> io::Result<u64> {
            if self.seek {
                Err(io::ErrorKind::Other.into())
            } else {
                self.cursor.seek(pos)
            }
        }
    }
    let member = MemberInput {
        name: b"one",
        data: b"data",
        modified: DosTimestamp::default(),
        command_rank: 0,
        dos_attributes: 0x20,
    };
    for remaining in [0, 10, 50] {
        let target = Fail {
            cursor: Cursor::new(Vec::new()),
            remaining,
            flush: false,
            seek: false,
        };
        assert!(
            matches!(ArchiveWriter::new(target,WriterOptions::default()).unwrap().write(&[member],None,&mut NoProgress),Err(ArchiveError::Io(e)) if e.kind()==io::ErrorKind::StorageFull)
        );
    }
    let target = Fail {
        cursor: Cursor::new(Vec::new()),
        remaining: usize::MAX,
        flush: true,
        seek: false,
    };
    assert!(matches!(
        ArchiveWriter::new(target, WriterOptions::default())
            .unwrap()
            .write(&[member], None, &mut NoProgress),
        Err(ArchiveError::Io(_))
    ));
    let target = Fail {
        cursor: Cursor::new(Vec::new()),
        remaining: usize::MAX,
        flush: false,
        seek: true,
    };
    assert!(matches!(
        ArchiveWriter::new(target, WriterOptions::default()),
        Err(ArchiveError::Io(_))
    ));
    assert!(ArchiveWriter::new(Cursor::new(vec![0]), WriterOptions::default()).is_err());
    let bad_name = vec![b'x'; 256];
    let bad = MemberInput {
        name: &bad_name,
        ..member
    };
    assert!(
        ArchiveWriter::new(Cursor::new(Vec::new()), WriterOptions::default())
            .unwrap()
            .write(&[bad], None, &mut NoProgress)
            .is_err()
    );
    let options = WriterOptions {
        directories: Some(DirectoryLayout {
            directories: vec![b"bad/".to_vec()],
            member_directories: vec![1],
        }),
        paths: PathMode::Relative,
        ..Default::default()
    };
    assert!(
        ArchiveWriter::new(Cursor::new(Vec::new()), options)
            .unwrap()
            .write(&[member], None, &mut NoProgress)
            .is_err()
    );
}

#[test]
fn invalid_metadata_never_reaches_the_destination() {
    struct Observe(Rc<Cell<usize>>);
    impl Write for Observe {
        fn write(&mut self, bytes: &[u8]) -> io::Result<usize> {
            self.0.set(self.0.get() + bytes.len());
            Ok(bytes.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }
    impl Seek for Observe {
        fn seek(&mut self, _: SeekFrom) -> io::Result<u64> {
            Ok(0)
        }
    }
    let reader = ArchiveReader::new(
        Cursor::new(fixture("metadata-0.uha")),
        ReadOptions::default(),
    )
    .unwrap();
    let members: Vec<_> = reader
        .members()
        .iter()
        .enumerate()
        .map(|(i, m)| MemberInput {
            name: &m.name,
            data: &[0, 1, 2, 255],
            modified: DosTimestamp::default(),
            command_rank: i as u32,
            dos_attributes: m.dos_attributes,
        })
        .collect();
    for encryption in 0..3 {
        let options = WriterOptions {
            paths: PathMode::Relative,
            password: (encryption != 0).then(|| b"secret".to_vec()),
            encrypt_headers: encryption == 2,
            encoder: EncoderOptions {
                mode: CompressionMode::Store,
                ..Default::default()
            },
            ..Default::default()
        };
        for case in 0..4 {
            let mut metadata = reader.metadata().clone();
            match case {
                0 => metadata.records[1].path = b"wrong".to_vec(),
                1 => metadata.records[1].member_index = Some(1),
                2 => metadata.records.truncate(1),
                _ => metadata.records[2].link_target = b"app/current".to_vec(),
            }
            assert!(encode_archive(&members, &options, Some(&metadata), &mut NoProgress).is_err());
            let written = Rc::new(Cell::new(0));
            assert!(
                ArchiveWriter::new(Observe(written.clone()), options.clone())
                    .unwrap()
                    .write(&members, Some(&metadata), &mut NoProgress)
                    .is_err()
            );
            assert_eq!(written.get(), 0, "encryption={encryption} case={case}");
        }
    }
    assert!(encode_archive(&[], &WriterOptions::default(), None, &mut NoProgress).is_err());
}
