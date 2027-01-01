//! Models of the ILCE-6000 recording menu and AV start scenarios.

use anyhow::{bail, Result};
use std::{fmt, str::FromStr};

#[derive(Debug, PartialEq, Eq, Clone, Copy)]
pub enum HdmiOverlayPlan {
    LeaveOverlayRouting,
    SuppressHdmiOverlayAndSelectPanel,
}

pub fn hdmi_overlay(show_info: bool) -> HdmiOverlayPlan {
    if show_info {
        HdmiOverlayPlan::LeaveOverlayRouting
    } else {
        HdmiOverlayPlan::SuppressHdmiOverlayAndSelectPanel
    }
}

#[derive(Debug, PartialEq, Eq, Clone, Copy)]
pub enum VideoSystem {
    Ntsc,
    Pal,
}

impl FromStr for VideoSystem {
    type Err = anyhow::Error;
    fn from_str(s: &str) -> Result<Self> {
        match s {
            "NTSC" => Ok(Self::Ntsc),
            "PAL" => Ok(Self::Pal),
            _ => bail!("unknown video system {s:?}"),
        }
    }
}

impl fmt::Display for VideoSystem {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::Ntsc => "NTSC",
            Self::Pal => "PAL",
        })
    }
}

#[derive(Debug, PartialEq, Eq, Clone, Copy)]
pub enum FileFormat {
    XavcS,
    Avchd,
    Mp4,
}

impl FromStr for FileFormat {
    type Err = anyhow::Error;
    fn from_str(s: &str) -> Result<Self> {
        match s {
            "XAVC S" => Ok(Self::XavcS),
            "AVCHD" => Ok(Self::Avchd),
            "MP4" => Ok(Self::Mp4),
            _ => bail!("unknown file format {s:?}"),
        }
    }
}

impl fmt::Display for FileFormat {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::XavcS => "XAVC S",
            Self::Avchd => "AVCHD",
            Self::Mp4 => "MP4",
        })
    }
}

#[derive(Debug, PartialEq, Eq, Clone, Copy)]
pub enum ScanMode {
    Progressive,
    Interlaced,
}

#[derive(Debug, PartialEq, Eq, Clone, Copy)]
pub enum BitrateKind {
    Average,
    Maximum,
}

#[derive(Debug, PartialEq, Eq, Clone)]
pub struct RecordingPreset {
    pub name: String,
    pub width: u16,
    pub height: u16,
    pub scan: ScanMode,
    /// Fields per second for interlaced modes, frames per second for progressive.
    pub nominal_rate: u8,
    pub mbps: u8,
    pub bitrate_kind: BitrateKind,
    pub default: bool,
}

fn hd_preset(
    rate: u8,
    scan: ScanMode,
    mbps: u8,
    kind: BitrateKind,
    suffix: &str,
    default: bool,
) -> RecordingPreset {
    let scan_label = match scan {
        ScanMode::Progressive => 'p',
        ScanMode::Interlaced => 'i',
    };
    RecordingPreset {
        name: format!("{rate}{scan_label} {mbps}M{suffix}"),
        width: 1920,
        height: 1080,
        scan,
        nominal_rate: rate,
        mbps,
        bitrate_kind: kind,
        default,
    }
}

/// Returns the camera menu's ordered presets for the selected system and format.
pub fn recording_presets(system: VideoSystem, format: FileFormat) -> Vec<RecordingPreset> {
    use BitrateKind::{Average, Maximum};
    use ScanMode::{Interlaced, Progressive};
    let (high, standard, cinema) = match system {
        VideoSystem::Ntsc => (60, 30, 24),
        VideoSystem::Pal => (50, 25, 25),
    };
    match format {
        FileFormat::XavcS => {
            let mut presets = vec![
                hd_preset(high, Progressive, 50, Average, "", true),
                hd_preset(standard, Progressive, 50, Average, "", false),
            ];
            if standard != cinema {
                presets.push(hd_preset(cinema, Progressive, 50, Average, "", false));
            }
            presets
        }
        FileFormat::Avchd => vec![
            hd_preset(high, Interlaced, 24, Maximum, "(FX)", false),
            hd_preset(high, Interlaced, 17, Average, "(FH)", true),
            hd_preset(high, Progressive, 28, Maximum, "(PS)", false),
            hd_preset(cinema, Progressive, 24, Maximum, "(FX)", false),
            hd_preset(cinema, Progressive, 17, Average, "(FH)", false),
        ],
        FileFormat::Mp4 => vec![
            RecordingPreset {
                name: "1440x1080 12M".into(),
                width: 1440,
                height: 1080,
                scan: Progressive,
                nominal_rate: standard,
                mbps: 12,
                bitrate_kind: Average,
                default: true,
            },
            RecordingPreset {
                name: "VGA 3M".into(),
                width: 640,
                height: 480,
                scan: Progressive,
                nominal_rate: standard,
                mbps: 3,
                bitrate_kind: Average,
                default: false,
            },
        ],
    }
}

