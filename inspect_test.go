package main

import (
	"bytes"
	"crypto/sha256"
	"encoding/binary"
	"encoding/hex"
	"testing"
)

const testUFUSignature = "\x89UFU\r\n\x1a\n"

func testRecord(tag string, data []byte) []byte {
	record := make([]byte, 8+len(data))
	binary.BigEndian.PutUint32(record[:4], uint32(len(data)))
	copy(record[4:8], tag)
	copy(record[8:], data)
	return record
}

func testUFU(records ...[]byte) []byte {
	return append([]byte(testUFUSignature), bytes.Join(records, nil)...)
}

func stockTestUFU() []byte {
	return testUFU(
		testRecord("DATV", []byte{1, 0, 0, 0}),
		testRecord("EX01", []byte{4, 5}),
		testRecord("FDAT", []byte{0x7f, 0x80, 0x81}),
		testRecord("DEND", []byte{0, 0, 0, 0}),
	)
}

func testSHA256(data []byte) string {
	digest := sha256.Sum256(data)
	return hex.EncodeToString(digest[:])
}

func TestParseUFUWithPrefixAndSuffix(t *testing.T) {
	ufu := stockTestUFU()
	input := append(append([]byte("prefix"), ufu...), []byte("suffix")...)
	got, err := parseUFU(bytes.NewReader(input), 6, int64(len(input)))
	if err != nil {
		t.Fatal(err)
	}
	if got.Offset != 6 || got.Length != int64(len(ufu)) {
		t.Errorf("container offset and length = %d, %d, want 6, %d", got.Offset, got.Length, len(ufu))
	}

	want := []chunk{
		{Type: "DATV", Offset: 8, DataOffset: 16, Length: 4},
		{Type: "EX01", Offset: 20, DataOffset: 28, Length: 2},
		{Type: "FDAT", Offset: 30, DataOffset: 38, Length: 3},
		{Type: "DEND", Offset: 41, DataOffset: 49, Length: 4},
	}
	if len(got.Chunks) != len(want) {
		t.Fatalf("got %d chunks, want %d", len(got.Chunks), len(want))
	}
	for i, expected := range want {
		actual := got.Chunks[i]
		if actual.Type != expected.Type || actual.Offset != expected.Offset ||
			actual.DataOffset != expected.DataOffset || actual.Length != expected.Length {
			t.Errorf("chunk %d = %+v, want %+v", i, actual, expected)
		}
	}
}

func TestParseUFURejectsMalformedRecords(t *testing.T) {
	metadata := testRecord("DATV", []byte{1, 0, 0, 0})
	payload := testRecord("FDAT", []byte{0x7f})
	end := testRecord("DEND", []byte{0, 0, 0, 0})
	badMagic := stockTestUFU()
	badMagic[0] = 0
	hugeLength := stockTestUFU()
	binary.BigEndian.PutUint32(hugeLength[30:34], 0xffffffff)

	tests := []struct {
		name  string
		input []byte
	}{
		{"bad signature", badMagic},
		{"wrong first record", testUFU(payload, metadata, end)},
		{"invalid DATV length", testUFU(testRecord("DATV", nil), payload, end)},
		{"duplicate DATV", testUFU(metadata, metadata, payload, end)},
		{"missing FDAT", testUFU(metadata, end)},
		{"empty FDAT", testUFU(metadata, testRecord("FDAT", nil), end)},
		{"duplicate FDAT", testUFU(metadata, payload, payload, end)},
		{"missing DEND", testUFU(metadata, payload)},
		{"wrong DEND length", testUFU(metadata, payload, testRecord("DEND", nil))},
		{"bad tag", testUFU(metadata, testRecord("BAD!", nil), payload, end)},
		{"record extends beyond limit", hugeLength},
		{"short record header", testUFU(metadata, payload, end[:7])},
		{"short record data", testUFU(metadata, payload, end[:len(end)-1])},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if _, err := parseUFU(bytes.NewReader(tt.input), 0, int64(len(tt.input))); err == nil {
				t.Fatal("accepted malformed UFU")
			}
		})
	}
}

