//! Payload-only timing using independently pinned inputs and C archives.
//! Usage: codec_timing BENCHMARK_DIRECTORY NEW_REPORT REPETITIONS [CASE ...]
//! Cases: lzp-encode, lzp-decode, ppm-decode, rle-decode.
use serde_json::json;
use std::{fs, hint::black_box, path::PathBuf, time::Instant};
use uharc_core::{
    context::{DecodeContext, EncodeContext},
    decoders::{lzp::LzpDecoder, ppm::PpmDecoder, rle},
    encoders::lzp::LzpEncoder,
    options::{CompressionMode, DecoderOptions, EncoderOptions},
    progress::NoProgress,
    shared::filter::{FilterOptions, forward_filter},
};
use uharc_dev::{
    Result,
    benchmark::{Sample, summarize},
    comparator, file_sha256, sha256,
};
use uharc_engine::archive::{ArchiveReader, ReadOptions};

fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() < 3 {
        return Err("expected BENCHMARK_DIRECTORY NEW_REPORT REPETITIONS [CASE ...]".into());
    }
    let base = PathBuf::from(&args[0]);
    let output = PathBuf::from(&args[1]);
    if output.exists() {
        return Err("choose a new report".into());
    }
    let repetitions: usize = args[2].to_str().ok_or("invalid count")?.parse()?;
    if repetitions == 0 {
        return Err("repetitions must be positive".into());
    }
    let allowed = ["lzp-encode", "lzp-decode", "ppm-decode", "rle-decode"];
    for name in &args[3..] {
        if !allowed.iter().any(|s| name == s) {
            return Err("unknown case".into());
        }
    }
    let source: serde_json::Value = serde_json::from_slice(&fs::read(base.join("results.json"))?)?;
    if source["status"] != "complete" {
        return Err("benchmark is incomplete".into());
    }
    let mut report = json!({"status":"running", "repetitions":repetitions,
        "executable_sha256":file_sha256(&std::env::current_exe()?)?,
        "benchmark_sha256":file_sha256(&base.join("results.json"))?,
        "method":"one excluded warmup; fresh codec state/output each run; wall time includes codec allocations/cleanup, excludes file IO, filter preparation, checksums and output verification; no CPU/RSS measurement", "cases":[]});
    for name in allowed {
        if args.len() > 3 && !args[3..].iter().any(|a| a == name) {
            continue;
        }
        let mode = match name {
            "lzp-encode" | "lzp-decode" => "mz",
            "ppm-decode" => "mx",
            _ => "mr",
        };
        let row = source["cases"]
            .as_array()
            .ok_or("missing cases")?
            .iter()
            .find(|r| r["name"] == mode)
            .ok_or("missing benchmark mode")?;
        let path = base.join(mode).join("baseline.uha");
        let raw = fs::read(&path)?;
        if row["status"] != "complete"
            || sha256(&comparator::parse(&raw)?.normalized)
                != row["normalized_archive_sha256"]
                    .as_str()
                    .ok_or("missing archive pin")?
        {
            return Err("reference archive differs from benchmark pin".into());
        }
        let archive = ArchiveReader::new(std::io::Cursor::new(&raw), ReadOptions::default())?;
        let header = archive.header();
        if header.flags != 0 || header.version != 6 {
            return Err("expected plain 0.6 reference".into());
        }
        let packed = raw.get(header.data.clone()).ok_or("payload bounds")?;
        let options = DecoderOptions::from_header(header.version, header.family, header.order)?;
        let filters = FilterOptions {
            flags: options.filters,
            ppm_byte_swap: mode == "mx",
            legacy04: false,
        };
        let mut plain = Vec::new();
        let mut ends = Vec::new();
        let mut filter_seconds = 0.0;
        for member in archive.members() {
            let name = std::str::from_utf8(&member.name)?;
            let pin = &row["inputs"][name];
            if pin.is_null() {
                return Err("archive member absent from input pins".into());
            }
            let mut bytes = fs::read(base.join("inputs/mixed-12m").join(name))?;
            if bytes.len() != member.size as usize
                || sha256(&bytes) != pin["sha256"].as_str().ok_or("missing input hash")?
            {
                return Err("input differs from independent pin".into());
            }
            let start = Instant::now();
            if mode != "mr" {
                forward_filter(&mut bytes, &filters)?;
            }
            filter_seconds += start.elapsed().as_secs_f64();
            plain.extend(bytes);
            ends.push(u32::try_from(plain.len())?);
        }
        if plain.len() != header.unpacked_size as usize {
            return Err("input size differs".into());
        }
        let mut measurements = Vec::new();
        let mut warmup = 0.0;
        for iteration in 0..=repetitions {
            let start = Instant::now();
            let actual = run(name, black_box(&plain), black_box(packed), &ends, &options)?;
            let seconds = start.elapsed().as_secs_f64();
            if actual != if name == "lzp-encode" { packed } else { &plain } {
                return Err(format!("independent payload mismatch: {name}").into());
            }
            if iteration == 0 {
                warmup = seconds;
            } else {
                measurements.push(seconds);
            }
        }
        let samples: Vec<_> = measurements
            .iter()
            .map(|&wall_seconds| Sample {
                wall_seconds,
                cpu_seconds: 0.0,
                peak_rss_bytes: 0,
            })
            .collect();
        let summary = summarize(&samples)?["wall_seconds"].clone();
        let detailed = json!([]); // Optional diagnostic instrumentation patches this in a scratch copy.
        println!("{name}: {}", summary["median"]);
        report["cases"]
            .as_array_mut()
            .ok_or("missing report cases")?
            .push(json!({
            "name":name,"mode":mode,"input_bytes":plain.len(),"payload_sha256":sha256(packed),
            "archive_sha256":file_sha256(&path)?,"filter_preparation_seconds":filter_seconds,
            "warmup_seconds":warmup,"samples_seconds":measurements,"summary_seconds":summary,
            "all_outputs_equal":true,"diagnostics":detailed}));
        fs::write(&output, serde_json::to_vec_pretty(&report)?)?;
    }
    report["status"] = json!("complete");
    fs::write(output, serde_json::to_vec_pretty(&report)?)?;
    Ok(())
}

fn run(
    name: &str,
    plain: &[u8],
    packed: &[u8],
    ends: &[u32],
    options: &DecoderOptions,
) -> Result<Vec<u8>> {
    if name == "lzp-encode" {
        let encoder = EncoderOptions {
            mode: CompressionMode::Lzp,
            ..Default::default()
        };
        return Ok(LzpEncoder::new().encode_with_order(
            plain,
            ends,
            options.order,
            &mut EncodeContext {
                options: &encoder,
                progress: &mut NoProgress,
            },
        )?);
    }
    let mut output = vec![0; plain.len()];
    let mut context = DecodeContext {
        options,
        progress: &mut NoProgress,
    };
    match name {
        "lzp-decode" => LzpDecoder::new().decode(packed, &mut output, ends, &mut context)?,
        "ppm-decode" => PpmDecoder::new().decode(packed, &mut output, ends, &mut context)?,
        "rle-decode" => rle::decode(packed, &mut output)?,
        _ => return Err("unknown case".into()),
    }
    Ok(output)
}
