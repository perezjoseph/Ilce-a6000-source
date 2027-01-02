use std::collections::BTreeSet;
use std::fs;
use std::io::{self, ErrorKind, Read};
use std::path::Path;

const NAND_BYTES: u64 = 512 * 1024 * 1024 + 1024 * 1024 + 16 * 1024;
const KERNEL_WINDOW: u64 = 0x8062_8000 - 0x8003_8000;
const INITRD_WINDOW: u64 = 8 * 1024 * 1024;
const MODULES: [&str; 5] = [
    "kmod/devno.ko",
    "kmod/dmac.ko",
    "kmod/ldec.ko",
    "kmod/lld.ko",
    "kmod/nand.ko",
];

fn invalid(message: impl Into<String>) -> io::Error {
    io::Error::new(ErrorKind::InvalidData, message.into())
}

fn file_size(dir: &Path, name: &str) -> io::Result<u64> {
    let path = dir.join(name);
    let meta = fs::symlink_metadata(&path)
        .map_err(|e| io::Error::new(e.kind(), format!("{}: {e}", path.display())))?;
    if !meta.is_file() {
        return Err(invalid(format!("{name} must be a regular file")));
    }
    Ok(meta.len())
}

fn read_image(dir: &Path, name: &str, limit: u64) -> io::Result<Vec<u8>> {
    let size = file_size(dir, name)?;
    if size == 0 || size > limit {
        return Err(invalid(format!(
            "{name} is {size} bytes, outside its 1..={limit} byte boot window"
        )));
    }
    let mut data = Vec::with_capacity(size as usize);
    fs::File::open(dir.join(name))?
        .take(limit + 1)
        .read_to_end(&mut data)?;
    if data.len() as u64 != size {
        return Err(invalid(format!("{name} changed during the check")));
    }
    Ok(data)
}

fn field(header: &[u8], index: usize) -> io::Result<usize> {
    let start = 6 + 8 * index;
    let number = std::str::from_utf8(&header[start..start + 8])
        .ok()
        .filter(|s| s.bytes().all(|b| b.is_ascii_hexdigit()))
        .and_then(|s| u32::from_str_radix(s, 16).ok());
    number
        .map(|n| n as usize)
        .ok_or_else(|| invalid("invalid newc field in loader.cpio"))
}

fn padded<'a>(input: &mut &'a [u8], len: usize, offset: usize) -> io::Result<&'a [u8]> {
    let data = input
        .get(..len)
        .ok_or_else(|| invalid("truncated loader.cpio entry"))?;
    // newc aligns each name (including the 110-byte header) and payload separately.
    let padding = (4 - (offset + len) % 4) % 4;
    *input = input
        .get(len + padding..)
        .ok_or_else(|| invalid("missing loader.cpio alignment padding"))?;
    Ok(data)
}

