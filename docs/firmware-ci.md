# ILCE-6000 firmware tests on Linux

The Rust runner boots a prepared firmware image on the `sony-a6000` QEMU machine, presses camera buttons, and reads the firmware's LCD after each action. The reference scenario uses the English 3.21 firmware, the P-mode dial and the factory-default 24M image size. The runner uses safe Rust and forbids unsafe code in its crate. The CPU and camera devices use the existing native QEMU implementation. [Workflow](../.github/workflows/firmware.yml) · [Rust runner](../ci/firmware-test/src/main.rs)

## Run locally

On Linux or WSL, run the source tests from the repository root with stable Rust and Python 3.

```bash
manifest=ci/firmware-test/Cargo.toml
cargo test --locked
python3 tests/test_tpzl_encode.py
cargo test --locked --manifest-path "$manifest"
```

The boot test needs a firmware fixture supplied separately. To fetch one, set `ILCE6000_FIXTURE_URL` to its HTTPS URL and `ILCE6000_FIXTURE_SHA256` to its expected digest. The fetch script verifies the archive and extracts the five required files into a new directory. If you already have the extracted fixture, set `fixture` to that directory and run the preflight command directly.

```bash
fixture="$(mktemp -d)/fixture"
SOURCE_OVERRIDE="${ILCE6000_FIXTURE_URL:?Set the fixture HTTPS URL}" \
  DIGEST_OVERRIDE="${ILCE6000_FIXTURE_SHA256:?Set the fixture SHA-256}" \
  bash ci/fetch-fixture.sh "$fixture"
cargo run --locked --manifest-path "$manifest" -- --fixture "$fixture" --check-only
```

Install the Linux build dependencies listed in the emulator build script, then build the pinned camera emulator and run the test. [QEMU build script](../build/build-camera-qemu.sh)

```bash
bash build/build-camera-qemu.sh
results=$(mktemp -d)
cargo run --locked --manifest-path "$manifest" -- \
  --qemu "$PWD/.gocache/a6000-system/bin/qemu-system-arm" \
  --fixture "$fixture" --output "$results" --timeout 360
printf 'LCD captures and QEMU log are in %s\n' "$results"
```

The fast check validates NAND and handoff sizes, the kernel's target board, and the contents of the boot loader, including the ARM NAND modules. The camera test then waits for the second-stage Linux kernel to mount its ext2 root and for the shooting screen to appear. It presses MENU, opens Image Size, selects 12M, and checks that the menu reports the new value. It compares specific regions of the LCD so blinking icons elsewhere can vary. Guest writes go to a disposable snapshot.

The Actions job reports the boot and control timing in its run summary. Fixture downloads and a cold QEMU build take additional time.

## Configure GitHub Actions

1. Make a prepared fixture archive available to the hosted runner. The preparation and export commands below can produce an archive from a supplied firmware tree. The exporter prints its SHA-256.
2. In **Settings → Secrets and variables → Actions**, set the repository variable `ILCE6000_FIXTURE_SHA256` to that digest. Set `ILCE6000_FIXTURE_URL` to a CI-readable HTTPS URL, or set `ILCE6000_FIXTURE_ASSET_ID` to the numeric ID of an existing release asset in the same repository. Release assets inherit the repository's visibility. For a signed URL, store `ILCE6000_FIXTURE_URL` as a secret and run the workflow on the default branch by push or manual dispatch. Pull requests need a fixture accessible using the repository variables. A run missing its source or digest fails before building QEMU.
3. Run **Actions → ILCE-6000 firmware → Run workflow**. Code pushes and pull requests trigger it automatically. The inspector, encoder, and runner tests run before the camera job. The first run for a given emulator build installs the build dependencies and compiles QEMU. Later runs reuse that binary. Each camera job retrieves and verifies the selected firmware bundle, boots a fresh camera, and records the result. The run's `camera-results` artifact contains the QEMU log and available LCD captures, including the last frame if a test fails.

## Test a changed firmware build

Prepare the candidate from its **packed firmware partitions** and matching extracted boot files. Source edits alone do not change what the virtual camera boots. Use a separate preparation cache so the stock image stays available.

```bash
export A6K_BUILD_CACHE="$PWD/.gocache/a6000-candidate"
bash build/build-camera-qemu.sh
bash build/prepare-camera.sh /path/to/candidate/outDir
bash build/export-camera-fixture.sh "$A6K_BUILD_CACHE/candidate.tar.gz"
```

The exporter prints the bundle's SHA-256. Pass its URL or release asset ID as `fixture_source` and its digest as `fixture_sha256` when dispatching the workflow. To test a candidate in the same Actions run, have the firmware build job upload the single file `fixture.tar.gz` at the root of an artifact named `camera-candidate` and expose the archive's SHA-256 as a job output. Then call the reusable workflow.

```yaml
test-camera:
  needs: build-firmware
  uses: ./.github/workflows/firmware.yml
  permissions:
    contents: read
  with:
    fixture_source: artifact:camera-candidate
    fixture_sha256: ${{ needs.build-firmware.outputs.fixture_sha256 }}
```

This runs the exact firmware produced by `build-firmware`. A change to the tested screen layout, language, or default image size requires a corresponding update to the LCD expectations. [LCD checks](../ci/firmware-test/src/lcd.rs)
