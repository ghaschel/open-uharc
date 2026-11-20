// Keep C runtime initialization: Rust's normal startup changes inherited SIGPIPE.
#![cfg_attr(not(test), no_main)]

#[cfg(not(test))]
#[unsafe(no_mangle)]
unsafe extern "C" fn main(
    argc: std::ffi::c_int,
    argv: *mut *mut std::ffi::c_char,
) -> std::ffi::c_int {
    // The C runtime provides valid writable argv strings and pointer slots.
    // This is the first and only engine invocation, before any worker thread.
    unsafe { uharc_compat::run_cli(argc, argv) }
}
