fn main() {
    let arguments: Vec<_> = std::env::args_os().collect();
    // This is the process entry point, before any engine call or worker thread.
    match unsafe { uharc_compat::run_cli(&arguments) } {
        Ok(code) => std::process::exit(code),
        Err(error) => {
            eprintln!("uharc: {error}");
            std::process::exit(1);
        }
    }
}
