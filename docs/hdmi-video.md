# Sony A6000 HDMI and video recording

## What the available evidence supports

The workspace contains the stock 3.21 Windows update executable and its UFU container. The camera-side AV modules are inside FDAT, which the local tooling treats as opaque. The analysis below uses the linked firmware notes and Sony's user-facing documentation. Native AV function behavior and hardware timing remain unverified.

| Area | Evidence | Remaining question |
|---|---|---|
| HDMI overlays | The Smart Remote Control analysis describes a per-device OSD path. With HDMI info off, the app suppresses the HDMI overlay and selects the panel for its display output. The companion hardware notes report keeping their app status overlay on the camera panel while leaving it out of HDMI. [App internals](https://github.com/RafalB82/sony-a6000-re/blob/master/docs/en/21-src-internals.md) · [Hardware notes, section 3](https://github.com/RafalB82/sony-a6000-re/blob/master/docs/en/20-lan-control-app.md) | Mapping the app calls to the native display manager and AV scenario. Ordinary Android views may follow a different routing path. |
| HDMI signal | Sony lists Auto, 1080p, and 1080i as resolution choices. [Sony HDMI Resolution guide](https://helpguide.sony.net/gbmig/45349331/v1/en/contents/TP0000508318.html) | Sink negotiation, live HDMI timing, and video changes while recording. |
| Video recording | Sony lists XAVC S, AVCHD, and MP4 presets, Dual Video REC restrictions, and MOVIE-button gating. XAVC S offers nominal 60p, 30p, and 24p in NTSC and 50p and 25p in PAL. [Sony Help Guide, sections 101, 102, and 108](https://helpguide.sony.net/ilc/1430/v1/en/print.html) · [Sony 3.21 release notes](https://www.sony.com/electronics/support/e-mount-body-ilce-6000-series/ilce-6000/downloads/00015954) | Command and response formats, recorder lifecycle, measured rates and behavior when HDMI is attached. |
| Native AV control | The notes report ARM EABI5 scenario plug-ins under `/usr/scenario/`, with `scenario_run` and OSAL messaging. An independent stock 3.21 inventory records the HDMI, video, and movie-recording plug-ins by name. The three AVC encoder variants listed in the notes are candidates. [AV DSP and scenarios](https://github.com/RafalB82/sony-a6000-re/blob/master/docs/en/06-av-dsp-scenario.md) · [Stock 3.21 inventory](https://github.com/nicolvus/a6000-fw-decomp/blob/a16f4bfa2aaa1fa1e7b7607fb22646f3c3ae7c30/analysis/s50/shared/sha256-initial.txt#L561) | Verify file identity from the ELF bytes, then trace the prototype, call arguments, dispatchers, and selected encoder. |

## Build and test

The `av` package is an independent Go model for offline tests. It exposes per-output OSD policy, documented recording presets, Dual Video REC availability, and MOVIE-button start permission. Each positive rule is tied to the sources above. It neither renders HDMI nor encodes video, and its API defines no camera ABI.

Run these commands from the repository directory on Windows.

```powershell
go test ./...
go vet ./...
go build -trimpath -o a6000-inspect.exe .
```

The recording table distinguishes interlaced field-rate labels from progressive frame-rate labels and average bit rates from maximums. The HDMI model implements only the app branch described for Info Display Off. Info Display On leaves routing to the caller.

The tests exercise both video systems, all three recording formats, overlay policy, and MOVIE-button gating. Synthetic ELF tests cover a Thumb-tagged export, OSAL imports, and malformed or unsupported inputs. The Windows CLI and REA also agreed on the SHA-256 and absence of a dynamic symbol table on a separately cross-compiled ARM fixture. That REA record, `ev_d8319c5e61915d53b9f3bad9f0d3ca6c8de8ff4ab93a03c7422583df90ee0bb5`, describes the fixture only.

## Plaintext module provenance

The independent stock 3.21 file inventory records these paths and SHA-256 values. The values below are published fingerprints for identifying supplied files. [Stock 3.21 checksums](https://github.com/nicolvus/a6000-fw-decomp/blob/a16f4bfa2aaa1fa1e7b7607fb22646f3c3ae7c30/analysis/s50/shared/sha256-initial.txt#L561)

| Path on camera | Bytes | Published SHA-256 |
|---|---:|---|
| `/usr/scenario/AVBB_SCN_START_HDMI.so` | 21,526 | `ef98b196e18e1ce5f615c68a69c3151bf1c32d4a68bd9cd28f2c9048efeb32c0` |
| `/usr/scenario/CAMERA_SCN_MOVIE_REC_START.so` | 8,809 | `c0cb04f1f6747c95146e150472eef610b14aaf32091fcdd08d56f7a1cf0c0f49` |
| `/usr/scenario/AVBB_SCN_START_VIDEO.so` | 12,492 | `31f3387d01f6237068070343fd6478e9ba0cd31af67fe9cc0af20b0945c73821` |

The digest-matched movie plug-in metadata identifies an ARM ELF32 shared object with a `scenario_run` export and a dependency on `libosal_uipc.so`. Its imported OSAL symbols are `osal_valloc_msg_wait`, `osal_free_msg`, `osal_snd_msg`, `osal_snd_sync_msg`, `osal_snd_sync_direct`, and `osal_rcv_msg_tmo`. These imports give starting points for call-site analysis once the executable bytes are available. [Published movie ELF metadata](https://github.com/nicolvus/a6000-fw-decomp/blob/a16f4bfa2aaa1fa1e7b7607fb22646f3c3ae7c30/analysis/elf-cache/6870c19293b708bdd4649acf1a0c60c9d8c3b792f3d8e94e8f638c32d19e2a8d-c0cb04f1f6747c95146e150472eef610b14aaf32091fcdd08d56f7a1cf0c0f49.json)

The published camera extraction directory contains a manifest and a README. Its ELF copies are kept outside Git. The releases of the supplied notes list packed update images and work partitions. The requested plaintext ELF files are still needed for local decompilation. [Camera extraction inventory](https://github.com/nicolvus/a6000-fw-decomp/tree/a16f4bfa2aaa1fa1e7b7607fb22646f3c3ae7c30/analysis/camera-extract) · [Reference releases](https://github.com/RafalB82/sony-a6000-re/releases)

## Continue with supplied plaintext modules

Run the inspector against an existing local ARM ELF module to record its fingerprint, dynamic `scenario_run` export, and matching OSAL imports when these symbols are present.

```powershell
.\a6000-inspect.exe av-elf C:\path\to\scenario.so
```

The command reads the ELF and emits JSON. The raw symbol value preserves the ARM Thumb flag when present. Dynamic symbol evidence describes the file's linking interface. Call relationships and runtime behavior require further analysis.

Suggested first inputs are the actual HDMI and recording plug-ins from `/usr/scenario/`, followed by `/usr/bin/scenario.elf` and `/usr/lib/libsencore.so`. Open each confirmed input with REA and inspect the `scenario_run` entry, its callers in the harness, and its calls to the OSAL layer. Trace argument construction and result handling before defining native message structures. The unwrapped `av-cam.bin` is useful separately if its architecture and load mapping can be established.
