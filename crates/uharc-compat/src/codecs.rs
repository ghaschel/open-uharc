//! C ABI replacements. Buffers returned to C must use its allocator.
//!
//! Raw-pointer contract: each non-null, nonempty input contains initialized
//! bytes in one readable allocation and cannot be mutated (including through
//! progress callback aliases) during the call. Each decoder output has exclusive
//! writable access for its length and is disjoint from the input. Encoder output
//! slots are aligned, writable and disjoint from each other and from the input.
//! Callers retain all input/output storage for the duration of the call. Encoding
//! uses the C process-wide progress callback and cannot run concurrently with the
//! legacy engine or reenter it. Invalid non-null pointers remain caller errors.
use std::{
    ffi::{c_char, c_int, c_void},
    mem::MaybeUninit,
    panic::{AssertUnwindSafe, catch_unwind},
    ptr, slice,
};
use uharc_core::{
    decoders::rle as decoder, encoders::rle as encoder, error::CodecError, shared::crc32,
};

unsafe extern "C" {
    fn malloc(size: usize) -> *mut c_void;
    #[cfg(test)]
    fn free(pointer: *mut c_void);
    fn uha_progress_report(stage: *const c_char, completed: u64, total: u64, packed: u64);
}

// The caller supplies the lifetime and guarantees that nonempty memory is valid.
unsafe fn input_slice<'a>(input: *const u8, length: usize) -> Option<&'a [u8]> {
    if length == 0 {
        return Some(&[]);
    }
    if input.is_null() || length > isize::MAX as usize {
        return None;
    }
    // Null and size were checked; readable storage follows the ABI contract.
    Some(unsafe { slice::from_raw_parts(input, length) })
}

#[unsafe(no_mangle)]
unsafe extern "C" fn uha_crc32_update(state: u32, input: *const u8, length: usize) -> u32 {
    // The C CRC API treats any null pointer as empty, regardless of length.
    if input.is_null() {
        return state;
    }
    // CRC has no error channel for an oversized non-null slice.
    let bytes = unsafe { input_slice(input, length) }.unwrap_or_else(|| std::process::abort());
    crc32::update(state, bytes)
}
#[unsafe(no_mangle)]
unsafe extern "C" fn uha_crc32(input: *const u8, length: usize) -> u32 {
    // The same input contract is forwarded to the raw update function.
    (unsafe { uha_crc32_update(u32::MAX, input, length) }) ^ u32::MAX
}
#[unsafe(no_mangle)]
unsafe extern "C" fn uha_crc32_uharc(input: *const u8, length: usize) -> u32 {
    // UHARC differs only in its final XOR.
    (unsafe { uha_crc32_update(u32::MAX, input, length) }) ^ 0x46be_298e
}

#[unsafe(no_mangle)]
unsafe extern "C" fn uha_rle_encode(
    input: *const u8,
    length: usize,
    output: *mut *mut u8,
    output_length: *mut usize,
) -> c_int {
    if output.is_null() || output_length.is_null() {
        return -2;
    }
    // Writable, disjoint output slots are required by the ABI contract.
    unsafe {
        *output = ptr::null_mut();
        *output_length = 0;
    }
    let Some(bytes) = (unsafe { input_slice(input, length) }) else {
        return -2;
    };
    let result = catch_unwind(AssertUnwindSafe(|| {
        let packed = encoder::encode_with_progress(bytes, |done, packed| {
            // The existing C callback consumes the static stage immediately.
            // The ABI caller guarantees exclusive access and no reentrancy.
            if done < length {
                unsafe {
                    uha_progress_report(
                        c"Compressing RLE".as_ptr(),
                        done as u64,
                        length as u64,
                        packed as u64,
                    );
                }
            }
        })?;
        // C callers free this with free(), so a Rust Vec must never cross ownership.
        // Empty input still returns a non-null allocation, matching the C API.
        let allocation = unsafe { malloc(packed.len().max(1)) }.cast::<u8>();
        if allocation.is_null() {
            return Err(CodecError::AllocationFailed);
        }
        // malloc returns a fresh disjoint allocation of at least packed.len() bytes.
        unsafe {
            if packed.is_empty() {
                *allocation = 0;
            } else {
                ptr::copy_nonoverlapping(packed.as_ptr(), allocation, packed.len());
            }
            *output = allocation;
            *output_length = packed.len();
        }
        if length != 0 {
            // Match C: publish the completed allocation before final observation.
            unsafe {
                uha_progress_report(
                    c"Compressing RLE".as_ptr(),
                    length as u64,
                    length as u64,
                    packed.len() as u64,
                );
            }
        }
        Ok(())
    }));
    match result {
        Ok(Ok(())) => 0,
        _ => -4,
    }
}

