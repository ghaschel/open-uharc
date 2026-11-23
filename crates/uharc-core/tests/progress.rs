use uharc_core::{
    options::CompressionMode,
    progress::{ProgressController, Stage},
};
#[test]
fn progress_controllers_are_independent_and_reset_completely() {
    let mut a_events = Vec::new();
    let mut b_events = Vec::new();
    let mut a = ProgressController::new(|e| a_events.push(e));
    let mut b = ProgressController::new(|e| b_events.push(e));
    let stage = Stage::Compressing(CompressionMode::Rle);
    a.report(stage, 5, Some(10), Some(3));
    a.pause();
    a.pause();
    b.report(stage, 7, None, Some(4));
    a.report(stage, 9, Some(10), Some(8));
    a.resume();
    a.report(stage, 9, Some(10), None);
    a.resume();
    a.report(stage, 10, Some(10), None);
    assert_eq!(a.last_event().unwrap().packed, 3);
    assert_eq!(b.last_event().unwrap().total, None);
    a.pause();
    a.reset();
    a.report(stage, 0, Some(0), None);
    assert_eq!(a.last_event().unwrap().packed, 0);
    assert_eq!(a_events.len(), 3);
    assert_eq!(b_events.len(), 1);
}

#[test]
fn typed_operations_keep_distinct_options_events_and_empty_completion() {
    use uharc_core::{
        context::EncodeContext,
        encoders::{lz78::Lz78Encoder, rle},
        options::{DictionarySetting, DictionarySize, EncoderOptions},
    };
    let input = vec![19; 200000];
    let mut a_events = Vec::new();
    let mut b_events = Vec::new();
    let a_options = EncoderOptions {
        mode: CompressionMode::Rle,
        ..Default::default()
    };
    let b_options = EncoderOptions {
        mode: CompressionMode::Lz78,
        dictionary: DictionarySetting::Limit(DictionarySize::from_kib(1).unwrap()),
        multimedia: false,
    };
    let mut a = ProgressController::new(|e| a_events.push(e));
    let mut b = ProgressController::new(|e| b_events.push(e));
    let plain = rle::encode(&input).unwrap();
    a.pause();
    let packed = Lz78Encoder::new()
        .encode(
            &input,
            &mut EncodeContext {
                options: &b_options,
                progress: &mut b,
            },
        )
        .unwrap();
    assert!(a.last_event().is_none());
    assert_eq!(b.last_event().unwrap().packed, packed.len() as u64);
    a.resume();
    assert_eq!(
        rle::encode_with_context(
            &input,
            &mut EncodeContext {
                options: &a_options,
                progress: &mut a
            }
        )
        .unwrap(),
        plain
    );
    assert_eq!(a.last_event().unwrap().completed, input.len() as u64);
    assert_eq!(
        b_options.codec_order(input.len() as u64).unwrap().value(),
        2
    );
    a.reset();
    rle::encode_with_context(
        &[],
        &mut EncodeContext {
            options: &a_options,
            progress: &mut a,
        },
    )
    .unwrap();
    assert_eq!(a.last_event().unwrap().total, Some(0));
    assert!(
        a_events
            .iter()
            .all(|e| e.stage == Stage::Compressing(CompressionMode::Rle))
    );
    assert!(
        b_events
            .iter()
            .all(|e| e.stage == Stage::Compressing(CompressionMode::Lz78))
    );
    assert!(
        b_events
            .iter()
            .any(|e| e.completed > 0 && e.completed < input.len() as u64)
    );
}
