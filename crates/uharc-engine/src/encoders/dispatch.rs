//! Solid assembly and reversible filters over owned Rust buffers.
#![forbid(unsafe_code)]
#![warn(clippy::all)]
use crate::archive::{ArchiveError, MemberInput};
use uharc_core::{
    context::EncodeContext,
    encoders::*,
    options::{CodecOrder, CompressionMode, EncoderOptions},
    progress::{NoProgress, ProgressEvent, ProgressSink, Stage},
    shared::filter::{FilterOptions, forward_filter},
};
pub(crate) fn encode_payload(
    members: &[MemberInput<'_>],
    options: &EncoderOptions,
    progress: &mut dyn ProgressSink,
) -> Result<Vec<u8>, ArchiveError> {
    let total = members
        .iter()
        .try_fold(0u64, |n, m| n.checked_add(m.data.len() as u64))
        .ok_or(ArchiveError::LimitExceeded("payload size"))?;
    let descriptor = options.decoder_options(total)?;
    if total == 0 {
        return Ok(Vec::new());
    }
    let mut plain = Vec::new();
    plain.try_reserve_exact(total as usize)?;
    let mut ends = Vec::new();
    ends.try_reserve_exact(members.len())?;
    if options.mode == CompressionMode::Store {
        progress.update(ProgressEvent {
            stage: Stage::Storing,
            completed: 0,
            total: Some(total),
            packed: 0,
        });
    }
    for member in members {
        if options.mode == CompressionMode::Store {
            for chunk in member.data.chunks(65536) {
                plain.extend_from_slice(chunk);
                progress.update(ProgressEvent {
                    stage: Stage::Storing,
                    completed: plain.len() as u64,
                    total: Some(total),
                    packed: plain.len() as u64,
                });
            }
        } else {
            plain.extend_from_slice(member.data);
        }
        ends.push(plain.len() as u32);
    }
    let profile = if options.mode == CompressionMode::Ppm {
        Some(ppm::PpmTextProfile::from_members(&plain, &ends)?)
    } else {
        None
    };
    if !matches!(options.mode, CompressionMode::Store | CompressionMode::Rle) {
        let filters = FilterOptions {
            flags: descriptor.filters,
            ppm_byte_swap: options.mode == CompressionMode::Ppm,
            legacy04: false,
        };
        let mut at = 0;
        for &end in &ends {
            forward_filter(&mut plain[at..end as usize], &filters)?;
            at = end as usize;
        }
    }
    let mut context = EncodeContext { options, progress };
    let encoded = match options.mode {
        CompressionMode::Store => plain,
        CompressionMode::Rle => rle::encode_with_context(&plain, &mut context)?,
        CompressionMode::Lz78 => lz78::Lz78Encoder::new().encode(&plain, &mut context)?,
        CompressionMode::Lzp => lzp::LzpEncoder::new().encode(&plain, &ends, &mut context)?,
        CompressionMode::Ppm => ppm::PpmEncoder::new().encode_preclassified(
            &plain,
            &ends,
            options.codec_order(total)?,
            profile.unwrap(),
            &mut context,
        )?,
        _ => alz::AlzEncoder::new().encode(&plain, &ends, &mut context)?,
    };
    if encoded.len() > u32::MAX as usize {
        return Err(ArchiveError::LimitExceeded("packed size"));
    }
    Ok(encoded)
}
pub(crate) fn encode_metadata(bytes: &[u8]) -> Result<Vec<u8>, ArchiveError> {
    let options = EncoderOptions {
        mode: CompressionMode::Lzp,
        ..Default::default()
    };
    Ok(lzp::LzpEncoder::new().encode_with_order(
        bytes,
        &[],
        CodecOrder::try_from(17)?,
        &mut EncodeContext {
            options: &options,
            progress: &mut NoProgress,
        },
    )?)
}