/// Resolves the request to record an additional MP4 alongside the named preset.
pub fn dual_recording_enabled(
    system: VideoSystem,
    format: FileFormat,
    name: &str,
    requested: bool,
) -> Result<bool> {
    let preset = recording_presets(system, format)
        .into_iter()
        .find(|p| p.name == name)
        .ok_or_else(|| {
            anyhow::anyhow!("unknown {format} recording preset {name:?} for {system}")
        })?;
    let high_progressive = preset.scan == ScanMode::Progressive && preset.nominal_rate >= 50;
    Ok(requested && format != FileFormat::Mp4 && !high_progressive)
}

pub fn allows_movie_button_start(movie_mode_only: bool, in_movie_mode: bool) -> bool {
    !movie_mode_only || in_movie_mode
}

/// OSAL results for CAMERA_SCN_MOVIE_REC_START. Zero denotes success.
#[derive(Debug, Default, Clone, Copy)]
pub struct MovieExchange {
    pub config_send: i32,
    pub start_send: i32,
    pub receive: i32,
    pub free: i32,
    pub reply_type: u8,
    pub reply_code: u16,
}

/// Updates payload byte zero and returns the scenario result and optional
/// configuration message. The start exchange can succeed independently of configuration.
pub fn movie_start(payload: &mut [u8], exchange: MovieExchange) -> (i32, Option<[u8; 23]>) {
    if payload.len() != 3 {
        return (-1, None);
    }
    let config = (payload[0] < 4 && payload[1] < 4 && payload[2] < 3).then(|| {
        let mut msg = [0; 23];
        msg[0] = 5;
        msg[3] = 0x40;
        msg[8..11].copy_from_slice(payload);
        msg
    });
    let reply_ok = exchange.reply_type != 1 || exchange.reply_code == 0x3001;
    let started =
        exchange.start_send == 0 && exchange.receive == 0 && reply_ok && exchange.free == 0;
    payload[0] = u8::from(started || (config.is_some() && exchange.config_send == 0));
    (1, config)
}

/// Simulates AVBB_SCN_START_HDMI at ELF offset 0x257c. The backup byte comes
/// from key 0x10a0000. The callback receives None for no-argument calls and
/// returns true for a nonzero helper result.
pub fn start_hdmi(
    payload: &[u8],
    backup: u8,
    mut call: impl FnMut(&str, Option<u8>) -> bool,
) -> i32 {
    if payload.len() != 5 {
        return -1;
    }
    for (name, error) in [
        ("PinConnect_VDF_to_HDMI", 1),
        ("CheckPinUnConnectADF_to_HDMI", 2),
        ("PinConnect_ADF_to_HDMI", 3),
    ] {
        if !call(name, None) {
            return error;
        }
    }
    if backup == 1 && !call("PinConnect_SubVDF_to_SubHDMI", None) {
        return 7;
    }
    if !call("SetCableHDMI", Some(0)) {
        return 4;
    }
    let (mode, format, enabled) = match payload[0] {
        mode @ (5 | 6) => (2u8, mode - 4, 1),
        mode => (mode, 0, 0),
    };
    if !call("SetResolHDMI", Some(mode.wrapping_add(1))) {
        return 5;
    }
    if backup == 1 {
        if !call("Set3dFromat", Some(format)) {
            return 8;
        }
        if !call("Set3dOperatingMode", Some(enabled)) {
            return 9;
        }
    }
    if !call("SetCableHDMI", Some(1)) {
        return 6;
    }
    0
}

