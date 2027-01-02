use anyhow::{bail, ensure, Context, Result};
use memchr::memmem::Finder;
use serde::Serialize;
use sha2::{Digest, Sha256};
use std::io::{self, Read, Seek, SeekFrom};

const MAGIC: &[u8; 8] = b"\x89UFU\r\n\x1a\n";
const MAX_CHUNKS: usize = 4096;
const SCAN_BLOCK: usize = 64 * 1024;
const MAX_CANDIDATES: usize = 128;

#[derive(Debug, PartialEq, Eq, Serialize)]
pub struct Chunk {
    #[serde(rename = "type")]
    pub tag: String,
    pub header_offset: u64,
    pub data_offset: u64,
    pub length: u32,
}

#[derive(Debug, PartialEq, Eq, Serialize)]
pub struct Container {
    pub offset: u64,
    pub length: u64,
    pub chunks: Vec<Chunk>,
}

#[derive(Debug, Serialize)]
pub struct Report {
    pub format: &'static str,
    pub size: u64,
    pub sha256: String,
    pub ufu_sha256: String,
    pub ufu: Container,
}

fn read_at(file: &mut (impl Read + Seek), offset: u64, buf: &mut [u8]) -> io::Result<()> {
    file.seek(SeekFrom::Start(offset))?;
    file.read_exact(buf)
}

fn parse_ufu(file: &mut (impl Read + Seek), start: u64, limit: u64) -> Result<Container> {
    ensure!(
        limit.saturating_sub(start) >= 8,
        "invalid UFU: incomplete signature at {start:#x}"
    );
    let mut header = [0; 8];
    read_at(file, start, &mut header)?;
    ensure!(
        &header == MAGIC,
        "invalid UFU: wrong signature at {start:#x}"
    );
    let mut position = start + 8;
    let mut found_payload = false;
    let mut chunks = Vec::new();
    while chunks.len() < MAX_CHUNKS {
        ensure!(
            limit - position >= 8,
            "invalid UFU: missing DEND or incomplete chunk header at {position:#x}"
        );
        read_at(file, position, &mut header)?;
        let length = u32::from_be_bytes(header[..4].try_into()?);
        let tag = &header[4..];
        let data_start = position + 8;
        ensure!(
            tag.iter()
                .all(|c| c.is_ascii_uppercase() || c.is_ascii_digit())
                && u64::from(length) <= limit - data_start,
            "invalid UFU: invalid chunk header at {position:#x}"
        );
        ensure!(
            (tag == b"DATV") == chunks.is_empty() && (!chunks.is_empty() || length == 4),
            "invalid UFU: expected one four-byte DATV as the first chunk"
        );
        if tag == b"FDAT" {
            ensure!(
                !found_payload && length > 0,
                "invalid UFU: expected one nonempty FDAT"
            );
            found_payload = true;
        }
        chunks.push(Chunk {
            tag: std::str::from_utf8(tag)?.to_owned(),
            header_offset: position - start,
            data_offset: data_start - start,
            length,
        });
        position = data_start + u64::from(length);
        if tag == b"DEND" {
            ensure!(
                found_payload && length == 4,
                "invalid UFU: expected four-byte DEND after FDAT"
            );
            return Ok(Container {
                offset: start,
                length: position - start,
                chunks,
            });
        }
    }
    bail!("invalid UFU: chunk count exceeds {MAX_CHUNKS}");
}

fn find_ufu(file: &mut (impl Read + Seek), start: u64, end: u64) -> Result<Container> {
    let mut result = None;
    let mut candidates = 0;
    let mut position = start;
    let signature = Finder::new(MAGIC);
    // The overlap covers signatures split between successive 64 KiB blocks.
    let mut buffer = vec![0; SCAN_BLOCK + MAGIC.len() - 1];
    while end - position >= MAGIC.len() as u64 {
        let len = (end - position).min(buffer.len() as u64) as usize;
        let block = &mut buffer[..len];
        read_at(file, position, block)?;
        let Some(index) = signature.find(block) else {
            position += (len - MAGIC.len() + 1) as u64;
            continue;
        };
        position += index as u64;
        candidates += 1;
        ensure!(
            candidates <= MAX_CANDIDATES,
            "too many UFU signatures in PE overlay"
        );
        match parse_ufu(file, position, end) {
            Ok(ufu) => {
                ensure!(result.is_none(), "multiple UFU containers in PE overlay");
                position += ufu.length;
                result = Some(ufu);
            }
            Err(e) if e.is::<io::Error>() => return Err(e),
            Err(_) => position += 1,
        }
    }
    result.context("no UFU container found in PE overlay")
}

