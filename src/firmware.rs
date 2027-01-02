use crate::{avelf, tpzl::le_word};
use anyhow::{ensure, Context, Result};
use memchr::memmem::Finder;
use serde::Serialize;
use sha2::{Digest, Sha256};
use std::collections::BTreeMap;
use std::fs::{self, File};
use std::io::{ErrorKind, Read};
use std::path::Path;

#[derive(Serialize)]
#[serde(rename_all = "PascalCase")]
pub struct Partition {
    pub device: String,
    pub start: u32,
    pub size: u32,
    #[serde(rename = "Type")]
    pub kind: u32,
    pub flags: u32,
    pub image_bytes: u64,
    pub signature: String,
}

#[derive(Serialize)]
#[serde(rename_all = "PascalCase")]
pub struct Vector {
    pub address: u32,
    pub offset: u32,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub thumb_call: Option<u32>,
}

#[derive(Serialize)]
pub struct CameraImage {
    #[serde(rename = "SHA256")]
    pub sha256: String,
    #[serde(rename = "DFESHA256")]
    pub dfe_sha256: String,
    #[serde(rename = "DFEBytes")]
    pub dfe_bytes: usize,
    #[serde(rename = "DFEOffsets")]
    pub dfe_offsets: Option<Vec<usize>>,
    #[serde(rename = "InferredBase")]
    pub inferred_base: u32,
    #[serde(rename = "Vectors")]
    pub vectors: Vec<Vector>,
}

#[derive(Serialize)]
#[serde(rename_all = "PascalCase")]
pub struct TreeReport {
    pub harness: avelf::Report,
    pub partitions: Vec<Partition>,
    pub camera: CameraImage,
    pub scenarios: BTreeMap<String, avelf::Report>,
}

// partinf.conf accepts base-prefixed integers, including leading-zero octal.
fn table_number(value: &str) -> Result<u32> {
    let value = value.trim();
    let (radix, digits) = if value.starts_with("0x") || value.starts_with("0X") {
        (16, &value[2..])
    } else if value.starts_with("0b") || value.starts_with("0B") {
        (2, &value[2..])
    } else if value.starts_with("0o") || value.starts_with("0O") {
        (8, &value[2..])
    } else if value.len() > 1 && value.starts_with('0') {
        (8, &value[1..])
    } else {
        (10, value)
    };
    let digits = if radix != 10 {
        digits.strip_prefix('_').unwrap_or(digits)
    } else {
        digits
    };
    ensure!(
        !digits.is_empty()
            && digits
                .split('_')
                .all(|part| { !part.is_empty() && part.chars().all(|ch| ch.is_digit(radix)) }),
        "invalid integer {value:?}"
    );
    let parsed = if digits.contains('_') {
        u32::from_str_radix(&digits.replace('_', ""), radix)
    } else {
        u32::from_str_radix(digits, radix)
    };
    parsed.with_context(|| format!("invalid integer {value:?}"))
}

fn partitions(data: &str) -> Result<Vec<Partition>> {
    let mut rows = Vec::new();
    for (index, row) in data.lines().enumerate() {
        let row = row.split('#').next().unwrap_or_default().trim();
        if row.is_empty() {
            continue;
        }
        let line = index + 1;
        let parts: Vec<_> = row.split(',').collect();
        ensure!(parts.len() == 4, "bad partition row {line}");
        let field =
            |i: usize| table_number(parts[i]).with_context(|| format!("partition row {line}"));
        rows.push(Partition {
            device: format!("nflasha{}", rows.len() + 1),
            start: field(0)?,
            size: field(1)?,
            kind: field(2)?,
            flags: field(3)?,
            image_bytes: 0,
            signature: String::new(),
        });
    }
    ensure!(!rows.is_empty(), "empty partition table");
    Ok(rows)
}

