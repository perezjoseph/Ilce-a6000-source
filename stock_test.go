package main

import (
	"bytes"
	"encoding/json"
	"os"
	"path/filepath"
	"reflect"
	"testing"
)

// TestStock321 checks the two local artifacts when an explicit stock directory is supplied.
func TestStock321(t *testing.T) {
	dir := os.Getenv("A6000_STOCK_DIR")
	if dir == "" {
		t.Skip("set A6000_STOCK_DIR to the directory containing the original updater and Stock321")
	}
	const ufuHash = "29aef21ab9b5c2e98388974ac9749c2cbfb1815273b444e62f2e41398aa8892f"
	cases := []struct {
		path   string
		format string
		size   int64
		offset int64
		hash   string
	}{
		{"Update_ILCE6000V321.exe", "windows-pe", 216393792, 0x80242, "0c3e61b03daafa469f4dfcb04decf0983088e609d7c32a29f356dab57ce45d57"},
		{filepath.Join("Stock321", "FirmwareData_ILCE6000V321.dat"), "ufu", 212988056, 0, ufuHash},
	}
	wantChunks := []chunk{
		{"DATV", 0x08, 0x10, 4},
		{"PROV", 0x14, 0x1c, 4},
		{"UDID", 0x20, 0x28, 92},
		{"FDAT", 0x84, 0x8c, 212987904},
		{"DEND", 0xcb1f08c, 0xcb1f094, 4},
	}
	for _, tc := range cases {
		t.Run(filepath.Base(tc.path), func(t *testing.T) {
			var output bytes.Buffer
			if err := run([]string{filepath.Join(dir, tc.path)}, &output); err != nil {
				t.Fatal(err)
			}
			var got report
			if err := json.Unmarshal(output.Bytes(), &got); err != nil {
				t.Fatal(err)
			}
			want := report{
				Format: tc.format, Size: tc.size, SHA256: tc.hash, UFUSHA256: ufuHash,
				Container: container{Offset: tc.offset, Length: 212988056, Chunks: wantChunks},
			}
			if !reflect.DeepEqual(got, want) {
				t.Fatalf("got %+v, want %+v", got, want)
			}
		})
	}
}