fn le16(bytes: &[u8], offset: usize) -> u16 {
    u16::from_le_bytes([bytes[offset], bytes[offset + 1]])
}

fn le32(bytes: &[u8], offset: usize) -> u32 {
    u32::from_le_bytes([
        bytes[offset],
        bytes[offset + 1],
        bytes[offset + 2],
        bytes[offset + 3],
    ])
}

fn coff_string_table_size(file: &mut (impl Read + Seek), size: u64, coff: &[u8]) -> Result<u32> {
    let symbols_start = u64::from(le32(coff, 12));
    if symbols_start == 0 {
        return Ok(4);
    }
    let mut index = 0u64;
    let total = u64::from(le32(coff, 16));
    let strings_start = symbols_start + total * 18;
    ensure!(strings_start + 4 <= size, "invalid PE symbol table range");
    let mut length = [0; 4];
    read_at(file, strings_start, &mut length)?;
    let string_size = u32::from_le_bytes(length).max(4);
    ensure!(
        strings_start + u64::from(string_size) <= size,
        "invalid PE string table range"
    );
    while index < total {
        let mut symbol = [0; 18];
        read_at(file, symbols_start + index * 18, &mut symbol)?;
        let name_offset = le32(&symbol, 4);
        if symbol[..4] == [0; 4] && name_offset != 0 {
            ensure!(
                (4..=string_size).contains(&name_offset),
                "invalid PE symbol name offset"
            );
        }
        index += 1 + u64::from(symbol[17]);
        ensure!(index <= total, "incomplete PE auxiliary symbol records");
    }
    Ok(string_size)
}

fn pe_overlay(file: &mut (impl Read + Seek), size: u64) -> Result<(u64, u64)> {
    ensure!(size >= 96, "incomplete DOS header");
    let mut pointer = [0; 4];
    read_at(file, 0x3c, &mut pointer)?;
    let pe = u64::from(u32::from_le_bytes(pointer));
    let mut coff = [0; 24];
    ensure!(pe + 24 <= size, "incomplete PE header");
    read_at(file, pe, &mut coff)?;
    ensure!(&coff[..4] == b"PE\0\0", "invalid PE file signature");
    let machine = le16(&coff, 4);
    ensure!(
        matches!(
            machine,
            0 | 0x014c | 0x01c4 | 0x8664 | 0xaa64 | 0x5032 | 0x5064 | 0x5128
        ),
        "unrecognized PE machine: {machine:#x}"
    );
    let strings = coff_string_table_size(file, size, &coff)?;
    let header_len = usize::from(le16(&coff, 20));
    let sections = u64::from(le16(&coff, 6));
    let sections_start = pe + 24 + header_len as u64;
    ensure!(
        header_len >= 2 && sections_start + sections * 40 <= size,
        "incomplete PE headers"
    );
    let mut optional = vec![0; header_len];
    read_at(file, pe + 24, &mut optional)?;
    let directories_start = match le16(&optional, 0) {
        0x010b => 96,
        0x020b => 112,
        _ => bail!("missing PE32 or PE32+ optional header"),
    };
    ensure!(
        header_len >= directories_start,
        "truncated PE optional header"
    );
    let dirs = u64::from(le32(&optional, directories_start - 4));
    ensure!(
        dirs * 8 == (header_len - directories_start) as u64,
        "inconsistent PE data directory count"
    );
    let headers_size = u64::from(le32(&optional, 60));
    ensure!(
        headers_size > 0 && headers_size <= size,
        "invalid PE headers size"
    );
    let mut start = headers_size;
    for i in 0..sections {
        let mut section = [0; 40];
        read_at(file, sections_start + i * 40, &mut section)?;
        let name_end = section[..8].iter().position(|&c| c == 0).unwrap_or(8);
        let name = String::from_utf8_lossy(&section[..name_end]);
        if let Some(offset) = name.strip_prefix('/') {
            ensure!(
                (4..=strings).contains(&offset.parse().context("invalid PE section name")?),
                "invalid PE section name offset"
            );
        }
        let relocations = u64::from(le16(&section, 32));
        if relocations > 0 {
            ensure!(
                u64::from(le32(&section, 24)) + relocations * 10 <= size,
                "invalid PE relocation table range"
            );
        }
        let raw_size = u64::from(le32(&section, 16));
        let offset = u64::from(le32(&section, 20));
        if raw_size != 0 {
            let end = offset + raw_size;
            ensure!(
                offset >= headers_size && end <= size,
                "PE section {name:?} lies outside file data"
            );
            start = start.max(end);
        }
    }
    if dirs > 4 {
        // Unlike other data directories, the certificate table uses a file offset.
        let certificate = directories_start + 4 * 8;
        let offset = u64::from(le32(&optional, certificate));
        let length = u64::from(le32(&optional, certificate + 4));
        if offset != 0 || length != 0 {
            ensure!(
                offset >= start && length > 0 && offset + length <= size,
                "invalid PE certificate table range"
            );
            return Ok((start, offset));
        }
    }
    Ok((start, size))
}

