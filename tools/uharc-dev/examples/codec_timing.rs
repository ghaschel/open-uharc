//! Payload diagnostics from a completed C-reference developer benchmark.
//! Usage: codec_timing BENCHMARK_DIRECTORY NEW_REPORT REPETITIONS [CASE ...]
//! See bench/profiling.md for selectors and the deliberately limited timing boundary.
use serde_json::{Value, json};
use std::{
    collections::HashSet,
    ffi::OsString,
    fs,
    hint::black_box,
    path::{Component, Path, PathBuf},
    time::Instant,
};
use uharc_core::{
    context::{DecodeContext, EncodeContext},
    decoders::{alz::AlzDecoder, lz78::Lz78Decoder, lzp::LzpDecoder, ppm::PpmDecoder, rle},
    encoders::{
        alz::AlzEncoder,
        lz78::Lz78Encoder,
        lzp::LzpEncoder,
        ppm::{PpmEncoder, PpmTextProfile},
        rle as rle_encoder,
    },
    options::{CompressionMode, DecoderOptions, DictionarySetting, DictionarySize, EncoderOptions},
    progress::NoProgress,
    shared::filter::{FilterOptions, forward_filter},
};
use uharc_dev::{
    Result,
    benchmark::{Sample, summarize},
    comparator, file_sha256, sha256,
};
use uharc_engine::archive::{ArchiveReader, ReadOptions};

