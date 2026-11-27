# build.ps1 — zero-dependency build for the raycast engine (g++ required).
param(
    [switch]$TestOnly
)

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$src  = Join-Path $root "src"
$out  = Join-Path $root "build"
New-Item -ItemType Directory -Force -Path $out | Out-Null

$flags = @("-std=c++17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-I$src")

Write-Host "==> building engine"
& g++ @flags (Join-Path $src "main.cpp") -o (Join-Path $out "raycast.exe")
if ($LASTEXITCODE -ne 0) { throw "engine build failed" }

if (-not $TestOnly) {
    Write-Host "==> building tests"
    & g++ @flags (Join-Path $root "tests\golden.cpp") -o (Join-Path $out "golden.exe")
    if ($LASTEXITCODE -ne 0) { throw "test build failed" }

    Write-Host "==> running golden tests"
    & (Join-Path $out "golden.exe")
    if ($LASTEXITCODE -ne 0) { throw "golden tests failed" }
}

Write-Host "==> ok"
