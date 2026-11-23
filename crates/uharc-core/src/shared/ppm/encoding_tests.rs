use super::{
    block_length::BlockLength,
    scoring::{ClassScorer, ScoreInput},
    text,
};
#[test]
fn frozen_text_block_boundaries_and_class_costs() {
    let root = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("../../tests/fixtures/rust-native/ppm");
    let mut scorer = ClassScorer::default();
    scorer.prepare().unwrap();
    for name in [
        "solid-mx",
        "pattern-alphabet-mx",
        "pattern-noise-mx",
        "pattern-mixed-mx",
        "source-input-mx",
        "media-wav8-mx-on",
        "media-wav16-mx-on",
        "mozilla-prefix-630000",
    ] {
        let input = std::fs::read(root.join(format!("{name}.input"))).unwrap();
        let expected =
            std::fs::read_to_string(root.join(format!("{name}.encoding-models"))).unwrap();
        let mut block = BlockLength::default();
        let mut symbols = Vec::new();
        for line in expected.lines() {
            let mut fields = line.split_whitespace();
            let kind = fields.next().unwrap();
            let values: Vec<u64> = fields.map(|s| s.parse().unwrap()).collect();
            match kind {
                "bc" => assert_eq!(
                    u64::from(text::raw_bytes(&input)),
                    values[0],
                    "{name} classification"
                ),
                "cost" => {
                    let value = scorer
                        .candidate(
                            &ScoreInput {
                                raw: &input,
                                start: 0,
                                length: input.len().min(0x3100),
                                payload: None,
                                initial_context: 0,
                                previous_context: 0,
                                direction: false,
                                model: None,
                            },
                            values[0] as usize,
                            u32::MAX.into(),
                            true,
                        )
                        .unwrap();
                    assert_eq!(value, values[1], "{name} class {}", values[0]);
                }
                "selected" => {
                    let (class, cost) = scorer.select(&input, input.len().min(0x3100), 0).unwrap();
                    assert_eq!(
                        (class as u64, cost),
                        (values[0], values[1]),
                        "{name} selected class"
                    );
                }
                "block" => {
                    let start = values[0] as usize * 256;
                    let bytes = input.get(start..).unwrap_or(&[]);
                    block.roll();
                    let length = block.scan(&bytes[..bytes.len().min(0x3100)]);
                    assert_eq!(length as u64, values[1], "{name} block {start}");
                    assert_eq!(
                        block.totals.map(u64::from),
                        values[2..],
                        "{name} block statistics"
                    );
                }
                "symbols" => {
                    let end = match values[0] {
                        0 => 0,
                        1 => input.len() / 2,
                        _ => input.len(),
                    };
                    text::symbols(&input, end, &mut symbols).unwrap();
                    let hash = symbols.iter().fold(1469598103934665603u64, |hash, &b| {
                        (hash ^ u64::from(b)).wrapping_mul(1099511628211)
                    });
                    assert_eq!(
                        (symbols.len() as u64, hash),
                        (values[1], values[2]),
                        "{name} symbols through {end}"
                    );
                }
                _ => panic!("unknown reference row {kind}"),
            }
        }
    }
}
