#![no_main]

use a6000_inspect::warmboot::warm_boot;
use libfuzzer_sys::fuzz_target;

fuzz_target!(|data: &[u8]| {
    if data.len() > 64 * 1024 {
        return;
    }
    let Ok(report) = warm_boot(data) else {
        return;
    };
    assert_eq!(&data[..4], b"WBI1");
    assert!(report.records > 0 && report.records <= (data.len() - 44) / 32);
    assert_eq!(report.decoded_bytes % 4096, 0);
    assert_eq!(
        report.decoded_bytes,
        u32::from_le_bytes(data[40..44].try_into().unwrap()) as usize
    );
    let packed_bytes = u32::from_le_bytes(data[24..28].try_into().unwrap()) as usize;
    assert!(report.nonzero_tail_bytes <= report.unparsed_tail_bytes);
    assert!(report.max_tail <= report.unparsed_tail_bytes);
    assert!(report.unparsed_tail_bytes <= packed_bytes);
});
