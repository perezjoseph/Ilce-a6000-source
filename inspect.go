package main

import (
	"bytes"
	"crypto/sha256"
	"encoding/binary"
	"encoding/hex"
	"errors"
	"fmt"
	"io"
)

const (
	ufuMagic       = "\x89UFU\r\n\x1a\n"
	chunkHeaderLen = 8
	maxChunks      = 4096
)

var errInvalidUFU = errors.New("invalid UFU")

type chunk struct {
	Type       string `json:"type"`
	Offset     int64  `json:"header_offset"`
	DataOffset int64  `json:"data_offset"`
	Length     uint32 `json:"length"`
}

type container struct {
	Offset int64   `json:"offset"`
	Length int64   `json:"length"`
	Chunks []chunk `json:"chunks"`
}

type report struct {
	Format    string    `json:"format"`
	Size      int64     `json:"size"`
	SHA256    string    `json:"sha256"`
	UFUSHA256 string    `json:"ufu_sha256"`
	Container container `json:"ufu"`
}

func validTag(tag string) bool {
	for _, ch := range tag {
		if !(ch >= 'A' && ch <= 'Z' || ch >= '0' && ch <= '9') {
			return false
		}
	}
	return true
}

func parseUFU(r io.ReaderAt, start, limit int64) (container, error) {
	if start < 0 || limit < start || limit-start < int64(len(ufuMagic)) {
		return container{}, fmt.Errorf("%w: incomplete signature at %#x", errInvalidUFU, start)
	}
	var magic [len(ufuMagic)]byte
	if _, err := r.ReadAt(magic[:], start); err != nil {
		return container{}, err
	}
	if string(magic[:]) != ufuMagic {
		return container{}, fmt.Errorf("%w: wrong signature at %#x", errInvalidUFU, start)
	}

	result := container{Offset: start}
	position := start + int64(len(ufuMagic))
	var header [chunkHeaderLen]byte
	foundFDAT := false
	for len(result.Chunks) < maxChunks {
		if limit-position < chunkHeaderLen {
			return container{}, fmt.Errorf("%w: missing DEND or incomplete chunk header at %#x", errInvalidUFU, position)
		}
		if _, err := r.ReadAt(header[:], position); err != nil {
			return container{}, err
		}
		length := binary.BigEndian.Uint32(header[:4])
		tag := string(header[4:])
		dataStart := position + chunkHeaderLen
		if !validTag(tag) || int64(length) > limit-dataStart {
			return container{}, fmt.Errorf("%w: invalid chunk header at %#x", errInvalidUFU, position)
		}
		first := len(result.Chunks) == 0
		if (tag == "DATV") != first || first && length != 4 {
			return container{}, fmt.Errorf("%w: expected one four-byte DATV as the first chunk", errInvalidUFU)
		}
		if tag == "FDAT" {
			if foundFDAT || length == 0 {
				return container{}, fmt.Errorf("%w: expected one nonempty FDAT", errInvalidUFU)
			}
			foundFDAT = true
		}
		result.Chunks = append(result.Chunks, chunk{
			Type: tag, Offset: position - start, DataOffset: dataStart - start, Length: length,
		})
		position = dataStart + int64(length)
		if tag == "DEND" {
			if length != 4 || !foundFDAT {
				return container{}, fmt.Errorf("%w: expected four-byte DEND after FDAT", errInvalidUFU)
			}
			result.Length = position - start
			return result, nil
		}
	}
	return container{}, fmt.Errorf("%w: chunk count exceeds %d", errInvalidUFU, maxChunks)
}

func inspect(r io.ReaderAt, size int64) (report, error) {
	var prefix [len(ufuMagic)]byte
	if size < int64(len(prefix)) {
		return report{}, errors.New("file is too short for a PE or UFU header")
	}
	if _, err := r.ReadAt(prefix[:], 0); err != nil {
		return report{}, err
	}

	result := report{Size: size}
	var err error
	switch {
	case string(prefix[:]) == ufuMagic:
		result.Format = "ufu"
		result.Container, err = parseUFU(r, 0, size)
		if err == nil && result.Container.Length != size {
			return report{}, errors.New("standalone UFU has trailing bytes after DEND")
		}
	case bytes.Equal(prefix[:2], []byte("MZ")):
		result.Format = "windows-pe"
		result.Container, err = inspectPE(r, size)
	default:
		return report{}, errors.New("expected a Windows PE or standalone UFU")
	}
	if err != nil {
		return report{}, err
	}

	result.SHA256, err = hashRange(r, 0, size)
	if err != nil {
		return report{}, err
	}
	if result.Format == "ufu" {
		result.UFUSHA256 = result.SHA256
	} else {
		result.UFUSHA256, err = hashRange(r, result.Container.Offset, result.Container.Length)
		if err != nil {
			return report{}, err
		}
	}
	return result, nil
}

func hashRange(r io.ReaderAt, offset, length int64) (string, error) {
	hash := sha256.New()
	n, err := io.Copy(hash, io.NewSectionReader(r, offset, length))
	if err != nil {
		return "", err
	}
	if n != length {
		return "", io.ErrUnexpectedEOF
	}
	return hex.EncodeToString(hash.Sum(nil)), nil
}
