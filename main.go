package main

import (
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"os"

	"a6000-inspect/avelf"
)

func run(args []string, output io.Writer) error {
	elfMode := len(args) == 2 && args[0] == "av-elf"
	if !elfMode && len(args) != 1 {
		return errors.New("usage: a6000-inspect <Sony updater.exe or firmware.dat>\n       a6000-inspect av-elf <plaintext ARM ELF>")
	}

	path := args[len(args)-1]
	file, err := os.Open(path)
	if err != nil {
		return err
	}
	defer file.Close()

	info, err := file.Stat()
	if err != nil {
		return err
	}
	if !info.Mode().IsRegular() {
		return fmt.Errorf("%q is not a regular file", path)
	}

	var result any
	if elfMode {
		result, err = avelf.Inspect(file, info.Size())
	} else {
		result, err = inspect(file, info.Size())
	}
	if err != nil {
		return err
	}
	encoder := json.NewEncoder(output)
	encoder.SetIndent("", "  ")
	return encoder.Encode(result)
}

func main() {
	if err := run(os.Args[1:], os.Stdout); err != nil {
		fmt.Fprintln(os.Stderr, err)
		os.Exit(1)
	}
}
