use crate::tpzl::{decode_page, le_word, verify_partitions, PAGE_SIZE};
use anyhow::{ensure, Context, Result};
use serde::Serialize;
use sha2::{Digest, Sha256};
use std::{fs, path::Path};

#[derive(Debug, Default, Serialize)]
#[serde(rename_all = "PascalCase")]
pub struct WarmReport {
    pub records: usize,
    pub decoded_bytes: usize,
    pub unparsed_tail_bytes: usize,
    pub nonzero_tail_bytes: usize,
    pub max_tail: usize,
    #[serde(rename = "DecodedSHA256")]
    pub decoded_sha256: String,
}

/// Hash the decoded page streams in table order, independent of virtual addresses.
pub fn warm_boot(data: &[u8]) -> Result<WarmReport> {
    ensure!(
        data.len() >= 44 && data.starts_with(b"WBI1"),
        "invalid WBI1"
    );
    let records = le_word(&data[4..]) as usize;
    ensure!(
        records != 0 && records <= (data.len() - 44) / 32,
        "invalid WBI1 count"
    );
    let table = data.len() - records * 32;
    let packed_size = le_word(&data[24..]) as usize;
    ensure!(packed_size <= table - 44, "invalid WBI1 size");
    let mut pos = table - packed_size;
    let mut page = [0; PAGE_SIZE];
    let mut digest = Sha256::new();
    let mut report = WarmReport {
        records,
        ..WarmReport::default()
    };

    for (index, row) in data[table..].chunks_exact(32).enumerate() {
        let span = le_word(&row[4..]) as usize;
        let size = le_word(&row[16..]) as usize;
        let checksum = le_word(row)
            ^ le_word(&row[4..])
            ^ le_word(&row[16..])
            ^ le_word(&row[20..])
            ^ le_word(&row[24..]);
        ensure!(
            span != 0
                && span <= table - pos
                && size != 0
                && size.is_multiple_of(PAGE_SIZE)
                && checksum == le_word(&row[28..]),
            "invalid WBI1 record {index}"
        );
        let end = pos + span;
        for j in 0..size / PAGE_SIZE {
            let used = decode_page(&data[pos..end], &mut page)
                .with_context(|| format!("record {index} page {j}"))?;
            digest.update(page.as_slice());
            pos += used;
        }
        report.decoded_bytes = report
            .decoded_bytes
            .checked_add(size)
            .context("WBI1 totals differ")?;
        let tail = &data[pos..end];
        report.max_tail = report.max_tail.max(tail.len());
        report.unparsed_tail_bytes += tail.len();
        report.nonzero_tail_bytes += tail.iter().filter(|&&byte| byte != 0).count();
        pos = end;
    }
    ensure!(
        pos == table && report.decoded_bytes == le_word(&data[40..]) as usize,
        "WBI1 totals differ"
    );
    report.decoded_sha256 = format!("{:x}", digest.finalize());
    Ok(report)
}

pub fn verify_images(root: &Path) -> Result<WarmReport> {
    verify_partitions(root)?;
    let path = root.join("firmware.tar_unpacked/0700_part_image/dev/nflasha5");
    warm_boot(&fs::read(&path).with_context(|| path.display().to_string())?)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn fixture() -> Vec<u8> {
        let span = 4 + PAGE_SIZE + 3;
        let table = 44 + span;
        let mut data = vec![0; table + 32];
        data[..4].copy_from_slice(b"WBI1");
        data[44..48].copy_from_slice(&[15, 0, 0, 16]);
        data[table - 1] = 0x11;
        for (offset, value) in [
            (4, 1),
            (24, span as u32),
            (40, PAGE_SIZE as u32),
            (table + 4, span as u32),
            (table + 16, PAGE_SIZE as u32),
            (table + 28, (span ^ PAGE_SIZE) as u32),
        ] {
            data[offset..offset + 4].copy_from_slice(&value.to_le_bytes());
        }
        data
    }

    #[test]
    fn page_stream_order_tails_and_checksum() {
        let mut data = fixture();
        let report = warm_boot(&data).unwrap();
        assert_eq!(report.records, 1);
        assert_eq!(report.decoded_bytes, PAGE_SIZE);
        assert_eq!(
            report.decoded_sha256,
            format!("{:x}", Sha256::digest([0; PAGE_SIZE]))
        );
        assert_eq!(
            (
                report.unparsed_tail_bytes,
                report.nonzero_tail_bytes,
                report.max_tail
            ),
            (3, 1, 3)
        );
        for i in 0..data.len() {
            assert!(
                warm_boot(&data[..i]).is_err(),
                "accepted truncated input {i}"
            );
        }
        for i in [0, 4, 24, 40, 44, data.len() - 1] {
            data[i] ^= 0x80;
            assert!(warm_boot(&data).is_err(), "accepted damaged input at {i}");
            data[i] ^= 0x80;
        }
    }

    #[test]
    fn stock_verify_images() {
        let Some(root) = std::env::var_os("A6000_OUT_DIR").filter(|path| !path.is_empty()) else {
            return;
        };
        let report = verify_images(Path::new(&root)).unwrap();
        assert_eq!(report.records, 1164);
        assert_eq!(report.decoded_bytes, 0xa4fc000);
        assert_eq!(
            report.decoded_sha256,
            "756661f9479d4ad0e73a92e69f5f1467d4d3c2bd92373eb32a84af7c84de7eef"
        );
        assert_eq!(report.unparsed_tail_bytes, 1163138);
    }
}
