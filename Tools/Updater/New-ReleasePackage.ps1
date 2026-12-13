param(
    [Parameter(Mandatory = $true)]
    [string]$PackageDirectory,

    [string]$OutputDirectory = (Join-Path $PSScriptRoot 'ReleaseOutput')
)

$ErrorActionPreference = 'Stop'

$PackagePath = (Resolve-Path -LiteralPath $PackageDirectory).Path
$ExecutablePath = Join-Path $PackagePath 'DoodleJumpDeluxe.exe'
$EnginePath = Join-Path $PackagePath 'Engine'

if (-not (Test-Path -LiteralPath $ExecutablePath -PathType Leaf)) {
    throw "DoodleJumpDeluxe.exe was not found at the root of PackageDirectory: $PackagePath"
}
if (-not (Test-Path -LiteralPath $EnginePath -PathType Container)) {
    throw "The Unreal Engine 'Engine' folder was not found next to the executable: $PackagePath"
}

New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
$OutputPath = (Resolve-Path -LiteralPath $OutputDirectory).Path

$ZipName = 'DoodleJumpDeluxe-Windows.zip'
$ZipPath = Join-Path $OutputPath $ZipName
$HashPath = "$ZipPath.sha256"

if (Test-Path -LiteralPath $ZipPath) { Remove-Item -LiteralPath $ZipPath -Force }
if (Test-Path -LiteralPath $HashPath) { Remove-Item -LiteralPath $HashPath -Force }

Write-Host "Creating $ZipPath ..."
Compress-Archive -Path (Join-Path $PackagePath '*') -DestinationPath $ZipPath -CompressionLevel Optimal

$Hash = (Get-FileHash -LiteralPath $ZipPath -Algorithm SHA256).Hash.ToLowerInvariant()
Set-Content -LiteralPath $HashPath -Value "$Hash  $ZipName" -Encoding ASCII

Write-Host ''
Write-Host 'Release package is ready:' -ForegroundColor Green
Write-Host $ZipPath
Write-Host $HashPath
Write-Host ''
Write-Host 'Upload BOTH files to the same published GitHub Release.'