#[unsafe(no_mangle)]
unsafe extern "C" fn uha_rle_decode(
    input: *const u8,
    length: usize,
    output: *mut u8,
    output_length: usize,
) -> c_int {
    if output_length == 0 {
        return 0;
    }
    if input.is_null() || output.is_null() || output_length > isize::MAX as usize {
        return -2;
    }
    let Some(bytes) = (unsafe { input_slice(input, length) }) else {
        return -2;
    };
    // C may supply uninitialized malloc storage. MaybeUninit permits making
    // a slice without asserting that its elements already contain valid bytes.
    // The output is writable, disjoint from input, and has the checked length.
    let buffer =
        unsafe { slice::from_raw_parts_mut(output.cast::<MaybeUninit<u8>>(), output_length) };
    match catch_unwind(AssertUnwindSafe(|| decoder::decode_uninit(bytes, buffer))) {
        Ok(Ok(())) => 0,
        _ => -1,
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::ptr;
    static ENGINE_LOCK: std::sync::Mutex<()> = std::sync::Mutex::new(());

    #[test]
    fn abi_checks_empty_null_and_oversized_arguments() {
        let _engine = ENGINE_LOCK.lock().unwrap();
        // Every non-null pointer below refers to a live, correctly sized buffer.
        unsafe {
            assert_eq!(uha_crc32(ptr::null(), 0), 0);
            assert_eq!(uha_crc32_update(123, ptr::null(), 0), 123);
            assert_eq!(uha_crc32_uharc(ptr::null(), 0), 0xb941_d671);
            let mut output = ptr::null_mut();
            let mut length = 99;
            assert_eq!(uha_rle_encode(ptr::null(), 0, &mut output, &mut length), 0);
            assert!(!output.is_null());
            assert_eq!(length, 0);
            free(output.cast());
            assert_eq!(uha_rle_encode(ptr::null(), 1, &mut output, &mut length), -2);
            assert!(output.is_null());
            assert_eq!(length, 0);
            assert_eq!(
                uha_rle_encode([7].as_ptr(), usize::MAX, &mut output, &mut length),
                -2
            );
            assert_eq!(
                uha_rle_encode(ptr::null(), 0, ptr::null_mut(), &mut length),
                -2
            );
            assert_eq!(
                uha_rle_encode(ptr::null(), 0, &mut output, ptr::null_mut()),
                -2
            );
            assert_eq!(uha_rle_decode(ptr::null(), 0, ptr::null_mut(), 0), 0);
            assert_eq!(uha_rle_decode(ptr::null(), 0, &mut 0, 1), -2);
            assert_eq!(uha_rle_decode([7].as_ptr(), 1, ptr::null_mut(), 1), -2);
            assert_eq!(uha_rle_decode([7].as_ptr(), usize::MAX, &mut 0, 1), -2);
        }
    }

    #[test]
    fn crc_null_input_preserves_c_empty_input_behavior_for_any_length() {
        let _engine = ENGINE_LOCK.lock().unwrap();
        for length in [0, 1, 16, usize::MAX] {
            unsafe {
                assert_eq!(
                    uha_crc32_update(0x1234_5678, ptr::null(), length),
                    0x1234_5678
                );
                assert_eq!(uha_crc32(ptr::null(), length), 0);
                assert_eq!(uha_crc32_uharc(ptr::null(), length), 0xb941_d671);
            }
        }
    }

    #[test]
    fn abi_uses_rust_crc_and_c_owned_rle_buffers() {
        let _engine = ENGINE_LOCK.lock().unwrap();
        unsafe {
            assert_eq!(uha_crc32_uharc(b"123456789".as_ptr(), 9), 0x72b5_ef57);
            let mut output = ptr::null_mut();
            let mut length = 0;
            assert_eq!(
                uha_rle_encode(b"aaaa".as_ptr(), 4, &mut output, &mut length),
                0
            );
            assert_eq!(length, 3);
            assert!(!output.is_null());
            assert_eq!(std::slice::from_raw_parts(output, length), &[0xee, 4, b'a']);
            let mut decoded = [0; 4];
            assert_eq!(
                uha_rle_decode(output, length, decoded.as_mut_ptr(), decoded.len()),
                0
            );
            assert_eq!(&decoded, b"aaaa");
            free(output.cast());
        }
    }

    #[test]
    fn final_progress_observes_published_c_output() {
        let _engine = ENGINE_LOCK.lock().unwrap();
        struct Observation {
            output: *mut *mut u8,
            length: *mut usize,
            finished: usize,
            published: bool,
        }
        unsafe extern "C" fn observe(
            _stage: *const c_char,
            done: u64,
            total: u64,
            packed: u64,
            context: *mut c_void,
        ) {
            // Synchronous callback; the live context and slots outlast encoding.
            let observation = unsafe { &mut *context.cast::<Observation>() };
            if done == total {
                observation.finished += 1;
                observation.published = unsafe {
                    !(*observation.output).is_null() && *observation.length == packed as usize
                };
            }
        }
        unsafe extern "C" {
            fn uha_progress_set_callback(
                callback: Option<unsafe extern "C" fn(*const c_char, u64, u64, u64, *mut c_void)>,
                context: *mut c_void,
            );
        }
        let mut output = ptr::null_mut();
        let mut length = 0;
        let mut observation = Observation {
            output: &raw mut output,
            length: &raw mut length,
            finished: 0,
            published: false,
        };
        unsafe {
            uha_progress_set_callback(Some(observe), (&raw mut observation).cast());
            let status = uha_rle_encode(b"aaaa".as_ptr(), 4, &raw mut output, &raw mut length);
            uha_progress_set_callback(None, ptr::null_mut());
            assert_eq!(status, 0);
            free(output.cast());
        }
        assert_eq!(observation.finished, 1);
        assert!(
            observation.published,
            "final callback ran before C output slots were populated"
        );
    }

    #[cfg(feature = "c-oracle")]
    mod oracle {
        use super::*;
        unsafe extern "C" {
            fn c_reference_crc32_update(state: u32, input: *const u8, length: usize) -> u32;
            fn c_reference_rle_encode(
                input: *const u8,
                length: usize,
                output: *mut *mut u8,
                output_length: *mut usize,
            ) -> c_int;
            fn c_reference_rle_decode(
                input: *const u8,
                length: usize,
                output: *mut u8,
                output_length: usize,
            ) -> c_int;
        }

        #[test]
        fn raw_codecs_match_c_on_boundaries_and_generated_streams() {
            let _engine = ENGINE_LOCK.lock().unwrap();
            // A single test serializes access to the C oracle's lazy CRC tables.
            let mut cases: Vec<Vec<u8>> = [
                0, 1, 2, 3, 4, 15, 16, 17, 254, 255, 256, 65534, 65535, 65536, 65537, 131070,
                131071,
            ]
            .into_iter()
            .flat_map(|size| [0, 7, 0xed, 0xee].map(|byte| vec![byte; size]))
            .collect();
            cases.push((0..=255).cycle().take(8193).collect());
            cases.push([0xed, 0xad, 0x6d, 0x2d].repeat(100));
            let mut state = 0x1234_5678_u32;
            for size in 0..512 {
                cases.push(
                    (0..size)
                        .map(|_| {
                            state ^= state << 13;
                            state ^= state >> 17;
                            state ^= state << 5;
                            state as u8
                        })
                        .collect(),
                );
            }
            for input in &cases {
                unsafe {
                    for initial in [0, u32::MAX, 0x1234_5678] {
                        assert_eq!(
                            uha_crc32_update(initial, input.as_ptr(), input.len()),
                            c_reference_crc32_update(initial, input.as_ptr(), input.len())
                        );
                    }
                    let mut c_buffer = ptr::null_mut();
                    let mut c_length = 0;
                    assert_eq!(
                        c_reference_rle_encode(
                            input.as_ptr(),
                            input.len(),
                            &mut c_buffer,
                            &mut c_length
                        ),
                        0
                    );
                    let mut rust_buffer = ptr::null_mut();
                    let mut rust_length = 0;
                    assert_eq!(
                        uha_rle_encode(
                            input.as_ptr(),
                            input.len(),
                            &mut rust_buffer,
                            &mut rust_length
                        ),
                        0
                    );
                    assert!(!rust_buffer.is_null());
                    assert_eq!(rust_length, c_length);
                    let c_bytes = std::slice::from_raw_parts(c_buffer, c_length);
                    assert_eq!(
                        std::slice::from_raw_parts(rust_buffer, rust_length),
                        c_bytes,
                        "input length {}",
                        input.len()
                    );
                    let mut decoded = vec![0; input.len()];
                    assert_eq!(
                        uha_rle_decode(c_buffer, c_length, decoded.as_mut_ptr(), decoded.len()),
                        0
                    );
                    assert_eq!(&decoded, input);
                    decoded.fill(0);
                    assert_eq!(
                        c_reference_rle_decode(
                            rust_buffer,
                            rust_length,
                            decoded.as_mut_ptr(),
                            decoded.len()
                        ),
                        0
                    );
                    assert_eq!(&decoded, input);
                    free(c_buffer.cast());
                    free(rust_buffer.cast());
                }
            }
            // Compare status AND partial writes for arbitrary malformed streams.
            for input in cases.iter().filter(|input| input.len() < 512) {
                for output_length in [0, 1, 2, 3, 16, 257] {
                    let mut c_output = vec![0xa5; output_length];
                    let mut rust_output = c_output.clone();
                    unsafe {
                        assert_eq!(
                            uha_rle_decode(
                                input.as_ptr(),
                                input.len(),
                                rust_output.as_mut_ptr(),
                                output_length
                            ),
                            c_reference_rle_decode(
                                input.as_ptr(),
                                input.len(),
                                c_output.as_mut_ptr(),
                                output_length
                            )
                        );
                    }
                    assert_eq!(rust_output, c_output);
                }
            }
        }
    }
}