fn hash_range(file: &mut (impl Read + Seek), start: u64, length: u64) -> Result<String> {
    file.seek(SeekFrom::Start(start))?;
    let mut hash = Sha256::new();
    let read = io::copy(&mut file.take(length), &mut hash)?;
    ensure!(read == length, "unexpected end of file while hashing");
    Ok(format!("{:x}", hash.finalize()))
}

pub fn inspect(file: &mut (impl Read + Seek), size: u64) -> Result<Report> {
    ensure!(size >= 8, "file is too short for a PE or UFU header");
    let mut prefix = [0; 8];
    read_at(file, 0, &mut prefix)?;
    let (format, ufu) = if &prefix == MAGIC {
        let ufu = parse_ufu(file, 0, size)?;
        ensure!(
            ufu.length == size,
            "standalone UFU has trailing bytes after DEND"
        );
        ("ufu", ufu)
    } else if prefix.starts_with(b"MZ") {
        let (start, end) = pe_overlay(file, size).context("read PE")?;
        ("windows-pe", find_ufu(file, start, end)?)
    } else {
        bail!("expected a Windows PE or standalone UFU");
    };
    let sha256 = hash_range(file, 0, size)?;
    let ufu_sha256 = if format == "ufu" {
        sha256.clone()
    } else {
        hash_range(file, ufu.offset, ufu.length)?
    };
    Ok(Report {
        format,
        size,
        sha256,
        ufu_sha256,
        ufu,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::fs::File;
    use std::io::Cursor;
    use std::path::PathBuf;

    fn record(tag: &[u8; 4], data: &[u8]) -> Vec<u8> {
        [&(data.len() as u32).to_be_bytes()[..], &tag[..], data].concat()
    }

    fn fixture_ufu(records: &[&[u8]]) -> Vec<u8> {
        let mut data = MAGIC.to_vec();
        for record in records {
            data.extend_from_slice(record);
        }
        data
    }

    fn sample() -> Vec<u8> {
        fixture_ufu(&[
            &record(b"DATV", &[1, 0, 0, 0]),
            &record(b"EX01", &[4, 5]),
            &record(b"FDAT", &[0x7f, 0x80, 0x81]),
            &record(b"DEND", &[0; 4]),
        ])
    }

    fn inspect_bytes(data: &[u8]) -> Result<Report> {
        inspect(&mut Cursor::new(data), data.len() as u64)
    }

    fn expected_chunk(tag: &str, header_offset: u64, length: u32) -> Chunk {
        Chunk {
            tag: tag.to_owned(),
            header_offset,
            data_offset: header_offset + 8,
            length,
        }
    }

    #[test]
    fn prefixed_ufu_and_standalone_report() {
        let data = sample();
        let with_prefix = [&b"prefix"[..], &data, b"suffix"].concat();
        let ufu = parse_ufu(&mut Cursor::new(&with_prefix), 6, with_prefix.len() as u64).unwrap();
        assert_eq!(ufu.offset, 6);
        assert_eq!(ufu.length, data.len() as u64);
        assert_eq!(
            ufu.chunks,
            [
                expected_chunk("DATV", 8, 4),
                expected_chunk("EX01", 20, 2),
                expected_chunk("FDAT", 30, 3),
                expected_chunk("DEND", 41, 4)
            ]
        );
        let report = inspect_bytes(&data).unwrap();
        assert_eq!(report.format, "ufu");
        assert_eq!(report.size, data.len() as u64);
        assert_eq!(report.ufu.offset, 0);
        assert_eq!(report.ufu.chunks, ufu.chunks);
        assert_eq!(report.sha256, format!("{:x}", Sha256::digest(&data)));
        assert_eq!(report.ufu_sha256, report.sha256);
        assert!(inspect_bytes(&[data.as_slice(), &[0]].concat()).is_err());
    }

    #[test]
    fn malformed_records_and_declared_bounds() {
        let version = record(b"DATV", &[1, 0, 0, 0]);
        let payload = record(b"FDAT", &[0x7f]);
        let end = record(b"DEND", &[0; 4]);
        let mut cases = vec![
            fixture_ufu(&[&payload, &version, &end]),
            fixture_ufu(&[&record(b"DATV", &[]), &payload, &end]),
            fixture_ufu(&[&version, &version, &payload, &end]),
            fixture_ufu(&[&version, &end]),
            fixture_ufu(&[&version, &record(b"FDAT", &[]), &end]),
            fixture_ufu(&[&version, &payload, &payload, &end]),
            fixture_ufu(&[&version, &payload]),
            fixture_ufu(&[&version, &payload, &record(b"DEND", &[])]),
            fixture_ufu(&[&version, &record(b"BAD!", &[]), &payload, &end]),
            fixture_ufu(&[&version, &payload, &end[..7]]),
            fixture_ufu(&[&version, &payload, &end[..end.len() - 1]]),
            fixture_ufu(&[
                &version,
                &record(b"EX01", &[]).repeat(MAX_CHUNKS),
                &payload,
                &end,
            ]),
        ];
        let mut bad_magic = sample();
        bad_magic[0] = 0;
        cases.push(bad_magic);
        let mut too_long = sample();
        too_long[30..34].fill(0xff);
        cases.push(too_long);
        for input in cases {
            assert!(parse_ufu(&mut Cursor::new(&input), 0, input.len() as u64).is_err());
        }
        let input = sample();
        for (start, limit) in [(9, 8), (u64::MAX, 8), (0, input.len() as u64 - 1)] {
            assert!(parse_ufu(&mut Cursor::new(&input), start, limit).is_err());
        }
    }

    const SECTION_START: usize = 0x200;
    const OVERLAY_START: usize = 0x400;
    const PE_START: usize = 0x80;
    const OPTIONAL_START: usize = PE_START + 24;

    fn put16(bytes: &mut [u8], offset: usize, value: u16) {
        bytes[offset..offset + 2].copy_from_slice(&value.to_le_bytes());
    }

    fn put32(bytes: &mut [u8], offset: usize, value: u32) {
        bytes[offset..offset + 4].copy_from_slice(&value.to_le_bytes());
    }

    fn fixture_pe(pe64: bool, overlay: &[u8], certificate: Option<&[u8]>) -> Vec<u8> {
        let (machine, magic, directories) = if pe64 {
            (0x8664, 0x20b, 112)
        } else {
            (0x014c, 0x10b, 96)
        };
        let mut bytes = vec![0; OVERLAY_START];
        bytes[..2].copy_from_slice(b"MZ");
        put32(&mut bytes, 0x3c, PE_START as u32);
        bytes[PE_START..PE_START + 4].copy_from_slice(b"PE\0\0");
        put16(&mut bytes, PE_START + 4, machine);
        put16(&mut bytes, PE_START + 6, 1);
        put16(&mut bytes, PE_START + 20, (directories + 16 * 8) as u16);
        put16(&mut bytes, PE_START + 22, 2);
        put16(&mut bytes, OPTIONAL_START, magic);
        put32(&mut bytes, OPTIONAL_START + 32, 0x1000);
        put32(&mut bytes, OPTIONAL_START + 36, SECTION_START as u32);
        put32(&mut bytes, OPTIONAL_START + 56, 0x2000);
        put32(&mut bytes, OPTIONAL_START + 60, SECTION_START as u32);
        put32(&mut bytes, OPTIONAL_START + directories - 4, 16);
        let section = OPTIONAL_START + directories + 16 * 8;
        bytes[section..section + 5].copy_from_slice(b".text");
        put32(&mut bytes, section + 8, SECTION_START as u32);
        put32(&mut bytes, section + 12, 0x1000);
        put32(&mut bytes, section + 16, SECTION_START as u32);
        put32(&mut bytes, section + 20, SECTION_START as u32);
        put32(&mut bytes, section + 36, 0x60000020);
        bytes.extend_from_slice(overlay);
        if let Some(data) = certificate {
            let start = bytes.len().next_multiple_of(8);
            let record_len = data.len() + 8;
            let table_len = record_len.next_multiple_of(8);
            bytes.resize(start + table_len, 0);
            put32(&mut bytes, OPTIONAL_START + directories + 32, start as u32);
            put32(
                &mut bytes,
                OPTIONAL_START + directories + 36,
                table_len as u32,
            );
            put32(&mut bytes, start, record_len as u32);
            put16(&mut bytes, start + 4, 0x200);
            put16(&mut bytes, start + 6, 2);
            bytes[start + 8..start + record_len].copy_from_slice(data);
        }
        bytes
    }

    #[test]
    fn pe32_and_pe32_plus_accept_only_valid_overlay() {
        let ufu = sample();
        let prefix = [&b"prefix"[..], MAGIC, b"\xff\xff\xff\xffFAKE"].concat();
        let overlay = [prefix.as_slice(), &ufu, b"footer"].concat();
        for pe64 in [false, true] {
            let bytes = fixture_pe(pe64, &overlay, None);
            let report = inspect_bytes(&bytes).unwrap();
            assert_eq!(report.format, "windows-pe");
            assert_eq!(report.ufu.offset, (OVERLAY_START + prefix.len()) as u64);
            assert_eq!(report.ufu.length, ufu.len() as u64);
            assert_eq!(report.sha256, format!("{:x}", Sha256::digest(&bytes)));
            assert_eq!(report.ufu_sha256, format!("{:x}", Sha256::digest(&ufu)));
        }
    }

    #[test]
    fn pe_scan_boundaries_and_ambiguous_containers() {
        let ufu = sample();
        let mut spanning = vec![0; SCAN_BLOCK - 4];
        spanning.extend_from_slice(&ufu);
        let bytes = fixture_pe(false, &spanning, None);
        assert_eq!(
            inspect_bytes(&bytes).unwrap().ufu.offset,
            (OVERLAY_START + SCAN_BLOCK - 4) as u64
        );
        let mut mapped = fixture_pe(false, b"unrelated overlay", None);
        mapped[SECTION_START..SECTION_START + ufu.len()].copy_from_slice(&ufu);
        assert!(inspect_bytes(&mapped).is_err());
        assert!(inspect_bytes(&fixture_pe(false, b"", Some(&ufu))).is_err());
        let signed = inspect_bytes(&fixture_pe(false, &ufu, Some(&ufu))).unwrap();
        assert_eq!(signed.ufu.offset, OVERLAY_START as u64);
        assert_eq!(signed.ufu_sha256, format!("{:x}", Sha256::digest(&ufu)));
        assert!(inspect_bytes(&fixture_pe(false, &ufu.repeat(2), None)).is_err());
        assert!(
            inspect_bytes(&fixture_pe(false, &MAGIC.repeat(MAX_CANDIDATES + 1), None)).is_err()
        );
        let nested = fixture_ufu(&[
            &record(b"DATV", &[0; 4]),
            &record(b"FDAT", &ufu),
            &record(b"DEND", &[0; 4]),
        ]);
        assert_eq!(
            inspect_bytes(&fixture_pe(false, &nested, None))
                .unwrap()
                .ufu
                .length,
            nested.len() as u64
        );
    }

    #[test]
    fn pe_rejects_invalid_header_and_section_ranges() {
        let bytes = fixture_pe(false, &sample(), Some(b"dummy"));
        let section = OPTIONAL_START + 224;
        for (offset, value) in [
            (0x3c, u32::MAX),
            (OPTIONAL_START + 60, 0),
            (OPTIONAL_START + 92, 17),
            (section + 16, u32::MAX),
            (section + 20, 12),
            (OPTIONAL_START + 96 + 32, SECTION_START as u32),
            (OPTIONAL_START + 96 + 36, 0),
            (PE_START + 12, u32::MAX),
        ] {
            let mut invalid = bytes.clone();
            put32(&mut invalid, offset, value);
            assert!(inspect_bytes(&invalid).is_err(), "field {offset:x}");
        }
    }

    #[test]
    fn truncated_and_mutated_frames_preserve_chunk_bounds() {
        let original = sample();
        for limit in 0..original.len() {
            assert!(parse_ufu(&mut Cursor::new(&original), 0, limit as u64).is_err());
        }
        for index in 0..original.len() {
            for replacement in [0, b'A', b'9', 0xff] {
                let mut data = original.clone();
                data[index] = replacement;
                let Ok(ufu) = parse_ufu(&mut Cursor::new(&data), 0, data.len() as u64) else {
                    continue;
                };
                assert!(ufu.length <= data.len() as u64);
                assert_eq!(ufu.chunks.first().unwrap().tag, "DATV");
                assert_eq!(ufu.chunks.last().unwrap().tag, "DEND");
                assert_eq!(
                    ufu.chunks
                        .iter()
                        .filter(|c| c.tag == "FDAT" && c.length > 0)
                        .count(),
                    1
                );
                let mut cursor = MAGIC.len() as u64;
                for chunk in ufu.chunks {
                    assert_eq!(chunk.header_offset, cursor);
                    assert_eq!(chunk.data_offset, cursor + 8);
                    cursor = chunk.data_offset + u64::from(chunk.length);
                    assert!(cursor <= ufu.length);
                }
                assert_eq!(cursor, ufu.length);
            }
        }
    }

    #[test]
    fn stock_321() -> Result<()> {
        let Some(dir) = std::env::var_os("A6000_STOCK_DIR").filter(|s| !s.is_empty()) else {
            return Ok(());
        };
        let dir = PathBuf::from(dir);
        let ufu_hash = "29aef21ab9b5c2e98388974ac9749c2cbfb1815273b444e62f2e41398aa8892f";
        let exe_hash = "0c3e61b03daafa469f4dfcb04decf0983088e609d7c32a29f356dab57ce45d57";
        for (name, format, size, offset, digest) in [
            (
                "Update_ILCE6000V321.exe",
                "windows-pe",
                216_393_792,
                0x80242,
                exe_hash,
            ),
            (
                "Stock321/FirmwareData_ILCE6000V321.dat",
                "ufu",
                212_988_056,
                0,
                ufu_hash,
            ),
        ] {
            let mut file = File::open(dir.join(name))?;
            assert_eq!(file.metadata()?.len(), size);
            let report = inspect(&mut file, size)?;
            assert_eq!((report.format, report.size), (format, size));
            assert_eq!(
                (report.sha256.as_str(), report.ufu_sha256.as_str()),
                (digest, ufu_hash)
            );
            assert_eq!(
                (report.ufu.offset, report.ufu.length),
                (offset, 212_988_056)
            );
            assert_eq!(
                report.ufu.chunks,
                [
                    expected_chunk("DATV", 0x08, 4),
                    expected_chunk("PROV", 0x14, 4),
                    expected_chunk("UDID", 0x20, 92),
                    expected_chunk("FDAT", 0x84, 212_987_904),
                    expected_chunk("DEND", 0xcb1f08c, 4)
                ]
            );
        }
        Ok(())
    }
}
