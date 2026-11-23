//! Reversible UHARC member transforms. Each call owns its temporary history.
mod executable;
mod fax;
mod multimedia;
use crate::{error::CodecError, options::FilterFlags};
pub use executable::{forward_executable, restore_executable};
pub use fax::restore_fax;
pub use multimedia::{forward_multimedia, restore_multimedia};

#[derive(Debug, Clone, Copy)]
pub struct FilterOptions {
    pub flags: FilterFlags,
    pub ppm_byte_swap: bool,
    /// UHARC 0.4 also attempts multimedia restoration after an executable match.
    pub legacy04: bool,
}
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FilterApplied {
    None,
    Executable,
    Multimedia,
    Fax,
}
pub fn forward_filter(
    bytes: &mut [u8],
    options: &FilterOptions,
) -> Result<FilterApplied, CodecError> {
    check_size(bytes.len())?;
    if options.flags.executable() && forward_executable(bytes, options.ppm_byte_swap)? {
        return Ok(FilterApplied::Executable);
    }
    if options.flags.multimedia() && forward_multimedia(bytes) {
        return Ok(FilterApplied::Multimedia);
    }
    Ok(FilterApplied::None)
}
pub fn inverse_filter(
    bytes: &mut [u8],
    options: &FilterOptions,
) -> Result<FilterApplied, CodecError> {
    check_size(bytes.len())?;
    if options.flags.fax() && bytes.len() == 513216 {
        restore_fax(bytes)?;
        return Ok(FilterApplied::Fax);
    }
    let executable =
        options.flags.executable() && restore_executable(bytes, options.ppm_byte_swap)?;
    if options.flags.multimedia() && (!executable || options.legacy04) && restore_multimedia(bytes)
    {
        return Ok(FilterApplied::Multimedia);
    }
    Ok(if executable {
        FilterApplied::Executable
    } else {
        FilterApplied::None
    })
}
fn check_size(size: usize) -> Result<(), CodecError> {
    if size > u32::MAX as usize {
        return Err(CodecError::SizeLimitExceeded {
            size: size as u64,
            limit: u64::from(u32::MAX),
        });
    }
    Ok(())
}
fn zeroed(length: usize) -> Result<Vec<u8>, CodecError> {
    let mut v = Vec::new();
    v.try_reserve_exact(length)
        .map_err(|_| CodecError::AllocationFailed)?;
    v.resize(length, 0);
    Ok(v)
}
