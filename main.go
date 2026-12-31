package main

import (
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"os"
)

func run(args []string, output io.Writer) error {
	if len(args) != 1 {
		return errors.New("usage: a6000-inspect <Sony updater.exe or firmware.dat>")
	}

	file, err := os.Open(args[0])
	if err != nil {
		return err
	}
	defer file.Close()

	info, err := file.Stat()
	if err != nil {
		return err
	}
	if !info.Mode().IsRegular() {
		return fmt.Errorf("%q is not a regular file", args[0])
	}

	result, err := inspect(file, info.Size())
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
