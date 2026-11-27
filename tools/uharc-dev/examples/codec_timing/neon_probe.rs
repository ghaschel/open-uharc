//! Isolated safe-code experiment; never linked into the production CLI/core.
#![forbid(unsafe_code)]
use serde_json::{Value, json};
use std::{ffi::OsString, fs, hint::black_box, path::Path, time::Instant};
use uharc_dev::{Result, file_sha256, sha256};

#[derive(Clone, Copy, Debug)]
pub(super) enum Kernel {
    Portable,
    Chunks,
}
impl Kernel {
    fn name(self) -> &'static str {
        match self {
            Self::Portable => "portable",
            Self::Chunks => "chunks",
        }
    }
    pub(super) fn apply(self, input: &[u16], output: &mut [u16]) -> Result<()> {
        if input.len() != output.len() {
            return Err("kernel input/output lengths differ".into());
        }
        match self {
            Self::Portable => portable(input, output),
            Self::Chunks => chunks(input, output),
        }
        Ok(())
    }
}

// Keep inspectable kernel boundaries in this developer-only carrier. Both are
// portable safe Rust; neither is assumed to generate scalar machine code.
#[inline(never)]
fn portable(input: &[u16], output: &mut [u16]) {
    for (&value, result) in input.iter().zip(output) {
        *result = value.wrapping_add(1) >> 1;
    }
}
#[inline(never)]
fn chunks(input: &[u16], output: &mut [u16]) {
    let (source, source_tail) = input.as_chunks::<8>();
    let (destination, destination_tail) = output.as_chunks_mut::<8>();
    for (block, result) in source.iter().zip(destination) {
        *result = block.map(|value| value.wrapping_add(1) >> 1);
    }
    for (&value, result) in source_tail.iter().zip(destination_tail) {
        *result = value.wrapping_add(1) >> 1;
    }
}

fn hash_words(words: &[u16]) -> String {
    sha256(
        &words
            .iter()
            .flat_map(|word| word.to_le_bytes())
            .collect::<Vec<_>>(),
    )
}
fn measure(
    kernel: Kernel,
    input: &[u16],
    output: &mut [u16],
    expected: &[u16],
    iterations: usize,
) -> Result<Value> {
    let start = Instant::now();
    for _ in 0..iterations {
        kernel.apply(black_box(input), black_box(&mut *output))?;
    }
    let seconds = start.elapsed().as_secs_f64();
    if output != expected {
        return Err(format!("{} kernel output mismatch", kernel.name()).into());
    }
    Ok(json!({"kernel":kernel.name(),"seconds":seconds,"iterations":iterations,"verified":true}))
}

pub(super) fn run(args: &[OsString]) -> Result<()> {
    if args.len() != 3 {
        return Err("expected --neon-probe NEW_REPORT PAIRS ITERATIONS".into());
    }
    let output = Path::new(&args[0]);
    let pairs: usize = args[1].to_str().ok_or("invalid pairs")?.parse()?;
    let iterations: usize = args[2].to_str().ok_or("invalid iterations")?.parse()?;
    if pairs == 0 || iterations == 0 {
        return Err("pairs and iterations must be positive".into());
    }
    // Reserve before timing, including protection against a competing creator.
    let mut file = fs::File::create_new(output)?;
    let mut report = json!({
        "schema_version":1,"status":"running","pairs":pairs,"iterations":iterations,
        "arch":std::env::consts::ARCH,"os":std::env::consts::OS,
        "target_neon_enabled":cfg!(target_feature="neon"),
        "executable_sha256":file_sha256(&std::env::current_exe()?)?,
        "operation":"out[i] = wrapping_u16(input[i] + 1) >> 1",
        "method":"one excluded warmup batch per path; alternating pairs; identical immutable inputs and preallocated outputs; kernel dispatch, bounds check and repeated writes timed; allocation, preparation, hashes and final output verification outside each batch; wall time only, no CPU/RSS; inspect assembly before attributing SIMD",
        "cases":[]
    });
    serde_json::to_writer_pretty(&mut file, &report)?;
    drop(file);
    let result = (|| -> Result<()> {
        for length in [0, 1, 7, 8, 9, 16, 17, 256, 257, 4096] {
            for offset in [0, 1, 7] {
                let input: Vec<u16> = (0..length + offset)
                    .map(|i| (i * 40503 + 17) as u16)
                    .collect();
                let input = &input[offset..];
                // Independent widened arithmetic, also used by the exhaustive tests.
                let expected: Vec<u16> = input
                    .iter()
                    .map(|&v| (((u32::from(v) + 1) % 65536) / 2) as u16)
                    .collect();
                let mut buffer = vec![0xa5a5; length + offset + 8];
                let mut warmups = Vec::new();
                let mut samples = Vec::new();
                for kernel in [Kernel::Portable, Kernel::Chunks] {
                    warmups.push(measure(
                        kernel,
                        input,
                        &mut buffer[offset..offset + length],
                        &expected,
                        iterations,
                    )?);
                }
                for pair in 0..pairs {
                    let order = if pair % 2 == 0 {
                        [Kernel::Portable, Kernel::Chunks]
                    } else {
                        [Kernel::Chunks, Kernel::Portable]
                    };
                    let mut values = Vec::new();
                    for kernel in order {
                        values.push(measure(
                            kernel,
                            input,
                            &mut buffer[offset..offset + length],
                            &expected,
                            iterations,
                        )?);
                    }
                    samples.push(values);
                }
                if buffer[..offset]
                    .iter()
                    .chain(&buffer[offset + length..])
                    .any(|&v| v != 0xa5a5)
                {
                    return Err("kernel overwrote a guard".into());
                }
                report["cases"].as_array_mut().ok_or("missing cases")?.push(json!({
                    "length_u16":length,"offset_u16":offset,
                    "input_address_mod16":input.as_ptr() as usize % 16,
                    "output_address_mod16":buffer[offset..].as_ptr() as usize % 16,
                    "input_u16le_sha256":hash_words(input),"output_u16le_sha256":hash_words(&expected),
                    "warmups":warmups,"samples":samples,"guards_unchanged":true
                }));
                fs::write(output, serde_json::to_vec_pretty(&report)?)?;
            }
        }
        Ok(())
    })();
    match &result {
        Ok(()) => report["status"] = json!("complete"),
        Err(error) => {
            report["status"] = json!("failed");
            report["error"] = json!(error.to_string());
        }
    }
    fs::write(output, serde_json::to_vec_pretty(&report)?)?;
    result
}
