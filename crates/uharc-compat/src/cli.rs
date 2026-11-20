use std::ffi::{c_char, c_int};

unsafe extern "C" {
    fn uharc_c_main(argc: c_int, argv: *mut *mut c_char) -> c_int;
}

/// Invoke the legacy CLI once, retaining the C process entry contract.
///
/// # Safety
/// Call once on the main thread, without concurrent or reentrant engine calls.
/// `argc` is nonnegative; `argv` points to `argc + 1` writable pointer slots,
/// ending in null. Each argument points to a writable NUL-terminated byte string.
/// All storage remains live for the call. The C engine owns process-global state
/// and may change process state, including signal handlers.
pub unsafe fn run_cli(argc: c_int, argv: *mut *mut c_char) -> c_int {
    // The process entry point supplies the original C argc/argv and exclusivity.
    unsafe { uharc_c_main(argc, argv) }
}