#[derive(Clone, Copy)]
struct Case {
    codec: &'static str,
    workload: &'static str,
    mode: CompressionMode,
    encode: bool,
}
impl Case {
    fn name(self) -> String {
        format!(
            "{}-{}",
            self.codec,
            if self.encode { "encode" } else { "decode" }
        )
    }
    fn large(self) -> bool {
        self.workload == "m3-32m-mozilla"
    }
    fn flags(self) -> Vec<String> {
        if self.large() {
            vec!["-m3".into(), "-md32768".into(), "-b32768".into()]
        } else {
            vec![format!("-{}", self.workload)]
        }
    }
    fn encoder(self) -> Result<EncoderOptions> {
        Ok(EncoderOptions {
            mode: self.mode,
            dictionary: if self.large() {
                DictionarySetting::Limit(DictionarySize::from_kib(32768)?)
            } else {
                DictionarySetting::Default
            },
            ..Default::default()
        })
    }
}
fn select_cases(names: &[OsString]) -> Result<Vec<Case>> {
    use CompressionMode::*;
    let cases: Vec<_> = [
        ("alz1", "m1", Alz1),
        ("alz2", "m2", Alz2),
        ("alz3", "m3", Alz3),
        ("lzp", "mz", Lzp),
        ("ppm", "mx", Ppm),
        ("lz78", "mw", Lz78),
        ("rle", "mr", Rle),
        ("alz3-32m-mozilla", "m3-32m-mozilla", Alz3),
    ]
    .into_iter()
    .flat_map(|(codec, workload, mode)| {
        [true, false].map(move |encode| Case {
            codec,
            workload,
            mode,
            encode,
        })
    })
    .collect();
    let mut seen = HashSet::new();
    for name in names {
        if !seen.insert(name) || !cases.iter().any(|case| *name == case.name().as_str()) {
            return Err(format!("unknown or duplicate case: {}", name.to_string_lossy()).into());
        }
    }
    Ok(cases
        .into_iter()
        .filter(|case| names.is_empty() || names.iter().any(|n| *n == case.name().as_str()))
        .collect())
}
fn read_source(base: &Path) -> Result<Value> {
    let source: Value = serde_json::from_slice(&fs::read(base.join("results.json"))?)?;
    if source["schema_version"] != 2 || source["status"] != "complete" {
        return Err("expected a complete version-2 developer benchmark".into());
    }
    Ok(source)
}
struct Prepared {
    plain: Vec<u8>,
    packed: Vec<u8>,
    ends: Vec<u32>,
    decoder: DecoderOptions,
    encoder: EncoderOptions,
    profile: Option<PpmTextProfile>,
    filter_seconds: f64,
    classification_seconds: f64,
    archive_sha256: String,
}
fn prepare(base: &Path, source: &Value, case: Case) -> Result<Prepared> {
    let rows = source["cases"].as_array().ok_or("missing cases")?;
    let mut matching = rows.iter().filter(|r| r["name"] == case.workload);
    let row = matching.next().ok_or("missing benchmark workload")?;
    if matching.next().is_some()
        || row["status"] != "complete"
        || row["flags"] != json!(case.flags())
    {
        return Err("duplicate, incomplete or unsupported benchmark workload/options".into());
    }
    let raw = fs::read(base.join(case.workload).join("baseline.uha"))?;
    if sha256(&comparator::parse(&raw)?.normalized)
        != row["normalized_archive_sha256"]
            .as_str()
            .ok_or("missing archive pin")?
    {
        return Err("reference archive differs from benchmark pin".into());
    }
    let archive = ArchiveReader::new(std::io::Cursor::new(&raw), ReadOptions::default())?;
    let header = archive.header();
    if header.flags != 0 || header.version != 6 || header.offset != 0 {
        return Err("expected plain 0.6 reference without SFX".into());
    }
    let decoder = DecoderOptions::from_header(header.version, header.family, header.order)?;
    let encoder = case.encoder()?;
    // The benchmark flags are checked too: some encoder settings (e.g. ALZ
    // matching disabled, PPM multimedia off) cannot be recovered from a header.
    if decoder != encoder.decoder_options(u64::from(header.unpacked_size))? {
        return Err("reference header differs from benchmark options".into());
    }
    let packed = raw
        .get(header.data.clone())
        .ok_or("payload bounds")?
        .to_vec();
    let pins = row["inputs"].as_object().ok_or("missing input pins")?;
    let folder = base.join(if case.large() {
        "inputs/mozilla-full"
    } else {
        "inputs/mixed-12m"
    });
    let mut plain = Vec::new();
    let mut ends = Vec::new();
    let mut seen = HashSet::new();
    for member in archive.members() {
        let name = std::str::from_utf8(&member.name)?;
        let mut components = Path::new(name).components();
        if name.contains('\\')
            || !matches!(components.next(), Some(Component::Normal(_)))
            || components.next().is_some()
            || !seen.insert(name)
        {
            return Err("expected distinct flat benchmark member names".into());
        }
        let pin = pins
            .get(name)
            .ok_or("archive member absent from input pins")?;
        let bytes = fs::read(folder.join(name))?;
        if bytes.len() != member.size as usize
            || pin["bytes"] != json!(bytes.len())
            || sha256(&bytes) != pin["sha256"].as_str().ok_or("missing input hash")?
        {
            return Err("input differs from independent pin".into());
        }
        plain.extend(bytes);
        ends.push(u32::try_from(plain.len())?);
    }
    if seen.len() != pins.len()
        || plain.len() != header.unpacked_size as usize
        || row["input_bytes"] != json!(plain.len())
    {
        return Err("input coverage or size differs".into());
    }
    // PPM classifies original member bytes before reversible filters run.
    let start = Instant::now();
    let profile = if case.mode == CompressionMode::Ppm {
        Some(PpmTextProfile::from_members(&plain, &ends)?)
    } else {
        None
    };
    let classification_seconds = start.elapsed().as_secs_f64();
    let start = Instant::now();
    if case.mode != CompressionMode::Rle {
        let filters = FilterOptions {
            flags: decoder.filters,
            ppm_byte_swap: case.mode == CompressionMode::Ppm,
            legacy04: false,
        };
        let mut at = 0;
        for &end in &ends {
            forward_filter(&mut plain[at..end as usize], &filters)?;
            at = end as usize;
        }
    }
    Ok(Prepared {
        plain,
        packed,
        ends,
        decoder,
        encoder,
        profile,
        filter_seconds: start.elapsed().as_secs_f64(),
        classification_seconds,
        archive_sha256: sha256(&raw),
    })
}
fn run(case: Case, data: &Prepared) -> Result<Vec<u8>> {
    let plain = black_box(data.plain.as_slice());
    let packed = black_box(data.packed.as_slice());
    let ends = black_box(data.ends.as_slice());
    if case.encode {
        let mut context = EncodeContext {
            options: &data.encoder,
            progress: &mut NoProgress,
        };
        return Ok(match case.mode {
            CompressionMode::Alz1 | CompressionMode::Alz2 | CompressionMode::Alz3 => {
                AlzEncoder::new().encode_with_order(
                    plain,
                    ends,
                    data.decoder.order,
                    &mut context,
                )?
            }
            CompressionMode::Lzp => LzpEncoder::new().encode_with_order(
                plain,
                ends,
                data.decoder.order,
                &mut context,
            )?,
            CompressionMode::Ppm => PpmEncoder::new().encode_preclassified(
                plain,
                ends,
                data.decoder.order,
                data.profile.ok_or("missing PPM classification")?,
                &mut context,
            )?,
            CompressionMode::Lz78 => Lz78Encoder::new().encode(plain, &mut context)?,
            CompressionMode::Rle => rle_encoder::encode_with_context(plain, &mut context)?,
            CompressionMode::Store => return Err("STORE has no payload timing case".into()),
        });
    }
    let mut output = vec![0; plain.len()];
    let mut context = DecodeContext {
        options: &data.decoder,
        progress: &mut NoProgress,
    };
    match case.mode {
        CompressionMode::Alz1 | CompressionMode::Alz2 | CompressionMode::Alz3 => {
            AlzDecoder::new().decode(packed, &mut output, ends, &mut context)?
        }
        CompressionMode::Lzp => {
            LzpDecoder::new().decode(packed, &mut output, ends, &mut context)?
        }
        CompressionMode::Ppm => {
            PpmDecoder::new().decode(packed, &mut output, ends, &mut context)?
        }
        CompressionMode::Lz78 => Lz78Decoder::new().decode(packed, &mut output, &mut context)?,
        CompressionMode::Rle => rle::decode(packed, &mut output)?,
        CompressionMode::Store => return Err("STORE has no payload timing case".into()),
    }
    Ok(output)
}
fn verify(case: Case, data: &Prepared, actual: &[u8]) -> Result<()> {
    let expected = if case.encode {
        &data.packed
    } else {
        &data.plain
    };
    if actual != expected {
        return Err(format!("independent payload mismatch: {}", case.name()).into());
    }
    Ok(())
}
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.first().is_some_and(|arg| arg == "--neon-probe") {
        return neon_probe::run(&args[1..]);
    }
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
    let cases = select_cases(&args[3..])?;
    let source = read_source(&base)?;
    let mut report = json!({"schema_version":2,"status":"running","repetitions":repetitions,
        "executable_sha256":file_sha256(&std::env::current_exe()?)?,
        "benchmark_sha256":file_sha256(&base.join("results.json"))?,
        "source_binaries":source["binaries"],
        "method":"one excluded warmup; fresh codec state/output each run; wall time includes codec allocations and state cleanup, excludes file IO, PPM preclassification, filter preparation, checksums, output verification and returned-output deallocation; no CPU/RSS measurement",
        "cases":[]});
    // Reserve the report without overwriting an existing file, including a race.
    let file = fs::File::create_new(&output)?;
    serde_json::to_writer_pretty(file, &report)?;
    let result = (|| -> Result<()> {
        for case in cases {
            let data = prepare(&base, &source, case)?;
            // Diagnostic patches may reset isolated counters here.
            let mut measurements = Vec::new();
            let mut warmup = 0.0;
            for iteration in 0..=repetitions {
                let start = Instant::now();
                let actual = run(case, &data)?;
                let seconds = start.elapsed().as_secs_f64();
                verify(case, &data, &actual)?;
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
            println!("{}: {}", case.name(), summary["median"]);
            report["cases"].as_array_mut().ok_or("missing report cases")?.push(json!({
                "name":case.name(),"workload":case.workload,"input_bytes":data.plain.len(),
                "order":data.decoder.order.value(),"family":data.decoder.filters.bits(),
                "member_ends":data.ends,"payload_sha256":sha256(&data.packed),
                "prepared_input_sha256":sha256(&data.plain),"archive_sha256":data.archive_sha256,
                "filter_preparation_seconds":data.filter_seconds,"ppm_classification_seconds":data.classification_seconds,
                "warmup_seconds":warmup,"samples_seconds":measurements,"summary_seconds":summary,
                "all_outputs_equal":true,"diagnostics":detailed}));
            fs::write(&output, serde_json::to_vec_pretty(&report)?)?;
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

#[cfg(test)]
#[path = "codec_timing/tests.rs"]
mod tests;

#[path = "codec_timing/neon_probe.rs"]
mod neon_probe;