func TestParseUFURespectsDeclaredLimit(t *testing.T) {
	input := stockTestUFU()
	for _, bounds := range [][2]int64{
		{-1, int64(len(input))},
		{9, 8},
		{0, int64(len(input)) - 1},
	} {
		if _, err := parseUFU(bytes.NewReader(input), bounds[0], bounds[1]); err == nil {
			t.Errorf("accepted invalid bounds %v", bounds)
		}
	}
}

func TestInspectStandaloneUFU(t *testing.T) {
	ufu := stockTestUFU()
	got, err := inspect(bytes.NewReader(ufu), int64(len(ufu)))
	if err != nil {
		t.Fatal(err)
	}
	wantDigest := testSHA256(ufu)
	if got.Format != "ufu" || got.Container.Offset != 0 ||
		got.Container.Length != int64(len(ufu)) || got.SHA256 != wantDigest ||
		got.UFUSHA256 != wantDigest {
		t.Errorf("unexpected standalone report: %+v", got)
	}

	withTrailingByte := append(ufu, 0)
	if _, err := inspect(bytes.NewReader(withTrailingByte), int64(len(withTrailingByte))); err == nil {
		t.Fatal("accepted trailing bytes after standalone UFU")
	}
}

const testSectionStart = 0x200
const testOverlayStart = 0x400

// testPE makes one file-backed section, an overlay, and an optional certificate
// table. The certificate record is synthetic and has no valid signature.
func testPE(isPE64 bool, overlay, certificateBody []byte) []byte {
	const peStart = 0x80
	const optionalStart = peStart + 24
	file := make([]byte, testOverlayStart)
	copy(file[:2], "MZ")
	binary.LittleEndian.PutUint32(file[0x3c:0x40], peStart)
	copy(file[peStart:peStart+4], "PE\x00\x00")

	machine, magic, optionalSize, directoryStart := uint16(0x014c), uint16(0x010b), uint16(224), 96
	if isPE64 {
		machine, magic, optionalSize, directoryStart = 0x8664, 0x020b, 240, 112
	}
	binary.LittleEndian.PutUint16(file[peStart+4:], machine)
	binary.LittleEndian.PutUint16(file[peStart+6:], 1)
	binary.LittleEndian.PutUint16(file[peStart+20:], optionalSize)
	binary.LittleEndian.PutUint16(file[peStart+22:], 2)
	optional := file[optionalStart:]
	binary.LittleEndian.PutUint16(optional, magic)
	binary.LittleEndian.PutUint32(optional[32:], 0x1000)
	binary.LittleEndian.PutUint32(optional[36:], testSectionStart)
	binary.LittleEndian.PutUint32(optional[56:], 0x2000)
	binary.LittleEndian.PutUint32(optional[60:], testSectionStart)
	binary.LittleEndian.PutUint32(optional[directoryStart-4:], 16)

	section := file[optionalStart+int(optionalSize):]
	copy(section[:8], ".text")
	binary.LittleEndian.PutUint32(section[8:], 0x200)
	binary.LittleEndian.PutUint32(section[12:], 0x1000)
	binary.LittleEndian.PutUint32(section[16:], 0x200)
	binary.LittleEndian.PutUint32(section[20:], testSectionStart)
	binary.LittleEndian.PutUint32(section[36:], 0x60000020)

	if certificateBody == nil {
		return append(file, overlay...)
	}
	certOffset := (len(file) + len(overlay) + 7) &^ 7
	recordLen := len(certificateBody) + 8
	tableLen := (recordLen + 7) &^ 7
	directory := optional[directoryStart+4*8:]
	binary.LittleEndian.PutUint32(directory, uint32(certOffset))
	binary.LittleEndian.PutUint32(directory[4:], uint32(tableLen))
	file = append(file, overlay...)
	file = append(file, make([]byte, certOffset+tableLen-len(file))...)
	binary.LittleEndian.PutUint32(file[certOffset:], uint32(recordLen))
	binary.LittleEndian.PutUint16(file[certOffset+4:], 0x0200)
	binary.LittleEndian.PutUint16(file[certOffset+6:], 2)
	copy(file[certOffset+8:], certificateBody)
	return file
}

