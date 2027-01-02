#![forbid(unsafe_code)]

mod lcd;
mod preflight;
mod qmp;

use anyhow::{bail, ensure, Context, Result};
use lcd::Screen;
use qmp::Monitor;
use serde_json::json;
use std::fs::{self, File};
use std::io::ErrorKind;
use std::os::unix::net::UnixStream;
use std::path::{Path, PathBuf};
use std::process::{Child, Command, ExitCode, Stdio};
use std::thread::sleep;
use std::time::{Duration, Instant};

const USAGE: &str = "firmware-test --fixture DIR --qemu PATH --output DIR [--timeout SECONDS]\nfirmware-test --fixture DIR --check-only";

struct Options {
    fixture: PathBuf,
    qemu: Option<PathBuf>,
    output: Option<PathBuf>,
    check_only: bool,
    timeout: Duration,
}

fn options() -> Result<Options> {
    let mut args = std::env::args_os().skip(1);
    let mut fixture = None;
    let mut qemu = None;
    let mut output = None;
    let mut check_only = false;
    let mut seconds = 300;
    while let Some(flag) = args.next() {
        if flag == "--check-only" {
            check_only = true;
            continue;
        }
        let value = args
            .next()
            .with_context(|| format!("missing value for {flag:?}\n{USAGE}"))?;
        match flag.to_str() {
            Some("--fixture") => fixture = Some(PathBuf::from(value)),
            Some("--qemu") => qemu = Some(PathBuf::from(value)),
            Some("--output") => output = Some(PathBuf::from(value)),
            Some("--timeout") => seconds = value.to_str().context("invalid timeout")?.parse()?,
            _ => bail!("unknown argument {flag:?}\n{USAGE}"),
        }
    }
    ensure!(seconds > 0, "--timeout must be positive");
    ensure!(
        check_only || (qemu.is_some() && output.is_some()),
        "{USAGE}"
    );
    Ok(Options {
        fixture: fixture.context(USAGE)?,
        qemu,
        output,
        check_only,
        timeout: Duration::from_secs(seconds),
    })
}

// Always reap this QEMU instance on ordinary failures (including timeouts).
struct Guest(Child);

impl Guest {
    fn check(&mut self) -> Result<()> {
        if let Some(status) = self.0.try_wait()? {
            bail!("QEMU exited with {status}; see qemu.log");
        }
        Ok(())
    }
}

impl Drop for Guest {
    fn drop(&mut self) {
        let _ = self.0.kill();
        let _ = self.0.wait();
    }
}

fn booted(ring: &[u8]) -> bool {
    let has = |message: &[u8]| ring.windows(message.len()).any(|s| s == message);
    has(b"Machine: ARM-CXD90014") && has(b"VFS: Mounted root (ext2 filesystem) on device 1:0")
}

struct TestRun {
    guest: Guest,
    monitor: Monitor,
    output: PathBuf,
    start: Instant,
    deadline: Instant,
}

impl TestRun {
    fn check(&mut self, stage: &str) -> Result<()> {
        self.guest.check()?;
        ensure!(
            Instant::now() < self.deadline,
            "timed out waiting for {stage}"
        );
        Ok(())
    }

    fn passed(&self, name: &str) {
        println!(
            "PASS  {name} ({:.1}s elapsed)",
            self.start.elapsed().as_secs_f64()
        );
    }

    fn await_kernel(&mut self, ring_file: &Path) -> Result<()> {
        loop {
            self.check("CXD90014 second-stage ext2 mount")?;
            // The stock board reserves a 128 KiB printk ring at this physical address.
            self.monitor.command(
                "pmemsave",
                json!({"val":0x834e0000u32,"size":0x20000,"filename":ring_file}),
            )?;
            if booted(&fs::read(ring_file)?) {
                self.passed("ARM-CXD90014 kernel mounted the stage-2 ext2 root");
                return Ok(());
            }
            sleep(Duration::from_millis(450));
        }
    }

    fn await_screen(
        &mut self,
        screen: Screen,
        evidence: &str,
        buttons: &[(Screen, &str)],
    ) -> Result<()> {
        let last = self.output.join("last-lcd.ppm");
        let stage = format!("{screen:?} LCD");
        let mut attempts = vec![0; buttons.len()];
        let mut previous_button = None;
        let mut starting_screen_since = None;
        loop {
            self.check(&stage)?;
            self.monitor.screenshot(&last)?;
            let ppm = fs::read(&last)?;
            let rgb = lcd::pixels(&ppm)?;
            if screen.matches(rgb) {
                if !evidence.is_empty() {
                    fs::copy(&last, self.output.join(evidence))?;
                }
                self.passed(&stage);
                return Ok(());
            }
            let button = buttons.iter().position(|(source, _)| source.matches(rgb));
            if button != previous_button {
                starting_screen_since = None;
                previous_button = button;
            }
            if let Some(index) = button {
                let (source, key) = buttons[index];
                // A slow host can queue a second MENU press before the guest
                // handles the first, toggling the menu closed again.
                let now = self.monitor.guest_cpu_time()?;
                let since = starting_screen_since.get_or_insert(now);
                let wait = if attempts[index] == 0 {
                    Duration::from_millis(250)
                } else {
                    Duration::from_secs(3)
                };
                if now.saturating_sub(*since) >= wait {
                    ensure!(
                        attempts[index] < 3,
                        "camera remained on {source:?} after three {key} presses"
                    );
                    if attempts[index] > 0 {
                        println!("Retry {key} after observing unchanged {source:?}");
                    }
                    self.monitor.tap(key)?;
                    attempts[index] += 1;
                    starting_screen_since = None;
                }
            }
            sleep(Duration::from_millis(400));
        }
    }
}

