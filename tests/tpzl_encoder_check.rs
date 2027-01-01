use a6000_inspect::tpzl::{decode_page, verify_tpzl};
use anyhow::{bail, ensure, Context, Result};
use base64::{engine::general_purpose::STANDARD, Engine};
use serde::Deserialize;
use std::{env, io};

#[derive(Deserialize)]
#[serde(rename_all = "PascalCase")]
struct Fixture {
    name: String,
    kind: String,
    encoded: String,
    decoded: String,
}

impl Fixture {
    fn verify(&self) -> Result<()> {
        let encoded = STANDARD.decode(&self.encoded)?;
        let expected = STANDARD.decode(&self.decoded)?;
        match self.kind.as_str() {
            "page" => {
                let mut decoded = vec![0; expected.len()];
                let consumed = decode_page(&encoded, &mut decoded)?;
                ensure!(consumed == encoded.len(), "unused page bytes");
                ensure!(decoded == expected, "decoded bytes differ");
                Ok(())
            }
            "container" => verify_tpzl(&encoded, expected.as_slice()),
            kind => bail!("unknown fixture kind {kind}"),
        }
    }
}

fn main() -> Result<()> {
    // Cargo also invokes this test binary directly, without the Python fixtures.
    if env::args().any(|arg| arg == "--verify-stdin") {
        let fixtures: Vec<Fixture> = serde_json::from_reader(io::stdin().lock())?;
        for fixture in fixtures {
            fixture.verify().with_context(|| fixture.name)?;
        }
    }
    Ok(())
}