func TestInspectPEWithUFUOverlay(t *testing.T) {
	ufu := stockTestUFU()
	prefix := []byte("prefix" + testUFUSignature + "\xff\xff\xff\xffFAKE")
	overlay := append(append(prefix, ufu...), []byte("footer")...)
	for _, tt := range []struct {
		name   string
		isPE64 bool
	}{
		{"PE32", false},
		{"PE32+", true},
	} {
		t.Run(tt.name, func(t *testing.T) {
			input := testPE(tt.isPE64, overlay, nil)
			got, err := inspect(bytes.NewReader(input), int64(len(input)))
			if err != nil {
				t.Fatal(err)
			}
			if got.Format != "windows-pe" || got.Container.Offset != int64(testOverlayStart+len(prefix)) ||
				got.Container.Length != int64(len(ufu)) || got.SHA256 != testSHA256(input) ||
				got.UFUSHA256 != testSHA256(ufu) {
				t.Errorf("unexpected PE report: %+v", got)
			}
		})
	}
}

func TestInspectPESearchBounds(t *testing.T) {
	ufu := stockTestUFU()
	t.Run("signature crosses scan block boundary", func(t *testing.T) {
		prefix := make([]byte, scanBlockSize-4)
		input := testPE(false, append(prefix, ufu...), nil)
		got, err := inspect(bytes.NewReader(input), int64(len(input)))
		if err != nil {
			t.Fatal(err)
		}
		if got.Container.Offset != int64(testOverlayStart+len(prefix)) {
			t.Errorf("unexpected container offset: %#x", got.Container.Offset)
		}
	})
	t.Run("skip mapped section", func(t *testing.T) {
		input := testPE(false, []byte("unrelated overlay"), nil)
		copy(input[testSectionStart:], ufu)
		if _, err := inspect(bytes.NewReader(input), int64(len(input))); err == nil {
			t.Fatal("accepted UFU in a mapped section")
		}
	})
	t.Run("skip certificate table", func(t *testing.T) {
		input := testPE(false, nil, ufu)
		if _, err := inspect(bytes.NewReader(input), int64(len(input))); err == nil {
			t.Fatal("accepted UFU in certificate table")
		}
	})
	t.Run("stock-like certificate and overlay", func(t *testing.T) {
		input := testPE(false, ufu, ufu)
		got, err := inspect(bytes.NewReader(input), int64(len(input)))
		if err != nil {
			t.Fatal(err)
		}
		if got.Container.Offset != testOverlayStart || got.UFUSHA256 != testSHA256(ufu) {
			t.Errorf("unexpected PE report: %+v", got)
		}
	})
	t.Run("multiple containers", func(t *testing.T) {
		input := testPE(false, bytes.Repeat(ufu, 2), nil)
		if _, err := inspect(bytes.NewReader(input), int64(len(input))); err == nil {
			t.Fatal("accepted ambiguous UFU overlay")
		}
	})
}

func FuzzParseUFU(f *testing.F) {
	f.Add(stockTestUFU())
	f.Add([]byte(testUFUSignature))
	f.Add([]byte{0xff})
	f.Fuzz(func(t *testing.T, input []byte) {
		if len(input) > 64<<10 {
			t.Skip()
		}
		got, err := parseUFU(bytes.NewReader(input), 0, int64(len(input)))
		if err != nil {
			return
		}
		if got.Offset != 0 || got.Length <= 0 || got.Length > int64(len(input)) {
			t.Fatalf("invalid container bounds: %+v", got)
		}
		if len(got.Chunks) < 3 || got.Chunks[0].Type != "DATV" ||
			got.Chunks[len(got.Chunks)-1].Type != "DEND" {
			t.Fatalf("invalid required records: %+v", got.Chunks)
		}
		cursor := int64(len(testUFUSignature))
		payloads := 0
		for _, record := range got.Chunks {
			if record.Offset != cursor || record.DataOffset != record.Offset+8 {
				t.Fatalf("invalid record offsets: %+v", record)
			}
			cursor = record.DataOffset + int64(record.Length)
			if cursor > got.Length {
				t.Fatalf("record exceeds container: %+v", record)
			}
			if record.Type == "FDAT" {
				payloads++
				if record.Length == 0 {
					t.Fatalf("empty FDAT: %+v", record)
				}
			}
		}
		if cursor != got.Length || payloads != 1 {
			t.Fatalf("invalid end position or payload count: %d, %d", cursor, payloads)
		}
	})
}
