#[cfg(unix)]
use std::{process::Command, time::Duration};
use uharc_dev::benchmark::{self, Sample};
#[cfg(unix)]
use uharc_dev::paths::Scratch;
#[test]
fn alternating_pairs_exclude_exactly_one_warmup_per_binary() {
    for case in [0, 1] {
        let schedule = benchmark::schedule(6, case).unwrap();
        assert_eq!(schedule.len(), 14);
        for binary in 0..2 {
            assert_eq!(
                schedule
                    .iter()
                    .filter(|s| s.binary == binary && s.warmup)
                    .count(),
                1
            );
            assert_eq!(
                schedule
                    .iter()
                    .filter(|s| s.binary == binary && !s.warmup)
                    .count(),
                6
            );
        }
        assert_eq!(schedule[0].binary, case);
        assert_eq!(schedule[2].binary, case);
        assert_eq!(schedule[4].binary, 1 - case);
    }
    for invalid in [0, 1, 3] {
        assert!(benchmark::schedule(invalid, 0).is_err());
    }
}
#[test]
fn medians_and_platform_rss_units_are_not_cumulative() {
    let samples = [1.0, 4.0, 2.0, 9.0].map(|n| Sample {
        wall_seconds: n,
        cpu_seconds: n / 2.0,
        peak_rss_bytes: (n * 1024.0) as u64,
    });
    let summary = benchmark::summarize(&samples).unwrap();
    assert_eq!(summary["wall_seconds"]["median"], 3.0);
    assert_eq!(summary["cpu_seconds"]["median"], 1.5);
    assert_eq!(summary["peak_rss_bytes"]["median"], 3072.0);
    assert_eq!(summary["wall_seconds"]["min"], 1.0);
    assert_eq!(summary["wall_seconds"]["max"], 9.0);
    assert!(benchmark::summarize(&[]).is_err());
    assert_eq!(benchmark::rss_bytes(1234, true).unwrap(), 1234);
    assert_eq!(benchmark::rss_bytes(1234, false).unwrap(), 1234 * 1024);
    assert!(benchmark::rss_bytes(-1, false).is_err());
}
#[cfg(unix)]
#[test]
fn per_child_measurement_records_actual_cpu_memory_status_and_timeout() {
    let work = Scratch::new("uha-measure").unwrap();
    let mut command = Command::new(std::env::current_exe().unwrap());
    command
        .args(["--ignored", "--exact", "measurement_child", "--nocapture"])
        .env("MEASURE_MEMORY_MIB", "64");
    let large = benchmark::measure(
        &mut command,
        &work.path().join("large.log"),
        Duration::from_secs(5),
    )
    .unwrap();
    assert!(large.cpu_seconds > 0.0);
    assert!(large.peak_rss_bytes >= 64 * 1024 * 1024);
    assert!(large.wall_seconds >= large.cpu_seconds * 0.8);
    let small = benchmark::measure(
        Command::new("/usr/bin/true").arg(""),
        &work.path().join("small.log"),
        Duration::from_secs(5),
    )
    .unwrap();
    assert!(
        small.peak_rss_bytes < large.peak_rss_bytes / 2,
        "peak RSS leaked between children"
    );
    assert!(
        benchmark::measure(
            &mut Command::new("/usr/bin/false"),
            &work.path().join("fail.log"),
            Duration::from_secs(5)
        )
        .is_err()
    );
    assert!(
        benchmark::measure(
            Command::new("/bin/sleep").arg("2"),
            &work.path().join("timeout.log"),
            Duration::from_millis(30)
        )
        .is_err()
    );
}
#[test]
#[ignore = "memory workload invoked by per_child_measurement"]
fn measurement_child() {
    let n = std::env::var("MEASURE_MEMORY_MIB")
        .unwrap()
        .parse::<usize>()
        .unwrap()
        * 1024
        * 1024;
    let mut data = vec![0u8; n];
    for (i, x) in data.iter_mut().enumerate() {
        *x = std::hint::black_box((i % 251) as u8);
    }
    assert!(std::hint::black_box(data.iter().fold(0u64, |a, &b| a + u64::from(b))) > 0);
}