fn test_camera(fixture: &Path, qemu: &Path, output: &Path, timeout: Duration) -> Result<()> {
    fs::create_dir_all(output)?;
    let output = fs::canonicalize(output)?;
    // Require a fresh artifact directory so a failed run can never present old passes.
    ensure!(
        fs::read_dir(&output)?.next().is_none(),
        "--output directory must be empty: {}",
        output.display()
    );
    let private = tempfile::Builder::new()
        .prefix("ilce-")
        .tempdir_in("/tmp")?;
    let socket = private.path().join("qmp");
    let machine = format!(
        "sony-a6000,submicro=on,submicro-frames={0}/submicro_frames.bin,nand={0}/synth.nand,nand-snapshot=on,loader={0}/loader.cpio,preload={0}/handoff_80021000.bin@0x80021000",
        // QEMU's -M option syntax escapes a literal comma by doubling it.
        fixture.to_str().context("QEMU requires a UTF-8 fixture path")?.replace(',', ",,")
    );
    let log = File::create(output.join("qemu.log"))?;
    let start = Instant::now();
    let deadline = start.checked_add(timeout).context("timeout too large")?;
    let mut guest = Guest(
        Command::new(qemu)
            .args([
                "-M",
                &machine,
                "-m",
                "1G",
                "-icount",
                "shift=0,sleep=on",
                "-kernel",
            ])
            .arg(fixture.join("vmlinux.bin"))
            .args(["-display", "none", "-monitor", "none", "-qmp"])
            .arg(format!("unix:{},server=on,wait=off", socket.display()))
            .stdin(Stdio::null())
            .stdout(log.try_clone()?)
            .stderr(log)
            .spawn()
            .with_context(|| format!("starting {}", qemu.display()))?,
    );
    let stream = loop {
        guest.check()?;
        ensure!(Instant::now() < deadline, "QEMU monitor startup timed out");
        match UnixStream::connect(&socket) {
            Ok(stream) => break stream,
            Err(e) if matches!(e.kind(), ErrorKind::NotFound | ErrorKind::ConnectionRefused) => {
                sleep(Duration::from_millis(100))
            }
            Err(e) => return Err(e.into()),
        }
    };
    let monitor = Monitor::new(stream, deadline)?;
    let mut run = TestRun {
        guest,
        monitor,
        output,
        start,
        deadline,
    };
    run.await_kernel(&private.path().join("ring.bin"))?;
    run.await_screen(Screen::Shooting, "shooting.ppm", &[])?;
    run.await_screen(Screen::Menu24M, "menu-24m.ppm", &[(Screen::Shooting, "m")])?;
    run.await_screen(
        Screen::ImageSize,
        "image-size.ppm",
        // If a delayed MENU press closed the menu, reopen it from the shooting LCD.
        &[(Screen::Menu24M, "ret"), (Screen::Shooting, "m")],
    )?;
    run.await_screen(Screen::Highlight12M, "", &[(Screen::ImageSize, "down")])?;
    run.await_screen(
        Screen::Menu12M,
        "menu-12m.ppm",
        &[(Screen::Highlight12M, "ret")],
    )?;
    Ok(())
}

fn run() -> Result<()> {
    if std::env::args_os().nth(1).as_deref() == Some(std::ffi::OsStr::new("--help")) {
        println!("{USAGE}");
        return Ok(());
    }
    let options = options()?;
    let fixture = fs::canonicalize(&options.fixture)
        .with_context(|| format!("opening fixture {}", options.fixture.display()))?;
    let start = Instant::now();
    preflight::check(&fixture)?;
    println!(
        "PASS  firmware preflight ({:.3}s)",
        start.elapsed().as_secs_f64()
    );
    if !options.check_only {
        test_camera(
            &fixture,
            options.qemu.as_deref().context(USAGE)?,
            options.output.as_deref().context(USAGE)?,
            options.timeout,
        )?;
    }
    Ok(())
}

fn main() -> ExitCode {
    match run() {
        Ok(()) => ExitCode::SUCCESS,
        Err(error) => {
            eprintln!("firmware-test: {error:#}");
            ExitCode::FAILURE
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn loader_or_wrong_root_does_not_pass() {
        assert!(!booted(b"Machine: ARM-CXD90014"));
        assert!(!booted(
            b"VFS: Mounted root (ext2 filesystem) on device 1:0"
        ));
        assert!(!booted(
            b"Machine: ARM-CXD90014\0VFS: Mounted root (ext2 filesystem) on device 2:1"
        ));
        assert!(booted(
            b"x\0Machine: ARM-CXD90014\n...VFS: Mounted root (ext2 filesystem) on device 1:0."
        ));
    }
}
