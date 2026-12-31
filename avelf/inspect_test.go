package avelf

import (
	"bytes"
	"crypto/sha256"
	"debug/elf"
	"encoding/binary"
	"fmt"
	"reflect"
	"testing"
)

type fixtureSymbol struct {
	name string
	elf.Sym32
}

func TestInspectDynamicSymbols(t *testing.T) {
	function := func(binding elf.SymBind, visibility elf.SymVis, section uint16, value, size uint32) elf.Sym32 {
		return elf.Sym32{
			Info: elf.ST_INFO(binding, elf.STT_FUNC), Other: byte(visibility),
			Shndx: section, Value: value, Size: size,
		}
	}
	data := fixtureELF(t, []fixtureSymbol{
		{"scenario_run", function(elf.STB_GLOBAL, elf.STV_DEFAULT, 1, 0x1001, 8)},
		{"scenario_run", function(elf.STB_GLOBAL, elf.STV_HIDDEN, 1, 0x1003, 8)},
		{"scenario_run", function(elf.STB_GLOBAL, elf.STV_DEFAULT, 0, 0, 0)},
		{"osal_send", function(elf.STB_GLOBAL, elf.STV_DEFAULT, 0, 0, 0)},
		{"osal_receive", function(elf.STB_WEAK, elf.STV_DEFAULT, 0, 0, 0)},
		{"osal_send", function(elf.STB_GLOBAL, elf.STV_DEFAULT, 0, 0, 0)},
		{"osal_local", function(elf.STB_GLOBAL, elf.STV_DEFAULT, 1, 0x1001, 8)},
		{"osal_data", elf.Sym32{Info: elf.ST_INFO(elf.STB_GLOBAL, elf.STT_OBJECT)}},
		{"other_import", function(elf.STB_GLOBAL, elf.STV_DEFAULT, 0, 0, 0)},
	})
	got, err := Inspect(bytes.NewReader(data), int64(len(data)))
	if err != nil {
		t.Fatal(err)
	}
	want := Report{
		ELFType:        "ET_DYN",
		SHA256:         fmt.Sprintf("%x", sha256.Sum256(data)),
		DynamicSymbols: "present",
		ScenarioRun:    []Function{{Address: 0x1001, Size: 8}},
		OSALImports:    []string{"osal_receive", "osal_send"},
	}
	if !reflect.DeepEqual(got, want) {
		t.Fatalf("got %+v, want %+v", got, want)
	}
}

func TestInspectDynamicSymbolCoverage(t *testing.T) {
	for _, tc := range []struct {
		name    string
		symbols []fixtureSymbol
		status  string
	}{
		{"no section", nil, "absent"},
		{"null entry only", []fixtureSymbol{}, "present"},
	} {
		t.Run(tc.name, func(t *testing.T) {
			data := fixtureELF(t, tc.symbols)
			got, err := Inspect(bytes.NewReader(data), int64(len(data)))
			if err != nil {
				t.Fatal(err)
			}
			if got.DynamicSymbols != tc.status ||
				!reflect.DeepEqual(got.ScenarioRun, []Function{}) ||
				!reflect.DeepEqual(got.OSALImports, []string{}) {
				t.Errorf("unexpected symbol information: %+v", got)
			}
		})
	}
}

func TestInspectRejectsInvalidELF(t *testing.T) {
	for _, tc := range []struct {
		name   string
		change func([]byte) []byte
	}{
		{"non ELF", func(data []byte) []byte { data[0] = 0; return data }},
		{"ELF64", func(data []byte) []byte { data[elf.EI_CLASS] = byte(elf.ELFCLASS64); return data }},
		{"big endian", func(data []byte) []byte { data[elf.EI_DATA] = byte(elf.ELFDATA2MSB); return data }},
		{"non ARM", func(data []byte) []byte { binary.LittleEndian.PutUint16(data[18:], uint16(elf.EM_386)); return data }},
		{"short header", func(data []byte) []byte { return data[:16] }},
		{"truncated section table", func(data []byte) []byte { return data[:len(data)-1] }},
	} {
		t.Run(tc.name, func(t *testing.T) {
			data := tc.change(fixtureELF(t, []fixtureSymbol{}))
			if _, err := Inspect(bytes.NewReader(data), int64(len(data))); err == nil {
				t.Error("expected invalid ELF to fail")
			}
		})
	}
}

// fixtureELF creates a small ELF32 ARM image. A nil list leaves out the dynamic
// table. An empty list leaves the table present with its mandatory null row.
func fixtureELF(t *testing.T, rows []fixtureSymbol) []byte {
	t.Helper()
	header := elf.Header32{
		Ident: [elf.EI_NIDENT]byte{0x7f, 'E', 'L', 'F', byte(elf.ELFCLASS32), byte(elf.ELFDATA2LSB), byte(elf.EV_CURRENT)},
		Type:  uint16(elf.ET_DYN), Machine: uint16(elf.EM_ARM), Version: uint32(elf.EV_CURRENT),
		Ehsize: uint16(binary.Size(elf.Header32{})), Shentsize: uint16(binary.Size(elf.Section32{})),
	}
	data := make([]byte, header.Ehsize)
	sections := []elf.Section32{{}}
	names := []byte{0}
	addSection := func(name string, section elf.Section32, contents []byte) {
		for section.Addralign > 1 && uint32(len(data))%section.Addralign != 0 {
			data = append(data, 0)
		}
		section.Name = uint32(len(names))
		names = append(append(names, name...), 0)
		section.Off = uint32(len(data))
		section.Size = uint32(len(contents))
		sections = append(sections, section)
		data = append(data, contents...)
	}
	addSection(".text", elf.Section32{
		Type: uint32(elf.SHT_PROGBITS), Flags: uint32(elf.SHF_ALLOC | elf.SHF_EXECINSTR),
		Addr: 0x1000, Addralign: 4,
	}, make([]byte, 8))
	if rows != nil {
		strings := []byte{0}
		symbols := make([]byte, elf.Sym32Size)
		for _, row := range rows {
			row.Name = uint32(len(strings))
			strings = append(append(strings, row.name...), 0)
			var err error
			symbols, err = binary.Append(symbols, binary.LittleEndian, row.Sym32)
			if err != nil {
				t.Fatal(err)
			}
		}
		addSection(".dynstr", elf.Section32{Type: uint32(elf.SHT_STRTAB), Addralign: 1}, strings)
		addSection(".dynsym", elf.Section32{
			Type: uint32(elf.SHT_DYNSYM), Link: 2, Info: 1, Addralign: 4, Entsize: elf.Sym32Size,
		}, symbols)
	}
	// The name table includes its own name, which addSection otherwise appends only
	// after receiving the byte slice for the section.
	nameTable := append(append([]byte{}, names...), ".shstrtab\x00"...)
	header.Shstrndx = uint16(len(sections))
	addSection(".shstrtab", elf.Section32{Type: uint32(elf.SHT_STRTAB), Addralign: 1}, nameTable)

	for len(data)%4 != 0 {
		data = append(data, 0)
	}
	header.Shoff = uint32(len(data))
	header.Shnum = uint16(len(sections))
	data, err := binary.Append(data, binary.LittleEndian, sections)
	if err != nil {
		t.Fatal(err)
	}
	if _, err := binary.Encode(data, binary.LittleEndian, header); err != nil {
		t.Fatal(err)
	}
	return data
}
