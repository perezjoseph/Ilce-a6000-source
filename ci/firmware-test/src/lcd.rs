use anyhow::{ensure, Result};

const WIDTH: usize = 640;
const HEIGHT: usize = 480;
const HEADER: &[u8] = b"P6\n640 480\n255\n";
pub const PPM_BYTES: usize = HEADER.len() + WIDTH * HEIGHT * 3;

pub fn pixels(ppm: &[u8]) -> Result<&[u8]> {
    ensure!(
        ppm.len() == PPM_BYTES && ppm.starts_with(HEADER),
        "expected a complete 640 x 480 RGB LCD frame"
    );
    Ok(&ppm[HEADER.len()..])
}

#[derive(Clone, Copy, Debug)]
pub enum Screen {
    Shooting,
    Menu24M,
    ImageSize,
    Highlight12M,
    Menu12M,
}

// Fingerprint just the bright glyphs within the recorded 3.21 English LCD
// captions. The surrounding live display (metering, card icon, clock) can vary.
fn glyphs(rgb: &[u8], left: usize, top: usize, right: usize, bottom: usize) -> u32 {
    let mut signature = 0x811c9dc5u32;
    for y in top..bottom {
        for x in left..right {
            let start = (y * WIDTH + x) * 3;
            let bright = rgb[start..start + 3].iter().all(|&color| color > 160);
            signature = (signature ^ u32::from(bright)).wrapping_mul(16_777_619);
        }
    }
    signature
}

impl Screen {
    pub fn matches(self, rgb: &[u8]) -> bool {
        if rgb.len() != WIDTH * HEIGHT * 3 {
            return false;
        }
        match self {
            Screen::Shooting => {
                // The P indicator appears early. Wait for the camera to load its
                // 3:2 24M Fine settings before interacting with the menu.
                glyphs(rgb, 6, 11, 42, 62) == 0x83926709
                    && glyphs(rgb, 200, 3, 332, 32) == 0xae2d0b8b
            }
            Screen::Menu24M | Screen::Menu12M => {
                let expected_value = match self {
                    Screen::Menu24M => 0xbabe5315, // L: 24M
                    _ => 0xddf690be,               // M: 12M
                };
                glyphs(rgb, 20, 128, 235, 167) == 0xd5042151 // Image Size
                    && glyphs(rgb, 495, 129, 618, 169) == expected_value
                    && orange_selection(rgb, 145)
            }
            Screen::ImageSize => {
                glyphs(rgb, 78, 31, 278, 72) == 0x8e7cb609 // dialog title
                    && glyphs(rgb, 209, 97, 350, 140) == 0x796aa94a // L: 24M
                    && orange_selection(rgb, 113)
            }
            Screen::Highlight12M => {
                // A single Down should move the orange selection from L to M.
                // Sample the row background to the right of the label.
                glyphs(rgb, 78, 31, 278, 72) == 0x8e7cb609
                    && !orange_selection(rgb, 113)
                    && orange_selection(rgb, 167)
            }
        }
    }
}

fn orange_selection(rgb: &[u8], y: usize) -> bool {
    let i = (y * WIDTH + 465) * 3;
    rgb[i] > 95 && rgb[i + 1] > 20 && rgb[i + 2] < 70
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn blank_random_and_truncated_frames_fail() {
        let mut frame = HEADER.to_vec();
        frame.resize(PPM_BYTES, 0);
        let rgb = pixels(&frame).unwrap();
        for screen in [
            Screen::Shooting,
            Screen::Menu24M,
            Screen::ImageSize,
            Screen::Highlight12M,
            Screen::Menu12M,
        ] {
            assert!(!screen.matches(rgb));
        }
        for (i, byte) in frame[HEADER.len()..].iter_mut().enumerate() {
            *byte = (i * 19 % 251) as u8;
        }
        assert!(!Screen::Menu12M.matches(pixels(&frame).unwrap()));
        assert!(pixels(&frame[..frame.len() - 1]).is_err());
        frame[1] = b'3';
        assert!(pixels(&frame).is_err());
    }
}
