# Sony A6000 firmware inspection

The Rust inspector inventories the UFU container in the Sony ILCE-6000 Windows updater or in a standalone DAT. It opens a local file for reading and prints JSON. Use the full-file and UFU SHA-256 values to identify and compare artifacts. The command treats FDAT as opaque.

Run `cargo run --locked -- firmware ../outDir` to analyze an extracted 3.21 firmware tree. [Stock inspection report](tests/fixtures/stock321.json)

The Rust AV module models HDMI and recording behavior offline. Run `cargo run --locked -- av-elf path/to/scenario.so` to inspect a supplied plaintext ARM module. [HDMI and recording guide](docs/hdmi-video.md)

The GitHub Actions workflow boots stock firmware or a candidate build in QEMU and checks camera controls on Linux. Supply a prepared firmware fixture for this job. [Linux firmware test guide](docs/firmware-ci.md) · [Workflow](.github/workflows/firmware.yml)

## Build and test

Run these commands from this directory on Linux or Windows. With rustup installed, Cargo uses the Rust version pinned in `rust-toolchain.toml`.

```sh
cargo test --locked
cargo clippy --locked --all-targets -- -D warnings
cargo build --locked --release
```

To inspect a stock updater saved in the parent directory, run `cargo run --locked --release -- ../Update_ILCE6000V321.exe`.

With PowerShell, Python 3, and Rust installed, run `./build/check.ps1` to test and lint the inspector and run the encoder checks.

Run the remaining Linux CI checks for the Python encoder and the Rust QEMU runner with these commands.

```sh
python3 tests/test_tpzl_encode.py
cargo test --locked --manifest-path ci/firmware-test/Cargo.toml
```

When the original updater, standalone DAT, and extracted image tree are available, set `A6000_STOCK_DIR` and `A6000_OUT_DIR` to include them in the regression tests. For the usual directory layout, run the following command on Linux.

```sh
A6000_STOCK_DIR=.. A6000_OUT_DIR=../outDir cargo test --locked --release
```

In PowerShell, set the same variables before running Cargo.

```powershell
$env:A6000_STOCK_DIR = (Resolve-Path ..).Path
$env:A6000_OUT_DIR = (Resolve-Path ../outDir).Path
cargo test --locked --release
```

The standard test suite covers PE32 and PE32+ overlays, UFU framing, chunk length bounds, ambiguous containers, and offsets near scan block boundaries.

On Linux with nightly Rust and `cargo-fuzz` installed, run the parser fuzz tests from this directory. Both targets start with a synthetic fixture.

```sh
cargo +nightly fuzz run ufu -- -max_total_time=20 -max_len=65536
cargo +nightly fuzz run warm_boot -- -max_total_time=20 -max_len=65536
```

The JSON field `ufu.offset` is relative to the input file. The chunk `header_offset` and `data_offset` fields are relative to the start of the UFU container. Offsets and lengths are in bytes. The PE scan covers the overlay after the file-backed sections up to the certificate table, or to EOF if the PE has no certificate table. The scanner skips the contents of each well-framed container during the search for additional top-level candidates.

## Stock Windows 3.21 findings

The local Windows installer is 216,393,792 bytes. Windows verified its Sony Corporation Authenticode signature. The executable's version resource identifies the Windows package extractor as `PackmanExtractor.exe`. REA identified a PE32 x86 image and recorded 172 standard imports, 92 delay-load imports, and 202 resource entries. Those directories describe the Windows packaging application and provide static evidence only.

| REA inspection | Evidence |
|---|---|
| PE identity and artifact inventory | `ev_14adf450370f0299ada5119814ea1e2aa83484cc7a9bb2761b9f3c5be865909c` |
| Standard and delay-load imports | `ev_54fcbf8ff08ebc293346da3af1f971ccce9b234c817b8a1a4f7b73cc3a588c8a` |
| PE resource directory | `ev_71c9e9abd7894deb1126e66c8dee3fd8702f795d64e91f7f93a9e78b28e4977e` |

The embedded UFU starts at executable offset `0x80242` and spans 212,988,056 bytes. Its SHA-256 equals that of the standalone stock DAT. FDAT's first byte is at executable offset `0x802CE`.

| Chunk | Header offset in UFU | Data offset in UFU | Data bytes |
|---|---:|---:|---:|
| DATV | `0x08` | `0x10` | 4 |
| PROV | `0x14` | `0x1C` | 4 |
| UDID | `0x20` | `0x28` | 92 |
| FDAT | `0x84` | `0x8C` | 212,987,904 |
| DEND | `0xCB1F08C` | `0xCB1F094` | 4 |

| Artifact | SHA-256 |
|---|---|
| `Update_ILCE6000V321.exe` | `0c3e61b03daafa469f4dfcb04decf0983088e609d7c32a29f356dab57ce45d57` |
| Embedded UFU and `FirmwareData_ILCE6000V321.dat` | `29aef21ab9b5c2e98388974ac9749c2cbfb1815273b444e62f2e41398aa8892f` |

## Camera-side reference map

The following are claims from the supplied project notes.

| Area | Evidence described in the notes |
|---|---|
| Partition layout | `partinf.conf` describes the AV system, root filesystem, Linux userland, and Android system as separate NAND partitions. [Firmware layout](https://github.com/RafalB82/sony-a6000-re/blob/master/docs/en/02-firmware-layout.md) |
| Video and audio | The notes describe ARM ELF scenario plug-ins with a `scenario_run` entry point. HDMI, audio, and movie recording are candidates for focused static analysis when plaintext plug-ins are available. [AV DSP and scenarios](https://github.com/RafalB82/sony-a6000-re/blob/master/docs/en/06-av-dsp-scenario.md) |
| Sensor and autofocus | The notes associate `dfe.bin` with sensor timing and phase-detect AF. They report an identical copy embedded in `av-cam.bin` and leave the active runtime copy unresolved. [DFE](https://github.com/RafalB82/sony-a6000-re/blob/master/docs/en/05-dfe.md) |
| Lens corrections | The notes connect lens position data with shading and aberration correction. [Lens control](https://github.com/RafalB82/sony-a6000-re/blob/master/docs/en/07-lens.md) |

[Sony's ILCE-6000 Windows firmware 3.21 listing](https://www.sony.com/electronics/support/e-mount-body-ilce-6000-series/ilce-6000/downloads/00015954) documents the release and its published size.
