#!/usr/bin/env bash
# Fetch a boot fixture into a new directory. URLs may be pre-signed, so keep
# the locator out of logs and attach the repository token only to its own API.
set +x
set -euo pipefail
export -n FIXTURE_PASSPHRASE

if [[ $# != 1 || -e $1 ]]; then
    echo "Usage: bash ci/fetch-fixture.sh NEW_DIRECTORY" >&2
    exit 2
fi
source_id=${SOURCE_OVERRIDE:-}
digest=${DIGEST_OVERRIDE:-}
encrypted_asset=''
if [[ -n $source_id || -n $digest ]]; then
    if [[ -z $source_id || -z $digest ]]; then
        echo "A candidate needs both fixture_source and fixture_sha256." >&2
        exit 1
    fi
else
    encrypted_asset=${DEFAULT_ENCRYPTED_ASSET_ID:-}
    if [[ -n $encrypted_asset ]]; then
        [[ $encrypted_asset =~ ^[0-9]+$ ]] || { echo "The encrypted fixture release asset ID must be numeric." >&2; exit 1; }
        [[ -n ${FIXTURE_PASSPHRASE:-} ]] || { echo "The encrypted fixture needs its passphrase secret on a trusted run." >&2; exit 1; }
        source_id=$encrypted_asset
    else
        source_id=${PRIVATE_FIXTURE_URL:-${DEFAULT_ASSET_ID:-${DEFAULT_FIXTURE_URL:-}}}
    fi
    digest=${DEFAULT_FIXTURE_SHA256:-}
fi
if [[ -z $source_id || ! $digest =~ ^[[:xdigit:]]{64}$ ]]; then
    echo "Configure ILCE6000_FIXTURE_SHA256 and a CI-readable fixture URL, release asset ID, or encrypted release asset ID." >&2
    exit 1
fi

destination=$1
parent=$(dirname -- "$destination")
mkdir -p -- "$parent"
work=$(mktemp -d -- "$parent/.fixture-XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
options=(--fail --silent --show-error --location --retry 3 --connect-timeout 15
         --max-time 300 --max-filesize 1073741824 --proto '=https' --proto-redir '=https')
archive="$work/archive.tar.gz"
if [[ -n ${SOURCE_OVERRIDE:-} && $source_id == artifact:* ]]; then
    archive="${RUNNER_TEMP:?}/candidate-artifact/fixture.tar.gz"
    [[ -f $archive && ! -L $archive ]] || { echo "Candidate artifact must contain fixture.tar.gz." >&2; exit 1; }
else
    if [[ $source_id =~ ^[0-9]+$ ]]; then
        source_id="${GITHUB_API_URL:?}/repos/${GITHUB_REPOSITORY:?}/releases/assets/$source_id"
        options+=(--header "Authorization: Bearer ${GH_TOKEN:?}" --header 'Accept: application/octet-stream')
    elif [[ $source_id != https://* ]]; then
        echo "Use an HTTPS URL or a numeric release asset ID in this repository." >&2
        exit 1
    fi
    download=$archive
    if [[ -n $encrypted_asset ]]; then
        download="$work/archive.gpg"
    fi
    curl "${options[@]}" --output "$download" -- "$source_id"
    if [[ -n $encrypted_asset ]]; then
        mkdir -m 700 -- "$work/gnupg"
        printf '%s\n' "$FIXTURE_PASSPHRASE" | gpg --homedir "$work/gnupg" --no-options --batch \
            --pinentry-mode loopback --passphrase-fd 0 --no-symkey-cache --max-output 1073741824 \
            --output "$archive" --decrypt -- "$download" || {
            echo "Could not decrypt and verify the encrypted firmware fixture." >&2
            exit 1
        }
        unset FIXTURE_PASSPHRASE
    fi
fi
printf '%s  %s\n' "$digest" "$archive" | sha256sum --check --status || {
    echo "Downloaded fixture SHA-256 differs from the expected digest." >&2
    exit 1
}

mkdir "$work/contents"
python3 -I - "$archive" "$work/contents" <<'PY'
from pathlib import Path
import shutil
import sys
import tarfile

required = {"vmlinux.bin", "loader.cpio", "synth.nand", "handoff_80021000.bin", "submicro_frames.bin"}
output = Path(sys.argv[2])
size = 0
with tarfile.open(sys.argv[1], "r|gz") as archive:
    for entry in archive:
        name = entry.name.removeprefix("./")
        if name not in required or not entry.isreg() or entry.size <= 0:
            sys.exit("Fixture contains an unexpected, duplicate, or empty member.")
        required.remove(name)
        size += entry.size
        if size > 1024**3:
            sys.exit("Expanded fixture exceeds 1 GiB.")
        with archive.extractfile(entry) as source, (output / name).open("xb") as dest:
            shutil.copyfileobj(source, dest, length=1024**2)
if required:
    sys.exit("Missing firmware inputs: " + ", ".join(sorted(required)))
PY
mv -T -- "$work/contents" "$destination"
printf 'Verified firmware fixture SHA-256 %s\n' "${digest,,}"
if [[ -n ${GITHUB_STEP_SUMMARY:-} ]]; then
    printf 'Firmware fixture SHA-256 `%s`\n\n' "${digest,,}" >> "$GITHUB_STEP_SUMMARY"
fi
