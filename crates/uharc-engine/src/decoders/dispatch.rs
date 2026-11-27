//! Owned, bounded dispatch. Each call has independent codec and progress state.
#![forbid(unsafe_code)]
#![warn(clippy::all)]
use crate::archive::{ArchiveError, Member, wire};
use uharc_core::{
    context::DecodeContext,
    decoders::*,
    options::{DecoderOptions, FormatVersion},
    progress::{ProgressEvent, ProgressSink, Stage},
    shared::filter::{FilterOptions, inverse_filter},
};

pub(crate) fn decode_section(
    input: &[u8],
    size: usize,
    ends: &[u32],
    options: &DecoderOptions,
    progress: &mut dyn ProgressSink,
) -> Result<Vec<u8>, ArchiveError> {
    let mut out = wire::zeroed(size)?;
    if size == 0 {
        return Ok(out);
    }
    let mut ctx = DecodeContext { options, progress };
    let early = matches!(options.version, FormatVersion::Uha02 | FormatVersion::Uha03);
    if early {
        ctx.progress.update(ProgressEvent {
            stage: Stage::Decompressing,
            completed: 0,
            total: Some(size as u64),
            packed: 0,
        });
    }
    if options.version == FormatVersion::Uha02 {
        legacy02::decode(input, &mut out, options.order.value())?;
    } else if options.version == FormatVersion::Uha03 {
        legacy03::LegacyDecoder::default().decode_with_flags(
            input,
            &mut out,
            options.order.value(),
            options.filters.bits(),
            ends,
        )?;
    } else if options.version == FormatVersion::Uha04 {
        legacy04::LegacyDecoder::new().decode(input, &mut out, ends, &mut ctx)?;
    } else {
        match options.order.value() {
            0 => out.copy_from_slice(wire::bytes(input, 0, size)?),
            1 => rle::decode(input, &mut out)?,
            2..=7 => lz78::Lz78Decoder::new().decode(input, &mut out, &mut ctx)?,
            8..=23 => lzp::LzpDecoder::new().decode(input, &mut out, ends, &mut ctx)?,
            24..=39 => ppm::PpmDecoder::new().decode(input, &mut out, ends, &mut ctx)?,
            40..=87 => alz::AlzDecoder::new().decode(input, &mut out, ends, &mut ctx)?,
            _ => return Err(ArchiveError::Unsupported("codec")),
        }
    }
    if early {
        ctx.progress.update(ProgressEvent {
            stage: Stage::Decompressing,
            completed: size as u64,
            total: Some(size as u64),
            packed: input.len() as u64,
        });
    }
    Ok(out)
}

pub(crate) fn decode_payload(
    input: &[u8],
    size: u32,
    members: &[Member],
    options: &DecoderOptions,
    progress: &mut dyn ProgressSink,
) -> Result<Vec<u8>, ArchiveError> {
    let mut ends = Vec::new();
    ends.try_reserve_exact(members.len())?;
    let mut total = 0u32;
    for m in members {
        total = total
            .checked_add(m.size)
            .ok_or(ArchiveError::Invalid("member sizes"))?;
        if total > size {
            return Err(ArchiveError::Invalid("member sizes"));
        }
        ends.push(total);
    }
    if total != size {
        return Err(ArchiveError::Invalid("member sizes"));
    }
    let mut out = decode_section(input, size as usize, &ends, options, progress)?;
    // STORE is raw data regardless of the family byte, matching the legacy fast path.
    if options.version == FormatVersion::Uha02 && options.order.value() != 0 {
        let mut start = 0;
        for &end in &ends {
            let member = &mut out[start..end as usize];
            if member.len() >= 1024 {
                legacy02::inverse_executable(member);
            }
            start = end as usize;
        }
    } else if options.order.value() != 0 && options.filters.bits() != 0 {
        let filters = FilterOptions {
            flags: options.filters,
            ppm_byte_swap: options.version == FormatVersion::Uha06
                && (24..=39).contains(&options.order.value()),
            legacy04: matches!(options.version, FormatVersion::Uha03 | FormatVersion::Uha04),
        };
        let mut start = 0;
        for end in ends {
            inverse_filter(&mut out[start..end as usize], &filters)?;
            start = end as usize;
        }
    }
    Ok(out)
}

#[cfg(test)]
mod tests {
    use super::*;
    use uharc_core::progress::{ProgressEvent, Stage};

    #[derive(Default)]
    struct Events(Vec<ProgressEvent>);
    impl ProgressSink for Events {
        fn update(&mut self, event: ProgressEvent) {
            self.0.push(event);
        }
    }

    #[test]
    fn early_decode_failure_reports_start_but_never_completion() {
        for (version, order) in [
            (2, 0),
            (2, 1),
            (2, 2),
            (2, 8),
            (3, 0),
            (3, 1),
            (3, 2),
            (3, 8),
            (3, 22),
            (3, 36),
            (3, 80),
        ] {
            let options = DecoderOptions::from_header(version, 0, order).unwrap();
            let mut events = Events::default();
            assert!(decode_section(&[], 16, &[16], &options, &mut events).is_err());
            assert_eq!(
                events.0,
                [ProgressEvent {
                    stage: Stage::Decompressing,
                    completed: 0,
                    total: Some(16),
                    packed: 0
                }],
                "version {version}, order {order}"
            );
            events.0.clear();
            assert!(
                decode_section(&[], 0, &[], &options, &mut events)
                    .unwrap()
                    .is_empty()
            );
            assert!(events.0.is_empty());
        }
    }
}
