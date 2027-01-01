#![forbid(unsafe_code)]

use a6000_inspect::{avelf, firmware, updater, warmboot};
use anyhow::{bail, ensure, Context, Result};
use serde::Serialize;
use std::{
    env,
    ffi::OsString,
    fs::File,
    io::{self, BufWriter, Read, Write},
    path::Path,
    process::ExitCode,
};

const USAGE: &str = "usage: a6000-inspect <Sony updater.exe or firmware.dat>\n       a6000-inspect av-elf <plaintext ARM ELF>\n       a6000-inspect firmware|verify-images <outDir>";

fn write_report(writer: &mut impl Write, report: &impl Serialize) -> Result<()> {
    serde_json::to_writer_pretty(&mut *writer, report)?;
    writeln!(writer)?;
    writer.flush()?;
    Ok(())
}

fn run(args: &[OsString], writer: &mut impl Write) -> Result<()> {
    let (path, elf_mode) = match args {
        [path] => (Path::new(path), false),
        [cmd, path] if cmd == "av-elf" => (Path::new(path), true),
        [cmd, path] if cmd == "firmware" => {
            return write_report(writer, &firmware::inspect_tree(Path::new(path))?);
        }
        [cmd, path] if cmd == "verify-images" => {
            return write_report(writer, &warmboot::verify_images(Path::new(path))?);
        }
        _ => bail!(USAGE),
    };
    let mut file = File::open(path).with_context(|| format!("opening {}", path.display()))?;
    let meta = file.metadata()?;
    ensure!(meta.is_file(), "{path:?} is not a regular file");
    if elf_mode {
        let mut data = Vec::new();
        file.read_to_end(&mut data)?;
        write_report(writer, &avelf::inspect(&data)?)
    } else {
        write_report(writer, &updater::inspect(&mut file, meta.len())?)
    }
}

fn main() -> ExitCode {
    let args: Vec<_> = env::args_os().skip(1).collect();
    match run(&args, &mut BufWriter::new(io::stdout().lock())) {
        Ok(()) => ExitCode::SUCCESS,
        Err(err) => {
            eprintln!("{err:#}");
            ExitCode::FAILURE
        }
    }
}
