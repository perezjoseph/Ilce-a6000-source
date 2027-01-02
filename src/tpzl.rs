use anyhow::{bail, ensure, Context, Result};
use std::fs::{self, File};
use std::io::{BufReader, Read};
use std::path::Path;

pub(crate) const PAGE_SIZE: usize = 4096;
const PAGES_PER_EXTENT: usize = 16;

/// Decode one independently terminated page and return its encoded byte length.
pub fn decode_page(input: &[u8], output: &mut [u8]) -> Result<usize> {
    let (&tag, _) = input.split_first().context("unexpected EOF")?;
    if tag == 0x0f && input.len() >= 4 {
        let count = usize::from(u16::from_le_bytes([input[2], input[3]]));
        if count == output.len() && input.len() - 4 >= count {
            output.copy_from_slice(&input[4..4 + count]);
            return Ok(4 + count);
        }
    }
    ensure!(tag == 0xf0, "page tag {tag:#x}");
    let mut pos = 1;
    let mut written = 0;
    while let Some(&flags) = input.get(pos) {
        pos += 1;
        for bit in 0..8 {
            let &first = input.get(pos).context("unexpected EOF")?;
            pos += 1;
            if flags & (1 << bit) == 0 {
                *output.get_mut(written).context("literal overflow")? = first;
                written += 1;
                continue;
            }
            let &second = input.get(pos).context("unexpected EOF")?;
            pos += 1;
            let token = usize::from(u16::from_be_bytes([first, second]));
            if token == 0 && written == output.len() {
                return Ok(pos);
            }
            let distance = token & 0xfff;
            let count = match token >> 12 {
                14 => 32,
                15 => 64,
                n => n + 3,
            };
            ensure!(
                distance != 0 && distance <= written && count <= output.len() - written,
                "token {token:#x} at {written}"
            );
            if distance == 1 {
                let byte = output[written - 1];
                output[written..written + count].fill(byte);
                written += count;
            } else {
                // Overlapping references repeat the bytes they just decoded.
                let end = written + count;
                while written < end {
                    let length = distance.min(end - written);
                    let source = written - distance;
                    output.copy_within(source..source + length, written);
                    written += length;
                }
            }
        }
    }
    bail!("unexpected EOF")
}

pub(crate) fn le_word(bytes: &[u8]) -> u32 {
    u32::from_le_bytes([bytes[0], bytes[1], bytes[2], bytes[3]])
}

pub fn verify_tpzl<R: Read>(data: &[u8], mut raw: R) -> Result<()> {
    ensure!(data.len() >= 32 && data.starts_with(b"TPZL"), "bad header");
    let table_size = le_word(&data[12..]) as usize;
    let count = table_size / 8;
    ensure!(
        le_word(&data[4..]) == PAGES_PER_EXTENT as u32
            && le_word(&data[8..]) == 24
            && count != 0
            && table_size.is_multiple_of(8)
            && table_size <= data.len() - 24,
        "bad extent count"
    );
    let mut end = le_word(&data[24..]) as usize;
    ensure!(end >= 24 + table_size, "extent overlaps header");
    let mut page = [0; PAGE_SIZE];
    let mut reference = [0; PAGE_SIZE];
    for (index, extent) in data[24..24 + table_size].chunks_exact(8).enumerate() {
        let start = le_word(extent) as usize;
        let size = le_word(&extent[4..]) as usize;
        let limit = start
            .checked_add(size)
            .with_context(|| format!("bad extent {index}"))?;
        // The final extent may include up to one sector's padding omitted from the file.
        ensure!(
            start == end && limit.saturating_sub(data.len()) <= 511,
            "bad extent {index}"
        );
        end = limit;
        let mut pos = start;
        let bound = end.min(data.len());
        for j in 0..PAGES_PER_EXTENT {
            ensure!(pos < bound, "unexpected EOF");
            let used = decode_page(&data[pos..bound], &mut page)
                .with_context(|| format!("extent {index} page {j} offset {pos:#x}"))?;
            raw.read_exact(&mut reference)?;
            ensure!(page == reference, "extent {index} page {j} differs");
            pos += used;
        }
    }
    ensure!(end >= data.len(), "trailing data");
    ensure!(
        raw.read(&mut reference[..1])? == 0,
        "reference length mismatch"
    );
    Ok(())
}

pub(crate) fn verify_partitions(root: &Path) -> Result<()> {
    let dir = root.join("firmware.tar_unpacked/0700_part_image/dev");
    for id in [3, 7, 15, 16] {
        let name = format!("nflasha{id}");
        let image_path = dir.join(&name);
        let raw_path = dir.join(format!("{name}_unpacked"));
        let image = fs::read(&image_path).with_context(|| image_path.display().to_string())?;
        let raw = File::open(&raw_path).with_context(|| raw_path.display().to_string())?;
        verify_tpzl(&image, BufReader::with_capacity(65536, raw)).context(name)?;
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn literal_and_repeated_pages() {
        let mut output = [0; 4];
        for encoded in [
            &[0xf0, 6, b'A', 0, 1, 0, 0][..],
            &[15, 0, 4, 0, b'A', b'A', b'A', b'A'],
        ] {
            assert_eq!(decode_page(encoded, &mut output).unwrap(), encoded.len());
            assert_eq!(&output, b"AAAA");
            for j in 0..encoded.len() {
                assert!(decode_page(&encoded[..j], &mut output).is_err());
            }
        }
        for encoded in [
            &[0xf0, 1, 0, 1][..],
            &[0xf0, 1, 0, 0],
            &[0xf0, 2, 1, 240, 1],
        ] {
            assert!(decode_page(encoded, &mut output).is_err());
        }
    }

    #[test]
    fn verifies_all_pages_and_reference_length() {
        let mut data = vec![0; 32];
        data[..4].copy_from_slice(b"TPZL");
        let length = (PAGE_SIZE + 4) * PAGES_PER_EXTENT;
        for (offset, value) in [(4, 16), (8, 24), (12, 8), (24, 32), (28, length as u32)] {
            data[offset..offset + 4].copy_from_slice(&value.to_le_bytes());
        }
        let mut reference = Vec::new();
        for i in 0..PAGES_PER_EXTENT as u8 {
            data.extend_from_slice(&[15, 0, 0, 16]);
            data.extend_from_slice(&[i; PAGE_SIZE]);
            reference.extend_from_slice(&[i; PAGE_SIZE]);
        }
        verify_tpzl(&data, reference.as_slice()).unwrap();
        reference[PAGE_SIZE] ^= 1;
        assert!(verify_tpzl(&data, reference.as_slice()).is_err());
        reference[PAGE_SIZE] ^= 1;
        reference.push(0);
        assert!(verify_tpzl(&data, reference.as_slice()).is_err());
        assert!(verify_tpzl(&data, &reference[..reference.len() - 2]).is_err());
    }
}
