package av

import (
	"slices"
	"testing"
)

func TestHDMIOverlay(t *testing.T) {
	if got := HDMIOverlay(false); got != SuppressHDMIOverlayAndSelectPanel {
		t.Fatalf("HDMI info off produced %v", got)
	}
	if got := HDMIOverlay(true); got != LeaveOverlayRouting {
		t.Fatalf("HDMI info on produced %v", got)
	}
}

func TestRecordingPresets(t *testing.T) {
	for _, tc := range []struct {
		name        string
		system      VideoSystem
		format      FileFormat
		names       []string
		defaultName string
	}{
		{"NTSC XAVC S", NTSC, XAVCS, []string{"60p 50M", "30p 50M", "24p 50M"}, "60p 50M"},
		{"PAL XAVC S", PAL, XAVCS, []string{"50p 50M", "25p 50M"}, "50p 50M"},
		{"NTSC AVCHD", NTSC, AVCHD, []string{"60i 24M(FX)", "60i 17M(FH)", "60p 28M(PS)", "24p 24M(FX)", "24p 17M(FH)"}, "60i 17M(FH)"},
		{"PAL AVCHD", PAL, AVCHD, []string{"50i 24M(FX)", "50i 17M(FH)", "50p 28M(PS)", "25p 24M(FX)", "25p 17M(FH)"}, "50i 17M(FH)"},
		{"NTSC MP4", NTSC, MP4, []string{"1440x1080 12M", "VGA 3M"}, "1440x1080 12M"},
		{"PAL MP4", PAL, MP4, []string{"1440x1080 12M", "VGA 3M"}, "1440x1080 12M"},
	} {
		t.Run(tc.name, func(t *testing.T) {
			presets, err := RecordingPresets(tc.system, tc.format)
			if err != nil {
				t.Fatal(err)
			}
			var names, defaults []string
			for _, option := range presets {
				names = append(names, option.Name)
				if option.Default {
					defaults = append(defaults, option.Name)
				}
			}
			if !slices.Equal(names, tc.names) || !slices.Equal(defaults, []string{tc.defaultName}) {
				t.Fatalf("presets %v, defaults %v", names, defaults)
			}
		})
	}
}

func TestRecordingPresetMetadata(t *testing.T) {
	for _, tc := range []struct {
		system VideoSystem
		format FileFormat
		index  int
		want   RecordingPreset
	}{
		{NTSC, AVCHD, 0, RecordingPreset{"60i 24M(FX)", 1920, 1080, Interlaced, 60, 24, Maximum, false}},
		{PAL, AVCHD, 1, RecordingPreset{"50i 17M(FH)", 1920, 1080, Interlaced, 50, 17, Average, true}},
		{NTSC, XAVCS, 2, RecordingPreset{"24p 50M", 1920, 1080, Progressive, 24, 50, Average, false}},
		{PAL, MP4, 1, RecordingPreset{"VGA 3M", 640, 480, Progressive, 25, 3, Average, false}},
		{NTSC, MP4, 0, RecordingPreset{"1440x1080 12M", 1440, 1080, Progressive, 30, 12, Average, true}},
	} {
		presets, err := RecordingPresets(tc.system, tc.format)
		if err != nil || len(presets) <= tc.index {
			t.Fatalf("missing %s %s preset %d: %v", tc.system, tc.format, tc.index, err)
		}
		if got := presets[tc.index]; got != tc.want {
			t.Errorf("preset = %+v, want %+v", got, tc.want)
		}
	}
}

func TestDualRecording(t *testing.T) {
	for _, tc := range []struct {
		system    VideoSystem
		format    FileFormat
		preset    string
		requested bool
		want      bool
	}{
		{NTSC, XAVCS, "60p 50M", true, false},
		{PAL, XAVCS, "50p 50M", true, false},
		{PAL, XAVCS, "25p 50M", true, true},
		{NTSC, XAVCS, "24p 50M", true, true},
		{NTSC, AVCHD, "60p 28M(PS)", true, false},
		{PAL, AVCHD, "50p 28M(PS)", true, false},
		{NTSC, AVCHD, "60i 24M(FX)", true, true},
		{PAL, AVCHD, "50i 17M(FH)", true, true},
		{PAL, AVCHD, "25p 17M(FH)", false, false},
		{NTSC, MP4, "1440x1080 12M", true, false},
	} {
		got, err := DualRecordingEnabled(tc.system, tc.format, tc.preset, tc.requested)
		if err != nil || got != tc.want {
			t.Errorf("%s %s %q requested=%t: got %t, %v; want %t", tc.system, tc.format, tc.preset, tc.requested, got, err, tc.want)
		}
	}
}

func TestInvalidRecordingRequests(t *testing.T) {
	if _, err := RecordingPresets("", XAVCS); err == nil {
		t.Error("accepted unknown video system")
	}
	if _, err := RecordingPresets(PAL, "HEVC"); err == nil {
		t.Error("accepted unknown file format")
	}
	if _, err := DualRecordingEnabled(PAL, XAVCS, "60p 50M", false); err == nil {
		t.Error("accepted an NTSC preset in PAL")
	}
	if _, err := DualRecordingEnabled(NTSC, XAVCS, "2160p", true); err == nil {
		t.Error("accepted an undocumented recording preset")
	}
}

func TestMovieButtonStartPolicy(t *testing.T) {
	for _, tc := range []struct{ movieModeOnly, inMovieMode, want bool }{
		{false, false, true},
		{false, true, true},
		{true, false, false},
		{true, true, true},
	} {
		if got := AllowsMovieButtonStart(tc.movieModeOnly, tc.inMovieMode); got != tc.want {
			t.Errorf("Movie Mode Only=%t, movie mode=%t: got %t, want %t", tc.movieModeOnly, tc.inMovieMode, got, tc.want)
		}
	}
}
