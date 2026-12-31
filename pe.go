package main

import (
	"bytes"
	"debug/pe"
	"errors"
	"fmt"
	"io"
)

const (
	scanBlockSize = 64 * 1024
	maxCandidates = 128
)

func inspectPE(r io.ReaderAt, size int64) (container, error) {
	image, err := pe.NewFile(io.NewSectionReader(r, 0, size))
	if err != nil {
		return container{}, fmt.Errorf("read PE: %w", err)
	}
	defer image.Close()

	var headersSize uint32
	var directoryCount uint32
	var certificate pe.DataDirectory
	switch header := image.OptionalHeader.(type) {
	case *pe.OptionalHeader32:
		headersSize = header.SizeOfHeaders
		directoryCount = header.NumberOfRvaAndSizes
		certificate = header.DataDirectory[pe.IMAGE_DIRECTORY_ENTRY_SECURITY]
	case *pe.OptionalHeader64:
		headersSize = header.SizeOfHeaders
		directoryCount = header.NumberOfRvaAndSizes
		certificate = header.DataDirectory[pe.IMAGE_DIRECTORY_ENTRY_SECURITY]
	default:
		return container{}, errors.New("missing PE32 or PE32+ optional header")
	}

	start := int64(headersSize)
	if start == 0 || start > size {
		return container{}, errors.New("invalid PE headers size")
	}
	for _, section := range image.Sections {
		if section.Size == 0 {
			continue
		}
		end := int64(section.Offset) + int64(section.Size)
		if section.Offset < headersSize || end > size {
			return container{}, fmt.Errorf("PE section %q lies outside file data", section.Name)
		}
		start = max(start, end)
	}

	end := size
	if directoryCount > pe.IMAGE_DIRECTORY_ENTRY_SECURITY && (certificate.VirtualAddress != 0 || certificate.Size != 0) {
		// The security directory uses a file offset even though the field is named VirtualAddress.
		end = int64(certificate.VirtualAddress)
		if end < start || certificate.Size == 0 || end+int64(certificate.Size) > size {
			return container{}, errors.New("invalid PE certificate table range")
		}
	}

	return findUFU(r, start, end)
}

func findUFU(r io.ReaderAt, start, end int64) (container, error) {
	var result container
	buffer := make([]byte, scanBlockSize+len(ufuMagic)-1)
	magic := []byte(ufuMagic)
	candidates := 0
	for position := start; end-position >= int64(len(magic)); {
		// Keep enough overlap to recognize signatures across block boundaries.
		toRead := min(int64(len(buffer)), end-position)
		block := buffer[:int(toRead)]
		if _, err := r.ReadAt(block, position); err != nil {
			return container{}, err
		}
		index := bytes.Index(block, magic)
		if index < 0 {
			position += toRead - int64(len(magic)-1)
			continue
		}

		position += int64(index)
		candidates++
		if candidates > maxCandidates {
			return container{}, errors.New("too many UFU signatures in PE overlay")
		}
		candidate, err := parseUFU(r, position, end)
		if errors.Is(err, errInvalidUFU) {
			position++
			continue
		}
		if err != nil {
			return container{}, err
		}
		if result.Length != 0 {
			return container{}, errors.New("multiple UFU containers in PE overlay")
		}
		result = candidate
		position += candidate.Length
	}

	if result.Length == 0 {
		return container{}, errors.New("no UFU container found in PE overlay")
	}
	return result, nil
}