#[cfg(test)]
mod tests {
    use super::*;
    use BitrateKind::{Average, Maximum};
    use FileFormat::{Avchd, Mp4, XavcS};
    use ScanMode::{Interlaced, Progressive};
    use VideoSystem::{Ntsc, Pal};

    #[test]
    fn hdmi_overlay_policy() {
        assert_eq!(
            hdmi_overlay(false),
            HdmiOverlayPlan::SuppressHdmiOverlayAndSelectPanel
        );
        assert_eq!(hdmi_overlay(true), HdmiOverlayPlan::LeaveOverlayRouting);
    }

    #[test]
    fn recording_presets_match_the_menu() {
        for (sys, format, names, default) in [
            (
                Ntsc,
                XavcS,
                &["60p 50M", "30p 50M", "24p 50M"][..],
                "60p 50M",
            ),
            (Pal, XavcS, &["50p 50M", "25p 50M"], "50p 50M"),
            (
                Ntsc,
                Avchd,
                &[
                    "60i 24M(FX)",
                    "60i 17M(FH)",
                    "60p 28M(PS)",
                    "24p 24M(FX)",
                    "24p 17M(FH)",
                ],
                "60i 17M(FH)",
            ),
            (
                Pal,
                Avchd,
                &[
                    "50i 24M(FX)",
                    "50i 17M(FH)",
                    "50p 28M(PS)",
                    "25p 24M(FX)",
                    "25p 17M(FH)",
                ],
                "50i 17M(FH)",
            ),
            (Ntsc, Mp4, &["1440x1080 12M", "VGA 3M"], "1440x1080 12M"),
            (Pal, Mp4, &["1440x1080 12M", "VGA 3M"], "1440x1080 12M"),
        ] {
            let presets = recording_presets(sys, format);
            assert!(presets
                .iter()
                .map(|p| p.name.as_str())
                .eq(names.iter().copied()));
            assert!(presets
                .iter()
                .filter(|p| p.default)
                .map(|p| p.name.as_str())
                .eq([default]));
        }
    }

    #[test]
    fn recording_preset_metadata() {
        for (
            sys,
            format,
            index,
            name,
            width,
            height,
            scan,
            nominal_rate,
            mbps,
            bitrate_kind,
            default,
        ) in [
            (
                Ntsc,
                Avchd,
                0,
                "60i 24M(FX)",
                1920,
                1080,
                Interlaced,
                60,
                24,
                Maximum,
                false,
            ),
            (
                Pal,
                Avchd,
                1,
                "50i 17M(FH)",
                1920,
                1080,
                Interlaced,
                50,
                17,
                Average,
                true,
            ),
            (
                Ntsc,
                XavcS,
                2,
                "24p 50M",
                1920,
                1080,
                Progressive,
                24,
                50,
                Average,
                false,
            ),
            (
                Pal,
                Mp4,
                1,
                "VGA 3M",
                640,
                480,
                Progressive,
                25,
                3,
                Average,
                false,
            ),
            (
                Ntsc,
                Mp4,
                0,
                "1440x1080 12M",
                1440,
                1080,
                Progressive,
                30,
                12,
                Average,
                true,
            ),
        ] {
            assert_eq!(
                recording_presets(sys, format)[index],
                RecordingPreset {
                    name: name.into(),
                    width,
                    height,
                    scan,
                    nominal_rate,
                    mbps,
                    bitrate_kind,
                    default,
                }
            );
        }
    }

    #[test]
    fn dual_recording_and_invalid_requests() {
        for (sys, format, name, requested, expected) in [
            (Ntsc, XavcS, "60p 50M", true, false),
            (Pal, XavcS, "50p 50M", true, false),
            (Pal, XavcS, "25p 50M", true, true),
            (Ntsc, XavcS, "24p 50M", true, true),
            (Ntsc, Avchd, "60p 28M(PS)", true, false),
            (Pal, Avchd, "50p 28M(PS)", true, false),
            (Ntsc, Avchd, "60i 24M(FX)", true, true),
            (Pal, Avchd, "50i 17M(FH)", true, true),
            (Pal, Avchd, "25p 17M(FH)", false, false),
            (Ntsc, Mp4, "1440x1080 12M", true, false),
        ] {
            assert_eq!(
                dual_recording_enabled(sys, format, name, requested).unwrap(),
                expected
            );
        }
        assert!("".parse::<VideoSystem>().is_err());
        assert!("HEVC".parse::<FileFormat>().is_err());
        assert!(dual_recording_enabled(Pal, XavcS, "60p 50M", false).is_err());
        assert!(dual_recording_enabled(Ntsc, XavcS, "2160p", true).is_err());
    }

