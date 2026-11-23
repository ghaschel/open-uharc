use std::{io::Write, process::ExitCode};

fn main() -> ExitCode {
    uharc_engine::platform::process::restore_inherited_sigpipe();
    let code = match uharc_engine::app::run(std::env::args_os()) {
        Ok(outcome) => outcome.exit_code(),
        Err(error) => {
            let _ = writeln!(std::io::stderr().lock(), "Error: {error}");
            error.exit_code()
        }
    };
    ExitCode::from(code)
}
