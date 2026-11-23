//! Borrowed services for one encode/decode operation.
//!
//! Contexts own no buffers, models or global registrations. The caller keeps
//! options and the exclusively borrowed progress sink alive for the call. Codec
//! instances own their models and scratch storage. Reset those instances between
//! independent jobs, preserving each codec's continuation rules within a solid
//! stream; creating a context alone does not reset a model.
//!
//! These interfaces coexist with the translated engine during migration. They
//! do not make that engine's existing global state safe for concurrent calls.

use crate::{
    options::{DecoderOptions, EncoderOptions},
    progress::ProgressSink,
};

pub struct EncodeContext<'a> {
    pub options: &'a EncoderOptions,
    pub progress: &'a mut dyn ProgressSink,
}

pub struct DecodeContext<'a> {
    pub options: &'a DecoderOptions,
    pub progress: &'a mut dyn ProgressSink,
}
