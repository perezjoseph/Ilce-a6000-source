# Sony A6000 stock updater inspection

This Go command inventories the UFU container in the Sony ILCE-6000 Windows updater or in a standalone DAT. It opens a local file for reading and prints JSON. Use the full-file and UFU SHA-256 values to identify and compare artifacts. The command treats FDAT as opaque.

See [HDMI and recording](docs/hdmi-video.md) for the offline behavior model and plaintext ARM ELF inventory command.

## Build and test on Windows

Run these commands from this directory in PowerShell with Go 1.25 or newer.

```powershell
go test ./...
go vet ./...
go build -trimpath -o a6000-inspect.exe .
.\a6000-inspect.exe ..\Update_ILCE6000V321.exe
```

Run the stock regression test when the original updater and the standalone DAT are both available.

```powershell
$env:A6000_STOCK_DIR = (Resolve-Path ..).Path
go test -count=1 -run '^TestStock321$' -v
```

The standard test suite covers PE32 and PE32+ overlays, UFU framing, chunk length bounds, ambiguous containers, and offsets near scan block boundaries. For a short fuzz run, use `go test -run '^$' -fuzz '^Fuzz' -fuzztime 10s -parallel 2`.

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

The following are claims from the supplied project notes. Local verification covered the outer Windows PE and UFU only.

| Area | Evidence described in the notes |
|---|---|
| Partition layout | `partinf.conf` describes the AV system, root filesystem, Linux userland, and Android system as separate NAND partitions. [Firmware layout](https://github.com/RafalB82/sony-a6000-re/blob/master/docs/en/02-firmware-layout.md) |
| Video and audio | The notes describe ARM ELF scenario plug-ins with a `scenario_run` entry point. HDMI, audio, and movie recording are candidates for focused static analysis when plaintext plug-ins are available. [AV DSP and scenarios](https://github.com/RafalB82/sony-a6000-re/blob/master/docs/en/06-av-dsp-scenario.md) |
| Sensor and autofocus | The notes associate `dfe.bin` with sensor timing and phase-detect AF. They report an identical copy embedded in `av-cam.bin` and leave the active runtime copy unresolved. [DFE](https://github.com/RafalB82/sony-a6000-re/blob/master/docs/en/05-dfe.md) |
| Lens corrections | The notes connect lens position data with shading and aberration correction. [Lens control](https://github.com/RafalB82/sony-a6000-re/blob/master/docs/en/07-lens.md) |

[Sony's ILCE-6000 Windows firmware 3.21 listing](https://www.sony.com/electronics/support/e-mount-body-ilce-6000-series/ilce-6000/downloads/00015954) documents the release and its published size.
