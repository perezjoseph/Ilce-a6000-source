//! Inventories dynamic symbols in plaintext ARM32 little-endian ELF files.

use anyhow::{anyhow, ensure, Result};
use elf::{abi, endian::LittleEndian, ElfBytes};
use serde::Serialize;
use sha2::{Digest, Sha256};

#[derive(Debug, PartialEq, Eq, Clone, Serialize)]
pub struct Function {
    /// Raw ELF symbol value, including the Thumb state bit.
    pub address: u64,
    pub size: u64,
}

#[derive(Debug, PartialEq, Eq, Clone, Serialize)]
pub struct Report {
    pub elf_type: String,
    pub sha256: String,
    pub dynamic_symbols: String,
    pub scenario_run: Vec<Function>,
    #[serde(skip_serializing_if = "Vec::is_empty")]
    pub scenario_run_cxx: Vec<Function>,
    pub osal_imports: Vec<String>,
}

fn type_name(value: u16) -> String {
    let (base, name) = match value {
        abi::ET_NONE => (abi::ET_NONE, "ET_NONE"),
        abi::ET_REL => (abi::ET_REL, "ET_REL"),
        abi::ET_EXEC => (abi::ET_EXEC, "ET_EXEC"),
        abi::ET_DYN => (abi::ET_DYN, "ET_DYN"),
        abi::ET_CORE..abi::ET_LOOS => (abi::ET_CORE, "ET_CORE"),
        abi::ET_LOOS..abi::ET_HIOS => (abi::ET_LOOS, "ET_LOOS"),
        abi::ET_HIOS => (abi::ET_HIOS, "ET_HIOS"),
        abi::ET_LOPROC..abi::ET_HIPROC => (abi::ET_LOPROC, "ET_LOPROC"),
        abi::ET_HIPROC => (abi::ET_HIPROC, "ET_HIPROC"),
    };
    if value == base {
        name.to_owned()
    } else {
        format!("{name}+{}", value - base)
    }
}

pub fn inspect(data: &[u8]) -> Result<Report> {
    ensure!(
        data.len() >= 52,
        "input is too short for an ARM32 ELF header"
    );
    ensure!(
        &data[..4] == b"\x7fELF",
        "input must be a plaintext ELF file"
    );
    ensure!(
        data[4] == abi::ELFCLASS32
            && data[5] == abi::ELFDATA2LSB
            && u16::from_le_bytes([data[18], data[19]]) == abi::EM_ARM,
        "expected a little-endian ARM32 ELF file"
    );
    let file =
        ElfBytes::<LittleEndian>::minimal_parse(data).map_err(|e| anyhow!("parse ELF: {e}"))?;
    ensure!(file.ehdr.version == 1, "invalid ELF version");
    let (sections, names) = file
        .section_headers_with_strtab()
        .map_err(|e| anyhow!("read section headers: {e}"))?;
    if let Some(sections) = sections {
        for section in sections {
            if let Some(names) = names {
                names
                    .get_raw(section.sh_name as usize)
                    .map_err(|e| anyhow!("read section name: {e}"))?;
            }
            if section.sh_type == abi::SHT_DYNSYM {
                ensure!(
                    section.sh_size > 0 && section.sh_size % 16 == 0,
                    "invalid dynamic symbol table size"
                );
                ensure!(
                    section.sh_link != 0,
                    "dynamic symbol table has no string table"
                );
            }
        }
    }
    let table = file
        .dynamic_symbol_table()
        .map_err(|e| anyhow!("read dynamic symbols: {e}"))?;
    let mut report = Report {
        elf_type: type_name(file.ehdr.e_type),
        sha256: format!("{:x}", Sha256::digest(data)),
        dynamic_symbols: if table.is_some() { "present" } else { "absent" }.to_owned(),
        scenario_run: Vec::new(),
        scenario_run_cxx: Vec::new(),
        osal_imports: Vec::new(),
    };
    if let Some((symbols, strings)) = table {
        for symbol in symbols.iter().skip(1) {
            if symbol.st_symtype() != abi::STT_FUNC {
                continue;
            }
            let name = strings.get_raw(symbol.st_name as usize).unwrap_or_default();
            if symbol.st_shndx == abi::SHN_UNDEF {
                if matches!(symbol.st_bind(), abi::STB_GLOBAL | abi::STB_WEAK)
                    && name.starts_with(b"osal_")
                {
                    report
                        .osal_imports
                        .push(String::from_utf8_lossy(name).into_owned());
                }
            } else if symbol.st_bind() == abi::STB_GLOBAL && symbol.st_vis() == abi::STV_DEFAULT {
                let function = Function {
                    address: symbol.st_value,
                    size: symbol.st_size,
                };
                match name {
                    b"scenario_run" => report.scenario_run.push(function),
                    b"_Z12scenario_runPvii" => report.scenario_run_cxx.push(function),
                    _ => (),
                }
            }
        }
        report.osal_imports.sort_unstable();
        report.osal_imports.dedup();
    }
    Ok(report)
}