fn camera(data: &[u8], dfe: &[u8]) -> Result<CameraImage> {
    ensure!(
        data.len() >= 0x4c
            && le_word(data) == 0xea00000a
            && &data[4..8] == b"ORIL"
            && le_word(&data[0x44..]) == 0xe92d5ff0
            && !dfe.is_empty(),
        "expected 3.21 ORIL layout and nonempty DFE"
    );
    let finder = Finder::new(dfe);
    let mut dfe_offsets = Vec::new();
    let mut pos = 0;
    while let Some(offset) = finder.find(&data[pos..]) {
        let found = pos + offset;
        dfe_offsets.push(found);
        pos = found + 1;
    }
    // The first pointer is the register-saving wrapper following the reset stub.
    let inferred_base = le_word(&data[12..]).wrapping_sub(0x44);
    let mut vectors = Vec::new();
    for i in (12..0x30).step_by(4) {
        let address = le_word(&data[i..]);
        let offset = address.wrapping_sub(inferred_base);
        ensure!(
            address >= inferred_base
                && offset.is_multiple_of(4)
                && offset as usize <= data.len() - 8,
            "invalid ORIL pointer at {i:#x}"
        );
        let wrapper = &data[offset as usize..];
        let op = le_word(&wrapper[4..]);
        let thumb_call = if le_word(wrapper) == 0xe92d5ff0 && op >> 25 == 0x7d {
            // A32 BLX encodes a signed displacement relative to the instruction PC + 8.
            let delta = ((op << 8) as i32 >> 6) as u32 | ((op >> 23) & 2);
            Some(address.wrapping_add(12).wrapping_add(delta))
        } else {
            None
        };
        vectors.push(Vector {
            address,
            offset,
            thumb_call,
        });
    }
    Ok(CameraImage {
        sha256: format!("{:x}", Sha256::digest(data)),
        dfe_sha256: format!("{:x}", Sha256::digest(dfe)),
        dfe_bytes: dfe.len(),
        dfe_offsets: (!dfe_offsets.is_empty()).then_some(dfe_offsets),
        inferred_base,
        vectors,
    })
}

fn read_file(path: &Path) -> Result<Vec<u8>> {
    fs::read(path).with_context(|| path.display().to_string())
}

// Partition signatures may be binary. The report replaces each invalid UTF-8 byte.
fn signature_text(bytes: &[u8; 4]) -> String {
    let mut text = String::with_capacity(4);
    for chunk in bytes.utf8_chunks() {
        text.push_str(chunk.valid());
        text.extend(chunk.invalid().iter().map(|_| char::REPLACEMENT_CHARACTER));
    }
    text
}

