#Requires -Version 5.1
$ErrorActionPreference = 'Stop'

Add-Type -Namespace Pippo -Name Cabinet -MemberDefinition @'
[DllImport("cabinet.dll", SetLastError = true)]
public static extern bool CreateCompressor(uint algorithm, System.IntPtr allocation, out System.IntPtr compressor);
[DllImport("cabinet.dll", SetLastError = true)]
public static extern bool Compress(System.IntPtr compressor, byte[] data, System.IntPtr size, byte[] packed, System.IntPtr capacity, out System.IntPtr used);
[DllImport("cabinet.dll")]
public static extern bool CloseCompressor(System.IntPtr compressor);
'@

$xpressHuffman = 4
$root = Split-Path $PSScriptRoot -Parent
$native = Join-Path $root 'platform\native'
$data = [IO.File]::ReadAllBytes((Join-Path $root 'assets\fonts\InterVariable.ttf'))
$packed = New-Object byte[] $data.Length
$used = [IntPtr]::Zero
$compressor = [IntPtr]::Zero
if (-not [Pippo.Cabinet]::CreateCompressor($xpressHuffman, [IntPtr]::Zero, [ref]$compressor)) { throw 'cannot create a compressor' }
try {
    if (-not [Pippo.Cabinet]::Compress($compressor, $data, $data.Length, $packed, $packed.Length, [ref]$used)) { throw 'cannot compress the font' }
} finally { [void][Pippo.Cabinet]::CloseCompressor($compressor) }

$stream = [IO.File]::Create((Join-Path $native 'font_blob.bin'))
try { $stream.Write($packed, 0, $used.ToInt64()) } finally { $stream.Dispose() }

$sha = [Security.Cryptography.SHA256]::Create()
$digest = ($sha.ComputeHash($data) | ForEach-Object { '0x{0:x2}' -f $_ }) -join ','
$sha.Dispose()
[IO.File]::WriteAllText((Join-Path $native 'font_blob.h'), "#define FONT_SIZE $($data.Length)`n#define FONT_SHA256 $digest`n")
