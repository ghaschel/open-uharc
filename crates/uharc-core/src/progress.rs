//! Typed progress events; rendering and operation scheduling belong to callers.

use crate::options::CompressionMode;

/// A phase of one operation. Display labels are chosen by the UI, not codecs.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Stage {
    ReadingFiles,
    ReadingArchive,
    Storing,
    Analysing { mode: CompressionMode, pass: u32 },
    Compressing(CompressionMode),
    Decompressing,
    WritingMetadata,
    WritingArchive,
}

/// A coarse progress checkpoint, delivered synchronously to this operation's
/// sink. Counts are scoped to the stage and can restart on a stage/pass change.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ProgressEvent {
    pub stage: Stage,
    pub completed: u64,
    /// `None` means unknown; `Some(0)` is a known empty stage.
    pub total: Option<u64>,
    /// Known packed bytes so far. Producers retain the last known count when a
    /// phase cannot provide a new one; this API has no numeric unknown sentinel.
    pub packed: u64,
}

/// Consume an event without retaining a borrow of codec-owned buffers.
///
/// Emit at coarse checkpoints, not for each byte/symbol. This trait does not
/// register a callback globally, serialize operations, or provide pause/reset
/// state; the operation controller introduced in Task 3 owns that behavior.
pub trait ProgressSink {
    fn update(&mut self, event: ProgressEvent);
}

/// A sink for callers that do not request progress reporting.
#[derive(Debug, Default, Clone, Copy)]
pub struct NoProgress;

impl ProgressSink for NoProgress {
    fn update(&mut self, _event: ProgressEvent) {}
}

/// Progress state owned by one operation. Paused events are discarded, not
/// replayed later: internal metadata/analysis must not overwrite visible work.
pub struct ProgressController<S> {
    sink: S,
    pause_depth: usize,
    last: Option<ProgressEvent>,
}

impl<S: ProgressSink> ProgressController<S> {
    pub fn new(sink: S) -> Self {
        Self {
            sink,
            pause_depth: 0,
            last: None,
        }
    }

    pub fn pause(&mut self) {
        self.pause_depth = self.pause_depth.saturating_add(1);
    }

    pub fn resume(&mut self) {
        self.pause_depth = self.pause_depth.saturating_sub(1);
    }

    pub fn last_event(&self) -> Option<ProgressEvent> {
        self.last
    }

    /// Start another independent job with the same sink. No counters or pause
    /// state from the previous job survive this explicit reset.
    pub fn reset(&mut self) {
        self.pause_depth = 0;
        self.last = None;
    }

    pub fn into_sink(self) -> S {
        self.sink
    }

    /// Adapt a producer whose packed count is temporarily unavailable.
    pub fn report(
        &mut self,
        stage: Stage,
        completed: u64,
        total: Option<u64>,
        packed: Option<u64>,
    ) {
        if self.pause_depth != 0 {
            return;
        }
        self.update(ProgressEvent {
            stage,
            completed,
            total,
            packed: packed.unwrap_or_else(|| self.last.map_or(0, |e| e.packed)),
        });
    }
}

impl<S: ProgressSink> ProgressSink for ProgressController<S> {
    fn update(&mut self, event: ProgressEvent) {
        if self.pause_depth == 0 {
            self.last = Some(event);
            self.sink.update(event);
        }
    }
}

impl<F: FnMut(ProgressEvent)> ProgressSink for F {
    fn update(&mut self, event: ProgressEvent) {
        self(event);
    }
}
