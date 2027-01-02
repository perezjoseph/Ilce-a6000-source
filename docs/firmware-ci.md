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

The preparation and export commands below produce a fixture tarball and print its SHA-256. Set the repository variable `ILCE6000_FIXTURE_SHA256` to that digest under **Settings → Secrets and variables → Actions**. Choose a source for the default fixture.

- For an encrypted release asset, set `ILCE6000_ENCRYPTED_FIXTURE_ASSET_ID` to its numeric asset ID and store its passphrase in the Actions secret `ILCE6000_FIXTURE_KEY`. The runner decrypts the asset into temporary storage and checks the SHA-256 of the original tarball. Code pushes, same-repository pull requests and manual runs can boot this fixture. For fork pull requests and Dependabot events, the workflow runs the source tests and records why it skipped the camera job.
- For a CI-readable tarball, set the variable `ILCE6000_FIXTURE_URL` to its HTTPS URL or `ILCE6000_FIXTURE_ASSET_ID` to its numeric release asset ID in this repository. To keep a signed URL private, store `ILCE6000_FIXTURE_URL` as a secret for pushes or manual runs on the default branch. The encrypted asset takes precedence when both are configured.

To create an encrypted asset or rotate the fixture key, run these commands from the repository checkout in Bash. Use a new output filename if a previous encrypted file exists.

```bash
fixture=/path/to/stock-3.21.tar.gz
encrypted="$fixture.gpg"
passphrase=$(openssl rand -hex 32)
printf '%s\n' "$passphrase" | gpg --batch --pinentry-mode loopback --passphrase-fd 0 \
  --symmetric --cipher-algo AES256 --compress-algo none --output "$encrypted" "$fixture"
printf '%s' "$passphrase" | gh secret set ILCE6000_FIXTURE_KEY
unset passphrase
sha256sum "$fixture"
```

Upload the `.gpg` file as a new release asset in this repository. On a public release, anyone can download the encrypted bytes. Update the asset ID and original tarball digest together with the key, then start **Actions → ILCE-6000 firmware → Run workflow**. An incomplete default configuration fails before QEMU builds. An explicit candidate source and digest run independently of the default.

The first run for a given emulator build installs the build dependencies and compiles QEMU. Later runs reuse that binary. Each camera job boots a fresh fixture and records the result. The `camera-results` artifact contains the QEMU log and available LCD captures, including the last frame if a test fails.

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
