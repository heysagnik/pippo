#Requires -Version 5.1
# Builds tinyasr into vendor\ and fetches the models. Needs git, curl, and the
# Rust MSVC toolchain (rustup toolchain install stable-x86_64-pc-windows-msvc).
param([switch]$SkipBuild)

$ErrorActionPreference = 'Stop'

$commit = 'c2e03f26442ab2e4b9e14c3919a85eede2f86d84'
$modelBase = 'https://huggingface.co/TelegramMessenger/TinyASR/resolve/0b8ad96c026b90e3d47e20fa2b3d7b0c87a68239/models'
$models = @(
    @{ Name = 'en-es-it-pt.tzf'
       Packed = '7f2dcfcf16abd076769291aff538afa48ae08697c1ec69b90c7b9896f28b2e20'
       Plain = '93d31b5893148bc52012611ad0075fd84d1b51eee5b32bac8fca39fa1c8afdf3' }
    @{ Name = 'silero_vad.onnx'
       Packed = '4f4fd094f7d05a852d037c5c190c91fd2c0b87047f4f788da63ad7322e7fbc13'
       Plain = 'f6f4407b41e05e277e7f5cfd9b9ae957b1dfe763c6076a934734c0b448e09b31' }
    @{ Name = 'hi-mr-ur.tzf'
       Packed = 'e3e961db0dfb0fc7508b70015280a1e7aae97d5a458840ca08b7d475e59a94ed'
       Plain = '8b936c34c4aa1857425c016e5e304db87419129d3509835fd539ade5ddd4a133' }
    @{ Name = 'tinylid.bin'
       Packed = '40237963d6012b31ac8a62a3efe887f0a1a1a07ed6dd99bf0b3e48b739029876'
       Plain = 'fd4535843d26625a3267b5ca269e145007c62188da718672930bb409653e64bc' }
    @{ Name = 'tinypar.tpar'
       Packed = 'cc84c450dd4e4fd84932e09f1e4154cced22ce2026a2e949d26ceeca072a4d50'
       Plain = '0a1d94dd4580a67ba3a38946ff66681e2640bf02e411604410a12b6103896ac9' }
)

function Test-Hash($path, $hash) {
    (Test-Path $path) -and (Get-FileHash $path -Algorithm SHA256).Hash -eq $hash
}

function Invoke-Native {
    $command, $rest = $args
    & $command @rest
    if ($LASTEXITCODE -ne 0) { throw "$command failed ($LASTEXITCODE)" }
}

& (Join-Path $PSScriptRoot 'pack-font.ps1')

if (-not $SkipBuild) {
    $source = Join-Path $env:LOCALAPPDATA "pippo\build\tinyasr-$($commit.Substring(0, 12))"
    if (-not (Test-Path "$source\Cargo.toml")) {
        Invoke-Native git init -q $source
        # The repository is large; only the crate's own files are needed.
        Invoke-Native git -C $source sparse-checkout set --no-cone /Cargo.toml /README.md /src/ /include/
        Invoke-Native git -C $source fetch -q --depth 1 --filter=blob:none https://github.com/dkaraush/tinyasr $commit
        Invoke-Native git -C $source checkout -q FETCH_HEAD
    }
    # Models load about four times faster than upstream, so pippo can drop them when idle.
    Invoke-Native git -C $source checkout -q HEAD -- src
    Invoke-Native git -C $source apply --ignore-whitespace (Join-Path $PSScriptRoot 'tinyasr.patch')
    # Upstream keeps only 32 vocabulary phrases, too few for a personal word list.
    $context = "$source\src\context.rs"
    $code = [IO.File]::ReadAllText($context)
    $patched = $code.Replace('const MAX_PHRASES: usize = 32;', 'const MAX_PHRASES: usize = 256;')
    if ($patched -notmatch 'MAX_PHRASES: usize = 256;') { throw 'cannot raise the vocabulary limit' }
    [IO.File]::WriteAllText($context, $patched)
    Invoke-Native cargo +stable-x86_64-pc-windows-msvc build --release --features c-api `
        --manifest-path "$source\Cargo.toml" --target-dir "$source\target"
    $vendor = Join-Path $PSScriptRoot '..\vendor'
    New-Item -ItemType Directory -Force $vendor | Out-Null
    Copy-Item "$source\target\release\tinyasr.lib" $vendor -Force
}

$folder = Join-Path $env:LOCALAPPDATA 'pippo\models'
New-Item -ItemType Directory -Force $folder | Out-Null
foreach ($model in $models) {
    $path = Join-Path $folder $model.Name
    if (Test-Hash $path $model.Plain) { continue }
    $packed = "$path.gz"
    Invoke-Native curl.exe -fL --retry 3 -o $packed "$modelBase/$($model.Name).gz"
    if (-not (Test-Hash $packed $model.Packed)) { Remove-Item $packed; throw "bad download: $($model.Name)" }
    $source = [IO.File]::OpenRead($packed)
    $target = [IO.File]::Create("$path.partial")
    $gzip = New-Object IO.Compression.GZipStream($source, [IO.Compression.CompressionMode]::Decompress)
    try { $gzip.CopyTo($target) } finally { $gzip.Dispose(); $target.Dispose(); $source.Dispose() }
    Remove-Item $packed
    if (-not (Test-Hash "$path.partial" $model.Plain)) { throw "bad contents: $($model.Name)" }
    Move-Item "$path.partial" $path -Force
}
Write-Host 'Done. Build with: blood build pippo.main -o pippo.exe'
