use uharc_core::shared::ppm::PpmModel;
fn signature(model: &PpmModel, ctx: usize) -> u64 {
    let (frequency, cumulative, weights) = model.context_row(ctx).unwrap();
    let mut hash = 14695981039346656037u64;
    let mut feed = |value: u32| {
        for byte in value.to_le_bytes() {
            hash ^= u64::from(byte);
            hash = hash.wrapping_mul(1099511628211);
        }
    };
    for (&f, &c) in frequency.iter().zip(cumulative) {
        feed(f.into());
        feed(c.into());
    }
    for weight in weights {
        feed(weight);
    }
    hash
}
#[test]
fn frozen_context_updates_and_rescaling_match() {
    let mut model = PpmModel::new();
    model.prepare(24).unwrap();
    let mut expected = include_str!("../../../tests/fixtures/rust-native/ppm/state.tsv").lines();
    for raw in [false, true] {
        model.reset_block(raw).unwrap();
        for ctx in [0, 0x201, 0x209, 0x2f9] {
            for step in 0..=20000 {
                if step != 0 {
                    let symbol = if step % 7 == 0 {
                        ((step * 137) >> 5) & 255
                    } else {
                        step & 3
                    };
                    model.update_entry(ctx, symbol as u8, ctx).unwrap();
                }
                if step < 10 || step % 1000 == 0 {
                    let line = expected.next().unwrap();
                    let fields: Vec<_> = line.split_whitespace().collect();
                    assert_eq!(fields[0].parse::<u8>().unwrap(), u8::from(raw));
                    assert_eq!(fields[1].parse::<usize>().unwrap(), ctx);
                    assert_eq!(fields[2].parse::<usize>().unwrap(), step);
                    assert_eq!(
                        signature(&model, ctx),
                        u64::from_str_radix(fields[3], 16).unwrap(),
                        "{line}"
                    );
                }
            }
        }
    }
    assert!(expected.next().is_none());
}
#[test]
fn independent_models_reset_after_errors() {
    std::thread::scope(|scope| {
        for order in [24, 28, 39] {
            scope.spawn(move || {
                let mut model = PpmModel::new();
                assert!(model.prepare(23).is_err());
                model.prepare(order).unwrap();
                model.reset_block(false).unwrap();
                let initial = signature(&model, 0);
                model.update_entry(0, 42, 0).unwrap();
                assert_ne!(initial, signature(&model, 0));
                assert!(model.update_entry(1024, 0, 0).is_err());
                model.prepare(order).unwrap();
                model.reset_block(false).unwrap();
                assert_eq!(initial, signature(&model, 0));
            });
        }
    });
}
