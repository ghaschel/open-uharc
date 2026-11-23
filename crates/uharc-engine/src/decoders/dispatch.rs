//! Owned, bounded dispatch. Each call has independent codec and progress state.
#![forbid(unsafe_code)]
#![warn(clippy::all)]
use crate::archive::{ArchiveError, Member, wire};
use uharc_core::{
    context::DecodeContext,
    decoders::*,
    options::{DecoderOptions, FormatVersion},
    progress::ProgressSink,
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
    if options.version == FormatVersion::Uha04 {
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
    if options.order.value() != 0 && options.filters.bits() != 0 {
        let filters = FilterOptions {
            flags: options.filters,
            ppm_byte_swap: options.version == FormatVersion::Uha06
                && (24..=39).contains(&options.order.value()),
            legacy04: options.version == FormatVersion::Uha04,
        };
        let mut start = 0;
        for end in ends {
            inverse_filter(&mut out[start..end as usize], &filters)?;
            start = end as usize;
        }
    }
    Ok(out)
}