fn check_loader(mut archive: &[u8]) -> io::Result<()> {
    let mut remaining: BTreeSet<&str> =
        MODULES.into_iter().chain(["init", "bin/a6kcopy"]).collect();
    loop {
        let header = archive
            .get(..110)
            .filter(|h| h.starts_with(b"070701"))
            .ok_or_else(|| invalid("missing newc header or trailer in loader.cpio"))?;
        archive = &archive[110..];
        let name = padded(&mut archive, field(header, 11)?, 110)?
            .strip_suffix(&[0])
            .ok_or_else(|| invalid("unterminated loader.cpio filename"))?;
        let data = padded(&mut archive, field(header, 6)?, 0)?;
        if name == b"TRAILER!!!" {
            if !data.is_empty() || archive.iter().any(|&b| b != 0) {
                return Err(invalid("unexpected data at loader.cpio trailer"));
            }
            break;
        }
        let Ok(name) = std::str::from_utf8(name) else {
            continue;
        };
        let module = MODULES.contains(&name);
        if !(module || matches!(name, "init" | "bin/a6kcopy")) {
            continue;
        }
        let mode = field(header, 1)?;
        if mode & 0o170000 != 0o100000 || !remaining.remove(name) {
            return Err(invalid(format!(
                "invalid type or duplicate boot component {name}"
            )));
        }
        if !module && mode & 0o111 == 0 {
            return Err(invalid(format!("{name} is missing its executable bit")));
        }
        if name == "init" {
            if !data.starts_with(b"#!") {
                return Err(invalid("expected the stage-one init script in loader.cpio"));
            }
        } else {
            // ELF32, little endian, version 1. Kernel modules use ET_REL, a6kcopy ET_EXEC.
            let elf_type = if module { 1 } else { 2 };
            if data.len() < 52
                || !data.starts_with(b"\x7fELF\x01\x01\x01")
                || data[16..20] != [elf_type, 0, 40, 0]
            {
                return Err(invalid(format!(
                    "{name} has an unexpected ELF type or ARM architecture"
                )));
            }
        }
    }
    if !remaining.is_empty() {
        return Err(invalid(format!(
            "loader.cpio is missing {}",
            remaining.into_iter().collect::<Vec<_>>().join(", ")
        )));
    }
    Ok(())
}

pub fn check(dir: &Path) -> io::Result<()> {
    for (name, expected) in [
        ("synth.nand", NAND_BYTES),
        ("handoff_80021000.bin", 4096),
        ("submicro_frames.bin", 256),
    ] {
        let size = file_size(dir, name)?;
        if size != expected {
            return Err(invalid(format!(
                "{name} is {size} bytes, expected {expected}"
            )));
        }
    }
    let kernel = read_image(dir, "vmlinux.bin", KERNEL_WINDOW)?;
    for marker in ["Linux version ", "ARM-CXD90014"] {
        if !kernel.windows(marker.len()).any(|w| w == marker.as_bytes()) {
            return Err(invalid(format!("vmlinux.bin is missing {marker:?}")));
        }
    }
    check_loader(&read_image(dir, "loader.cpio", INITRD_WINDOW)?)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn entry(name: &str, mode: u32, data: &[u8]) -> Vec<u8> {
        let mut archive = format!(
            "070701{}",
            [
                0,
                mode,
                0,
                0,
                1,
                0,
                data.len() as u32,
                0,
                0,
                0,
                0,
                name.len() as u32 + 1,
                0
            ]
            .map(|f| format!("{f:08x}"))
            .join("")
        )
        .into_bytes();
        archive.extend_from_slice(name.as_bytes());
        archive.push(0);
        archive.resize(archive.len().next_multiple_of(4), 0);
        archive.extend_from_slice(data);
        archive.resize(archive.len().next_multiple_of(4), 0);
        archive
    }

    fn valid_archive() -> Vec<u8> {
        let mut bytes = entry("init", 0o100755, b"#!/bin/sh\n");
        let mut elf = [0; 52];
        elf[..7].copy_from_slice(b"\x7fELF\x01\x01\x01");
        elf[16] = 2;
        elf[18] = 40;
        bytes.extend(entry("bin/a6kcopy", 0o100755, &elf));
        elf[16] = 1;
        for module in MODULES {
            bytes.extend(entry(module, 0o100644, &elf));
        }
        bytes.extend(entry("TRAILER!!!", 0, &[]));
        bytes
    }

    #[test]
    fn accepts_required_arm_boot_components() {
        check_loader(&valid_archive()).unwrap();
    }

    #[test]
    fn rejects_truncated_entries_and_wrong_architecture() {
        let mut bytes = valid_archive();
        assert!(check_loader(&bytes[..bytes.len() - 1]).is_err());
        let elf = bytes.windows(4).position(|s| s == b"\x7fELF").unwrap();
        bytes[elf + 18] = 62;
        assert!(check_loader(&bytes)
            .unwrap_err()
            .to_string()
            .contains("a6kcopy"));
        assert!(check_loader(&entry("TRAILER!!!", 0, &[])).is_err());
    }
}