    #[test]
    fn movie_button_start_policy() {
        for (movie_only, movie_mode, result) in [
            (false, false, true),
            (false, true, true),
            (true, false, false),
            (true, true, true),
        ] {
            assert_eq!(allows_movie_button_start(movie_only, movie_mode), result);
        }
    }

    #[test]
    fn hdmi_start_sequence_and_failures() {
        assert_eq!(start_hdmi(&[], 0, |_, _| panic!("unexpected callback")), -1);
        for (mode, backup, expected) in [
            (
                5,
                1,
                vec![
                    ("SetCableHDMI", 0),
                    ("SetResolHDMI", 3),
                    ("Set3dFromat", 1),
                    ("Set3dOperatingMode", 1),
                    ("SetCableHDMI", 1),
                ],
            ),
            (
                6,
                1,
                vec![
                    ("SetCableHDMI", 0),
                    ("SetResolHDMI", 3),
                    ("Set3dFromat", 2),
                    ("Set3dOperatingMode", 1),
                    ("SetCableHDMI", 1),
                ],
            ),
            (
                3,
                0,
                vec![
                    ("SetCableHDMI", 0),
                    ("SetResolHDMI", 4),
                    ("SetCableHDMI", 1),
                ],
            ),
            (
                255,
                0,
                vec![
                    ("SetCableHDMI", 0),
                    ("SetResolHDMI", 0),
                    ("SetCableHDMI", 1),
                ],
            ),
        ] {
            let mut calls = Vec::new();
            let rc = start_hdmi(&[mode, 0, 0, 0, 0], backup, |name, value| {
                if let Some(v) = value {
                    calls.push((name.to_owned(), v));
                }
                true
            });
            assert_eq!(rc, 0);
            assert!(calls
                .iter()
                .map(|(name, value)| (name.as_str(), *value))
                .eq(expected));
        }
        for (fail, error) in [1, 2, 3, 7, 4, 5, 8, 9, 6].into_iter().enumerate() {
            let mut calls = 0;
            assert_eq!(
                start_hdmi(&[0; 5], 1, |_, _| {
                    calls += 1;
                    calls != fail + 1
                }),
                error
            );
            assert_eq!(calls, fail + 1);
        }
    }

    #[test]
    fn movie_start_exchange() {
        assert_eq!(movie_start(&mut [], MovieExchange::default()), (-1, None));
        let ok = MovieExchange::default();
        for (input, exchange, has_config, result) in [
            (
                [3, 3, 2],
                MovieExchange {
                    start_send: 1,
                    ..ok
                },
                true,
                1,
            ),
            (
                [3, 3, 2],
                MovieExchange {
                    config_send: 1,
                    receive: 1,
                    ..ok
                },
                true,
                0,
            ),
            (
                [4, 0, 0],
                MovieExchange {
                    reply_type: 1,
                    reply_code: 0x3001,
                    ..ok
                },
                false,
                1,
            ),
            (
                [0, 4, 0],
                MovieExchange {
                    reply_type: 1,
                    reply_code: 0x3002,
                    ..ok
                },
                false,
                0,
            ),
            (
                [0, 0, 3],
                MovieExchange {
                    reply_type: 2,
                    ..ok
                },
                false,
                1,
            ),
            ([0, 0, 3], MovieExchange { free: 1, ..ok }, false, 0),
        ] {
            let mut payload = input;
            let (rc, config) = movie_start(&mut payload, exchange);
            assert_eq!(rc, 1);
            assert_eq!(payload, [result, input[1], input[2]]);
            assert_eq!(config.is_some(), has_config);
            if let Some(msg) = config {
                let mut expected = [0; 23];
                expected[0] = 5;
                expected[3] = 0x40;
                expected[8..11].copy_from_slice(&input);
                assert_eq!(msg, expected);
            }
        }
    }
}
