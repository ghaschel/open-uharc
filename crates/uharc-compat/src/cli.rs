use std::{
    ffi::{OsString, c_char, c_int},
    io,
    os::unix::ffi::OsStrExt,
    ptr,
};

unsafe extern "C" {
    fn uharc_c_main(argc: c_int, argv: *mut *mut c_char) -> c_int;
}

/// Invoke the legacy CLI once in this process.
///
/// # Safety
/// The C engine has process-wide mutable state. Call once, from the main thread,
/// without concurrent or reentrant calls to any C engine or exported codec API.
/// The CLI may change process state (for example, signal handlers).
pub unsafe fn run_cli(arguments: &[OsString]) -> io::Result<i32> {
    let argc = c_int::try_from(arguments.len())
        .map_err(|_| io::Error::new(io::ErrorKind::InvalidInput, "too many arguments"))?;
    let mut buffers: Vec<Vec<u8>> = arguments
        .iter()
        .map(|argument| {
            let bytes = argument.as_os_str().as_bytes();
            if bytes.contains(&0) {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidInput,
                    "argument contains a NUL byte",
                ));
            }
            let mut buffer = bytes.to_vec();
            buffer.push(0);
            Ok(buffer)
        })
        .collect::<io::Result<_>>()?;
    let mut argv: Vec<*mut c_char> = buffers
        .iter_mut()
        .map(|buffer| buffer.as_mut_ptr().cast())
        .collect();
    argv.push(ptr::null_mut());
    // Buffers are mutable, NUL-terminated, and alive through the synchronous call.
    // The caller guarantees exclusive, one-time access to the legacy engine.
    Ok(unsafe { uharc_c_main(argc, argv.as_mut_ptr()) })
}
