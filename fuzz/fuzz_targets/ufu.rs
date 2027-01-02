#![no_main]

use a6000_inspect::updater::inspect;
use libfuzzer_sys::fuzz_target;
use std::io::Cursor;

fuzz_target!(|data: &[u8]| {
    if data.len() > 64 * 1024 || data.starts_with(b"MZ") {
        return;
    }
    let Ok(report) = inspect(&mut Cursor::new(data), data.len() as u64) else {
        return;
    };
    let ufu = report.ufu;
    assert_eq!(report.format, "ufu");
    assert_eq!(report.sha256, report.ufu_sha256);
    assert_eq!(ufu.offset, 0);
    assert_eq!(ufu.length, data.len() as u64);
    assert_eq!(ufu.chunks.first().unwrap().tag, "DATV");
    assert_eq!(ufu.chunks.last().unwrap().tag, "DEND");

    let mut pos = 8;
    let mut payloads = 0;
    for chunk in ufu.chunks {
        assert_eq!(chunk.header_offset, pos);
        assert_eq!(chunk.data_offset, pos + 8);
        if chunk.tag == "FDAT" {
            assert_ne!(chunk.length, 0);
            payloads += 1;
        }
        pos = chunk.data_offset + u64::from(chunk.length);
        assert!(pos <= ufu.length);
    }
    assert_eq!(pos, ufu.length);
    assert_eq!(payloads, 1);
});
