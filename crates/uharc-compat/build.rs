use std::{env, fs, path::PathBuf, process::Command};

fn run(command: &mut Command) {
    let status = command
        .status()
        .expect("could not launch Apple command-line tools");
    assert!(status.success(), "command failed: {command:?}");
}

fn main() {
    assert_eq!(
        env::var("TARGET").unwrap(),
        "aarch64-apple-darwin",
        "the transitional C bridge currently builds for macOS ARM64; uharc-core is portable"
    );
    assert_eq!(
        env::var("HOST").unwrap(),
        env::var("TARGET").unwrap(),
        "cross-compilation of the transitional C bridge is not configured"
    );
    let root = PathBuf::from(env::var_os("CARGO_MANIFEST_DIR").unwrap()).join("../..");
    let output = PathBuf::from(env::var_os("OUT_DIR").unwrap());
    println!("cargo:rerun-if-changed={}", root.join("src").display());
    println!("cargo:rerun-if-changed=tests/oracle.c");
    println!("cargo:rerun-if-env-changed=MACOSX_DEPLOYMENT_TARGET");
    let deployment = env::var("MACOSX_DEPLOYMENT_TARGET").unwrap_or_else(|_| "11.0".into());
    let optimized = env::var("PROFILE").unwrap() == "release";
    let mut sources = Vec::new();
    for directory in [root.join("src"), root.join("src/uha04")] {
        for entry in fs::read_dir(directory).unwrap() {
            let path = entry.unwrap().path();
            if path.extension().is_some_and(|extension| extension == "c")
                && !matches!(
                    path.file_name().unwrap().to_str(),
                    Some("crc32.c" | "rle.c")
                )
            {
                sources.push(path);
            }
        }
    }
    sources.sort();
    if env::var_os("CARGO_FEATURE_C_ORACLE").is_some() {
        sources
            .push(PathBuf::from(env::var_os("CARGO_MANIFEST_DIR").unwrap()).join("tests/oracle.c"));
    }
    let mut objects = Vec::new();
    for (index, source) in sources.iter().enumerate() {
        let object = output.join(format!(
            "{index}-{}.o",
            source.file_stem().unwrap().to_string_lossy()
        ));
        let mut compiler = Command::new("xcrun");
        compiler
            .args([
                "clang",
                "-std=c99",
                "-fno-strict-aliasing",
                "-arch",
                "arm64",
            ])
            .arg(if optimized { "-O3" } else { "-O1" })
            .arg(format!("-mmacosx-version-min={deployment}"))
            .arg("-I")
            .arg(root.join("src"))
            .arg("-I")
            .arg(root.join("src/uha04"));
        if source.file_name().unwrap() == "uharc.c" {
            compiler.arg("-Dmain=uharc_c_main");
        }
        run(compiler.arg("-c").arg(source).arg("-o").arg(&object));
        objects.push(object);
    }
    let library = output.join("libuharc_legacy.a");
    if library.exists() {
        fs::remove_file(&library).unwrap();
    }
    run(Command::new("xcrun")
        .args(["ar", "crs"])
        .arg(&library)
        .args(objects));
    println!("cargo:rustc-link-search=native={}", output.display());
    println!("cargo:rustc-link-lib=static=uharc_legacy");
    println!("cargo:rustc-link-lib=m");
}