#[cfg(test)]
mod tests {
    use super::*;

    struct Symbol<'a> {
        name: &'a str,
        info: u8,
        visibility: u8,
        section: u16,
        address: u32,
        size: u32,
    }

    fn fixture(rows: Option<&[Symbol<'_>]>) -> Vec<u8> {
        let mut data = vec![0; 52];
        data[..7].copy_from_slice(b"\x7fELF\x01\x01\x01");
        data[16..18].copy_from_slice(&abi::ET_DYN.to_le_bytes());
        data[18..20].copy_from_slice(&abi::EM_ARM.to_le_bytes());
        data[20..24].copy_from_slice(&1u32.to_le_bytes());
        data[40..42].copy_from_slice(&52u16.to_le_bytes());
        data[46..48].copy_from_slice(&40u16.to_le_bytes());
        let mut sections = vec![
            [0u32; 10],
            [1, abi::SHT_PROGBITS, 6, 0x1000, 52, 8, 0, 0, 4, 0],
        ];
        data.extend_from_slice(&[0; 8]);
        if let Some(rows) = rows {
            let mut strings = vec![0];
            let mut symbols = vec![0; 16];
            for row in rows {
                symbols.extend_from_slice(&(strings.len() as u32).to_le_bytes());
                symbols.extend_from_slice(&row.address.to_le_bytes());
                symbols.extend_from_slice(&row.size.to_le_bytes());
                symbols.push(row.info);
                symbols.push(row.visibility);
                symbols.extend_from_slice(&row.section.to_le_bytes());
                strings.extend_from_slice(row.name.as_bytes());
                strings.push(0);
            }
            sections.push([
                7,
                abi::SHT_STRTAB,
                0,
                0,
                data.len() as u32,
                strings.len() as u32,
                0,
                0,
                1,
                0,
            ]);
            data.extend_from_slice(&strings);
            data.resize(data.len().next_multiple_of(4), 0);
            sections.push([
                15,
                abi::SHT_DYNSYM,
                0,
                0,
                data.len() as u32,
                symbols.len() as u32,
                2,
                1,
                4,
                16,
            ]);
            data.extend_from_slice(&symbols);
        }
        let names = b"\0.text\0.dynstr\0.dynsym\0.shstrtab\0";
        data[50..52].copy_from_slice(&(sections.len() as u16).to_le_bytes());
        sections.push([
            23,
            abi::SHT_STRTAB,
            0,
            0,
            data.len() as u32,
            names.len() as u32,
            0,
            0,
            1,
            0,
        ]);
        data.extend_from_slice(names);
        data.resize(data.len().next_multiple_of(4), 0);
        let section_offset = data.len() as u32;
        data[32..36].copy_from_slice(&section_offset.to_le_bytes());
        data[48..50].copy_from_slice(&(sections.len() as u16).to_le_bytes());
        for value in sections.into_iter().flatten() {
            data.extend_from_slice(&value.to_le_bytes());
        }
        data
    }

    #[test]
    fn inspect_dynamic_symbols() {
        let function = |name, binding, visibility, section, address, size| Symbol {
            name,
            info: binding << 4 | abi::STT_FUNC,
            visibility,
            section,
            address,
            size,
        };
        let data = fixture(Some(&[
            function(
                "scenario_run",
                abi::STB_GLOBAL,
                abi::STV_DEFAULT,
                1,
                0x1001,
                8,
            ),
            function(
                "scenario_run",
                abi::STB_GLOBAL,
                abi::STV_HIDDEN,
                1,
                0x1003,
                8,
            ),
            function("scenario_run", abi::STB_GLOBAL, abi::STV_DEFAULT, 0, 0, 0),
            function(
                "_Z12scenario_runPvii",
                abi::STB_GLOBAL,
                abi::STV_DEFAULT,
                1,
                0x1005,
                4,
            ),
            function(
                "_Z12scenario_runPvii",
                abi::STB_WEAK,
                abi::STV_DEFAULT,
                1,
                0x1007,
                4,
            ),
            function("osal_send", abi::STB_GLOBAL, abi::STV_DEFAULT, 0, 0, 0),
            function("osal_receive", abi::STB_WEAK, abi::STV_DEFAULT, 0, 0, 0),
            function("osal_send", abi::STB_GLOBAL, abi::STV_DEFAULT, 0, 0, 0),
            function(
                "osal_local",
                abi::STB_GLOBAL,
                abi::STV_DEFAULT,
                1,
                0x1001,
                8,
            ),
            Symbol {
                name: "osal_data",
                info: (abi::STB_GLOBAL << 4) | abi::STT_OBJECT,
                visibility: 0,
                section: 0,
                address: 0,
                size: 0,
            },
            function("other_import", abi::STB_GLOBAL, abi::STV_DEFAULT, 0, 0, 0),
        ]));
        assert_eq!(
            inspect(&data).unwrap(),
            Report {
                elf_type: "ET_DYN".into(),
                sha256: format!("{:x}", Sha256::digest(&data)),
                dynamic_symbols: "present".into(),
                scenario_run: vec![Function {
                    address: 0x1001,
                    size: 8
                }],
                scenario_run_cxx: vec![Function {
                    address: 0x1005,
                    size: 4
                }],
                osal_imports: vec!["osal_receive".into(), "osal_send".into()],
            }
        );
    }

    #[test]
    fn absent_and_empty_dynamic_symbol_tables() {
        for (rows, status) in [(None, "absent"), (Some(&[][..]), "present")] {
            let report = inspect(&fixture(rows)).unwrap();
            assert_eq!(report.dynamic_symbols, status);
            let json = serde_json::to_value(report).unwrap();
            assert_eq!(json["scenario_run"], serde_json::json!([]));
            assert_eq!(json["osal_imports"], serde_json::json!([]));
            assert!(json.get("scenario_run_cxx").is_none());
        }
    }

    #[test]
    fn rejects_invalid_elf() {
        let input = fixture(Some(&[]));
        for (index, value) in [(0, 0), (4, 2), (5, 2), (18, 3), (20, 0)] {
            let mut data = input.clone();
            data[index] = value;
            assert!(inspect(&data).is_err(), "input byte {index}");
        }
        assert!(inspect(&input[..16]).is_err());
        assert!(inspect(&input[..input.len() - 1]).is_err());
        let section_offset = u32::from_le_bytes(input[32..36].try_into().unwrap()) as usize;
        for size in [0u32, 15, 17] {
            let mut data = input.clone();
            let size_field = section_offset + 3 * 40 + 20;
            data[size_field..size_field + 4].copy_from_slice(&size.to_le_bytes());
            assert!(inspect(&data).is_err(), "dynamic symbol table size {size}");
        }
    }
}