pub fn inspect_tree(root: &Path) -> Result<TreeReport> {
    let base = root.join("firmware.tar_unpacked");
    let dev = base.join("0700_part_image/dev");
    let usr = dev.join("nflasha15_unpacked_unpacked");
    let table = read_file(&base.join("0300_partconf/partinf.conf"))?;
    let mut partitions = partitions(&String::from_utf8_lossy(&table))?;
    for partition in &mut partitions {
        let path = dev.join(&partition.device);
        let mut image = match File::open(&path) {
            Err(e) if e.kind() == ErrorKind::NotFound => continue,
            opened => opened.with_context(|| path.display().to_string())?,
        };
        let mut signature = [0; 4];
        partition.image_bytes = image.metadata()?.len();
        image
            .read_exact(&mut signature)
            .with_context(|| partition.device.clone())?;
        partition.signature = signature_text(&signature);
    }
    let camera = camera(
        &read_file(&dev.join("nflasha3_unpacked_unpacked/av-cam.bin"))?,
        &read_file(&usr.join("dfe/dfe.bin"))?,
    )?;
    let harness =
        avelf::inspect(&read_file(&usr.join("bin/scenario.elf"))?).context("scenario.elf")?;
    let scenario_dir = usr.join("scenario");
    let mut entries = fs::read_dir(&scenario_dir)
        .with_context(|| scenario_dir.display().to_string())?
        .collect::<std::io::Result<Vec<_>>>()?;
    entries.sort_by_key(|e| e.file_name());
    let mut scenarios = BTreeMap::new();
    for entry in entries {
        let name = entry.file_name().to_string_lossy().into_owned();
        if name.ends_with(".so") {
            let info = avelf::inspect(&read_file(&entry.path())?).with_context(|| name.clone())?;
            scenarios.insert(name, info);
        }
    }
    ensure!(
        !scenarios.is_empty(),
        "no scenario libraries in {}",
        scenario_dir.display()
    );
    Ok(TreeReport {
        harness,
        partitions,
        camera,
        scenarios,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use serde_json::{to_value, Value};

    #[test]
    fn partition_rows() {
        let rows = partitions("# table\r\n0x10,0x20,3,0xffffffff\r\n0x30,0,0,0").unwrap();
        assert_eq!(rows.len(), 2);
        assert_eq!(rows[1].device, "nflasha2");
        assert_eq!(rows[0].size, 32);
        for invalid in ["", "0,1,2", "0,1,2,0x100000000"] {
            assert!(partitions(invalid).is_err());
        }
        assert_eq!(table_number("0x_FF_FF").unwrap(), 65535);
        assert_eq!(table_number("01_23").unwrap(), 0o123);
        for invalid in ["08", "12__34", "1_", "_1", "0X", "-1", "+12"] {
            assert!(table_number(invalid).is_err(), "accepted {invalid}");
        }
    }

    #[test]
    fn binary_partition_signatures() {
        assert_eq!(signature_text(b"TPZL"), "TPZL");
        assert_eq!(
            signature_text(&[0xe2, 0x82, b'A', 0xff]),
            "\u{fffd}\u{fffd}A\u{fffd}"
        );
        assert_eq!(signature_text(&[0xce, 0xb1, b'A', b'B']), "\u{03b1}AB");
    }

    #[test]
    fn oril_wrapper_and_dfe_locations() {
        let mut bytes = [0; 0x60];
        bytes[..4].copy_from_slice(&0xea00000a_u32.to_le_bytes());
        bytes[4..8].copy_from_slice(b"ORIL");
        for i in (12..48).step_by(4) {
            bytes[i..i + 4].copy_from_slice(&0x1044_u32.to_le_bytes());
        }
        bytes[0x44..0x48].copy_from_slice(&0xe92d5ff0_u32.to_le_bytes());
        bytes[0x48..0x4c].copy_from_slice(&0xfbffffff_u32.to_le_bytes());
        bytes[0x50..0x53].copy_from_slice(b"DFE");
        let report = camera(&bytes, b"DFE").unwrap();
        assert_eq!(report.inferred_base, 0x1000);
        assert_eq!(report.dfe_offsets.as_deref(), Some(&[0x50][..]));
        assert_eq!(report.vectors[0].thumb_call, Some(0x104e));
        assert!(camera(&bytes, b"unknown").unwrap().dfe_offsets.is_none());
        bytes[0x50..0x54].fill(b'x');
        assert_eq!(
            camera(&bytes, b"xxx").unwrap().dfe_offsets,
            Some(vec![0x50, 0x51])
        );
        bytes[16..20].copy_from_slice(&u32::MAX.to_le_bytes());
        assert!(camera(&bytes, b"DFE").is_err());
    }

    #[test]
    fn recovered_scenarios() -> Result<()> {
        let recovered = Path::new(env!("CARGO_MANIFEST_DIR")).join("recovered");
        if !recovered.try_exists()? {
            return Ok(());
        }
        let stock: Value = serde_json::from_str(include_str!("../tests/fixtures/stock321.json"))?;
        let harness = fs::read_to_string(recovered.join("scenario.elf.c"))?;
        let hash = stock["Harness"]["sha256"]
            .as_str()
            .context("missing harness hash")?;
        assert!(!hash.is_empty() && harness.contains(hash));
        let scenarios = stock["Scenarios"]
            .as_object()
            .context("missing scenarios")?;
        assert_eq!(scenarios.len(), 35);
        for (name, scenario) in scenarios {
            let code = fs::read_to_string(recovered.join(format!("{name}.c")))?;
            let entries: Vec<_> = ["scenario_run", "scenario_run_cxx"]
                .iter()
                .filter_map(|&key| scenario[key].as_array())
                .flatten()
                .collect();
            assert_eq!(entries.len(), 1, "{name}");
            let address = entries[0]["address"]
                .as_u64()
                .context("missing symbol address")?;
            let label = format!("// {:08x} scenario_run", 0x10000 + (address & !1));
            assert!(code.contains(&label), "{name}: missing {label}");
            assert!(
                code.contains(
                    scenario["sha256"]
                        .as_str()
                        .context("missing scenario hash")?
                ),
                "{name}"
            );
            assert!(!code.contains("Decompilation failed"), "{name}");
        }
        Ok(())
    }

    #[test]
    fn stock_firmware_tree() -> Result<()> {
        let Some(root) = std::env::var_os("A6000_OUT_DIR").filter(|path| !path.is_empty()) else {
            return Ok(());
        };
        let stock: Value = serde_json::from_str(include_str!("../tests/fixtures/stock321.json"))?;
        assert_eq!(to_value(inspect_tree(Path::new(&root))?)?, stock);
        Ok(())
    }
}
