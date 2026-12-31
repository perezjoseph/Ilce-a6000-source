// Package avelf inventories symbols in plaintext ARM32 little-endian ELF files.
package avelf

import (
	"crypto/sha256"
	"debug/elf"
	"encoding/binary"
	"encoding/hex"
	"errors"
	"fmt"
	"io"
	"slices"
	"strings"
)

// Function records the raw ELF symbol value and size. An odd ARM symbol value
// retains its Thumb state bit. Symbol units follow the input ELF type.
type Function struct {
	Address uint64 `json:"address"`
	Size    uint64 `json:"size"`
}

// Report describes the dynamic symbol table when a section exposes it.
type Report struct {
	ELFType        string     `json:"elf_type"`
	SHA256         string     `json:"sha256"`
	DynamicSymbols string     `json:"dynamic_symbols"`
	ScenarioRun    []Function `json:"scenario_run"`
	OSALImports    []string   `json:"osal_imports"`
}

// Inspect reads the ELF header and dynamic symbol table, then hashes its input.
// The caller supplies the file's byte length and owns the reader.
func Inspect(r io.ReaderAt, size int64) (Report, error) {
	const elf32HeaderSize = 52
	if size < elf32HeaderSize {
		return Report{}, errors.New("input is too short for an ARM32 ELF header")
	}

	input := io.NewSectionReader(r, 0, size)
	var header [elf32HeaderSize]byte
	if _, err := input.ReadAt(header[:], 0); err != nil {
		return Report{}, fmt.Errorf("read ELF header: %w", err)
	}
	if string(header[:4]) != elf.ELFMAG {
		return Report{}, errors.New("input must be a plaintext ELF file")
	}
	const machineOffset = 18
	if elf.Class(header[elf.EI_CLASS]) != elf.ELFCLASS32 ||
		elf.Data(header[elf.EI_DATA]) != elf.ELFDATA2LSB ||
		elf.Machine(binary.LittleEndian.Uint16(header[machineOffset:])) != elf.EM_ARM {
		return Report{}, errors.New("expected a little-endian ARM32 ELF file")
	}

	file, err := elf.NewFile(input)
	if err != nil {
		return Report{}, fmt.Errorf("parse ELF: %w", err)
	}
	defer file.Close()

	report := Report{
		ELFType:        file.Type.String(),
		DynamicSymbols: "present",
		ScenarioRun:    []Function{},
		OSALImports:    []string{},
	}
	symbols, err := file.DynamicSymbols()
	if errors.Is(err, elf.ErrNoSymbols) {
		report.DynamicSymbols = "absent"
	} else if err != nil {
		return Report{}, fmt.Errorf("read dynamic symbols: %w", err)
	}
	for _, symbol := range symbols {
		if elf.ST_TYPE(symbol.Info) != elf.STT_FUNC {
			continue
		}
		binding := elf.ST_BIND(symbol.Info)
		if symbol.Section == elf.SHN_UNDEF {
			if strings.HasPrefix(symbol.Name, "osal_") && (binding == elf.STB_GLOBAL || binding == elf.STB_WEAK) {
				report.OSALImports = append(report.OSALImports, symbol.Name)
			}
			continue
		}
		if symbol.Name == "scenario_run" && binding == elf.STB_GLOBAL &&
			elf.ST_VISIBILITY(symbol.Other) == elf.STV_DEFAULT {
			report.ScenarioRun = append(report.ScenarioRun, Function{Address: symbol.Value, Size: symbol.Size})
		}
	}
	slices.Sort(report.OSALImports)
	report.OSALImports = slices.Compact(report.OSALImports)

	digest := sha256.New()
	n, err := io.Copy(digest, input)
	if err != nil {
		return Report{}, fmt.Errorf("hash ELF: %w", err)
	}
	if n != size {
		return Report{}, fmt.Errorf("hash ELF: %w", io.ErrUnexpectedEOF)
	}
	report.SHA256 = hex.EncodeToString(digest.Sum(nil))
	return report, nil
}
