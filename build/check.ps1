param([string]$Root = $env:A6000_OUT_DIR)

$ErrorActionPreference = 'Stop'
$previousRoot = $env:A6000_OUT_DIR
Push-Location -LiteralPath (Join-Path $PSScriptRoot '..')
try {
    if ($Root) {
        $env:A6000_OUT_DIR = (Resolve-Path -LiteralPath $Root).Path
    }
    cargo test --locked
    if ($LASTEXITCODE) { throw "Cargo tests failed ($LASTEXITCODE)" }
    cargo clippy --locked --all-targets -- -D warnings
    if ($LASTEXITCODE) { throw "Clippy failed ($LASTEXITCODE)" }
    python tests/test_tpzl_encode.py
    if ($LASTEXITCODE) { throw "TPZL encoder tests failed ($LASTEXITCODE)" }
} finally {
    $env:A6000_OUT_DIR = $previousRoot
    Pop-Location
}
