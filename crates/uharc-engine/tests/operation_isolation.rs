//! Independent jobs share no codec, option, password, error or progress state.
use std::{io::Cursor, sync::Barrier};
use uharc_core::{
    options::{CompressionMode, DictionarySetting, DictionarySize, EncoderOptions},
    progress::{NoProgress, ProgressEvent, ProgressSink, Stage},
};
use uharc_engine::archive::{
    ArchiveReader, ArchiveWriter, Header, MemberInput, ReadOptions, WriterOptions,
};
const MODES: [CompressionMode; 8] = [
    CompressionMode::Store,
    CompressionMode::Rle,
    CompressionMode::Lz78,
    CompressionMode::Lzp,
    CompressionMode::Ppm,
    CompressionMode::Alz1,
    CompressionMode::Alz2,
    CompressionMode::Alz3,
];
fn options(index: usize) -> WriterOptions {
    WriterOptions {
        encoder: EncoderOptions {
            mode: MODES[index],
            dictionary: DictionarySetting::Limit(
                DictionarySize::from_kib(if index.is_multiple_of(2) { 32 } else { 128 }).unwrap(),
            ),
            multimedia: index.is_multiple_of(2),
        },
        password: Some(format!("job-{index}").into_bytes()),
        encrypt_headers: index.is_multiple_of(2),
        ..Default::default()
    }
}
fn encode(data: &[u8], options: WriterOptions, progress: &mut dyn ProgressSink) -> Vec<u8> {
    let split = data.len() / 3;
    let member = |name, data| MemberInput {
        name,
        data,
        modified: Default::default(),
        command_rank: 0,
        dos_attributes: 0x20,
    };
    ArchiveWriter::new(Cursor::new(Vec::new()), options)
        .unwrap()
        .write(
            &[
                member(b"one.bin", &data[..split]),
                member(b"two.bin", &data[split..]),
            ],
            None,
            progress,
        )
        .unwrap()
        .into_inner()
}
fn reader(bytes: &[u8], options: &WriterOptions) -> ArchiveReader<Cursor<Vec<u8>>> {
    ArchiveReader::new(
        Cursor::new(bytes.to_vec()),
        ReadOptions {
            password: options.password.clone(),
            ..Default::default()
        },
    )
    .unwrap()
}
#[test]
fn sequential_interleaved_concurrent_and_reentrant_jobs() {
    let data: Vec<u8> = (0..8193).map(|i| (i / 113 + i % 97) as u8).collect();
    let expected: Vec<_> = (0..8)
        .map(|i| encode(&data, options(i), &mut NoProgress))
        .collect();
    // Reverse execution order, with a failed operation between every successful job.
    for i in (0..8).rev() {
        let mut broken = expected[i].clone();
        broken[37] ^= 1;
        assert!(ArchiveReader::new(Cursor::new(broken), ReadOptions::default()).is_err());
        assert_eq!(encode(&data, options(i), &mut NoProgress), expected[i]);
    }
    let mut a = reader(&expected[3], &options(3));
    let mut b = reader(&expected[4], &options(4));
    for index in [1, 0, 1, 0] {
        let range = if index == 0 {
            0..data.len() / 3
        } else {
            data.len() / 3..data.len()
        };
        assert_eq!(
            a.member(index, &mut NoProgress).unwrap(),
            &data[range.clone()]
        );
        assert_eq!(b.member(index, &mut NoProgress).unwrap(), &data[range]);
    }
    let barrier = Barrier::new(8);
    std::thread::scope(|scope| {
        for (i, expected) in expected.iter().enumerate() {
            let (data, barrier) = (&data, &barrier);
            scope.spawn(move || {
                barrier.wait();
                let mut events = Vec::new();
                let actual = encode(data, options(i), &mut |e| events.push(e));
                assert_eq!(actual, *expected);
                assert_eq!(
                    reader(&actual, &options(i))
                        .decode(&mut NoProgress)
                        .unwrap(),
                    *data
                );
                let wrong = ReadOptions {
                    password: Some(b"wrong".to_vec()),
                    ..Default::default()
                };
                let result = ArchiveReader::new(Cursor::new(actual), wrong);
                assert!(result.is_err() || result.unwrap().decode(&mut NoProgress).is_err());
                assert!(
                    events
                        .iter()
                        .filter_map(|e| if let Stage::Compressing(m) = e.stage {
                            Some(m)
                        } else {
                            None
                        })
                        .all(|m| m == MODES[i])
                );
                assert_eq!(events.last().unwrap().stage, Stage::WritingArchive);
            });
        }
    });
    // Nested encoding from a progress callback would corrupt the former globals.
    let mut nested = None;
    let mut sink = |_: ProgressEvent| {
        if nested.is_none() {
            nested = Some(encode(&data, options(4), &mut NoProgress));
        }
    };
    assert_eq!(encode(&data, options(6), &mut sink), expected[6]);
    assert_eq!(nested.unwrap(), expected[4]);
}
#[test]
fn all_mode_progress_preserves_payloads_and_complete_phase_accounting() {
    let size = 3 * 65536 + 71;
    let data: Vec<_> = (0..size)
        .map(|i| ((i / 113 + i % 97) & 255) as u8)
        .collect();
    for (index, mode) in MODES.into_iter().enumerate() {
        let mut opts = options(index);
        opts.password = None;
        let reference = encode(&data, opts.clone(), &mut NoProgress);
        let mut events: Vec<ProgressEvent> = Vec::new();
        let actual = encode(&data, opts, &mut |e| events.push(e));
        assert_eq!(actual, reference);
        let stage = if mode == CompressionMode::Store {
            Stage::Storing
        } else {
            Stage::Compressing(mode)
        };
        let payload: Vec<_> = events.iter().filter(|e| e.stage == stage).collect();
        assert!(payload.len() >= 3, "{mode:?}");
        assert_eq!(payload[0].completed, 0);
        assert_eq!(payload.last().unwrap().completed, size as u64);
        assert!(
            payload
                .iter()
                .any(|e| e.completed > 0 && e.completed < size as u64)
        );
        assert!(payload.iter().all(|e| e.total == Some(size as u64)));
        assert!(
            payload
                .windows(2)
                .all(|w| w[0].completed <= w[1].completed && w[0].packed <= w[1].packed)
        );
        assert_eq!(
            payload.last().unwrap().packed,
            Header::parse(&actual).unwrap().packed_size as u64
        );
        for phase in events.split_inclusive(|e| e.total == Some(e.completed)) {
            for pair in phase.windows(2) {
                if pair[0].stage == pair[1].stage {
                    assert!(pair[0].completed <= pair[1].completed);
                    assert_eq!(pair[0].total, pair[1].total);
                }
            }
        }
    }
    for mode in [CompressionMode::Rle, CompressionMode::Lz78] {
        let mut opts = WriterOptions::default();
        opts.encoder.mode = mode;
        let run = vec![b'x'; size];
        let mut events: Vec<ProgressEvent> = Vec::new();
        let reference = encode(&run, opts.clone(), &mut NoProgress);
        assert_eq!(encode(&run, opts, &mut |e| events.push(e)), reference);
        assert!(events.iter().any(|e| e.stage == Stage::Compressing(mode)
            && e.completed > 0
            && e.completed < size as u64));
    }
}
