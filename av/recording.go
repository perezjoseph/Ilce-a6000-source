package av

import "fmt"

type VideoSystem string

const (
	NTSC VideoSystem = "NTSC"
	PAL  VideoSystem = "PAL"
)

type FileFormat string

const (
	XAVCS FileFormat = "XAVC S"
	AVCHD FileFormat = "AVCHD"
	MP4   FileFormat = "MP4"
)

type ScanMode string

const (
	Progressive ScanMode = "progressive"
	Interlaced  ScanMode = "interlaced"
)

type BitrateKind string

const (
	Average BitrateKind = "average"
	Maximum BitrateKind = "maximum"
)

// RecordingPreset is a user-visible menu setting. For interlaced modes,
// NominalRate counts fields per second. For progressive modes it counts
// frames per second. Menu rates are labels rather than timing measurements.
type RecordingPreset struct {
	Name        string
	Width       int
	Height      int
	Scan        ScanMode
	NominalRate int
	Mbps        int
	BitrateKind BitrateKind
	Default     bool
}

// RecordingPresets returns the documented options in the active video system.
// The returned list can be modified by the caller.
func RecordingPresets(system VideoSystem, format FileFormat) ([]RecordingPreset, error) {
	var high, standard, cinema int
	switch system {
	case NTSC:
		high, standard, cinema = 60, 30, 24
	case PAL:
		high, standard, cinema = 50, 25, 25
	default:
		return nil, fmt.Errorf("unknown video system %q", system)
	}

	switch format {
	case XAVCS:
		presets := []RecordingPreset{
			hdPreset(high, Progressive, 50, Average, "", true),
			hdPreset(standard, Progressive, 50, Average, "", false),
		}
		if standard != cinema {
			presets = append(presets, hdPreset(cinema, Progressive, 50, Average, "", false))
		}
		return presets, nil
	case AVCHD:
		return []RecordingPreset{
			hdPreset(high, Interlaced, 24, Maximum, "(FX)", false),
			hdPreset(high, Interlaced, 17, Average, "(FH)", true),
			hdPreset(high, Progressive, 28, Maximum, "(PS)", false),
			hdPreset(cinema, Progressive, 24, Maximum, "(FX)", false),
			hdPreset(cinema, Progressive, 17, Average, "(FH)", false),
		}, nil
	case MP4:
		return []RecordingPreset{
			{Name: "1440x1080 12M", Width: 1440, Height: 1080, Scan: Progressive, NominalRate: standard, Mbps: 12, BitrateKind: Average, Default: true},
			{Name: "VGA 3M", Width: 640, Height: 480, Scan: Progressive, NominalRate: standard, Mbps: 3, BitrateKind: Average},
		}, nil
	default:
		return nil, fmt.Errorf("unknown file format %q", format)
	}
}

func hdPreset(rate int, scan ScanMode, mbps int, bitrateKind BitrateKind, suffix string, isDefault bool) RecordingPreset {
	rateSuffix := "p"
	if scan == Interlaced {
		rateSuffix = "i"
	}
	return RecordingPreset{
		Name:  fmt.Sprintf("%d%s %dM%s", rate, rateSuffix, mbps, suffix),
		Width: 1920, Height: 1080, Scan: scan, NominalRate: rate,
		Mbps: mbps, BitrateKind: bitrateKind, Default: isDefault,
	}
}

// DualRecordingEnabled resolves the menu request for a named preset. True
// means the documented setting permits recording an additional MP4.
func DualRecordingEnabled(system VideoSystem, format FileFormat, presetName string, requested bool) (bool, error) {
	presets, err := RecordingPresets(system, format)
	if err != nil {
		return false, err
	}
	for _, preset := range presets {
		if preset.Name == presetName {
			highProgressiveRate := preset.Scan == Progressive && preset.NominalRate >= 50
			return requested && format != MP4 && !highProgressiveRate, nil
		}
	}
	return false, fmt.Errorf("unknown %s recording preset %q for %s", format, presetName, system)
}

// AllowsMovieButtonStart reports whether the MOVIE button setting permits a
// start request. Camera state, storage, temperature and encoder readiness
// are separate from this menu policy.
func AllowsMovieButtonStart(movieModeOnly, inMovieMode bool) bool {
	return !movieModeOnly || inMovieMode
}
