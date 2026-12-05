param(
    [Parameter(Mandatory=$true)]
    [string]$Port,
    [int]$Baud = 460800,
    [string]$OutDir = ".\backups"
)

$ErrorActionPreference = "Stop"
if (!(Test-Path $OutDir)) { New-Item -ItemType Directory -Path $OutDir | Out-Null }
$timestamp = Get-Date -Format "yyyyMMdd_HHmmss"
$outFile = Join-Path $OutDir "stackchan_backup_$timestamp.bin"

Write-Host "=== m5stackChanJarvis Flash Backup (16 MB) ===" -ForegroundColor Cyan
Write-Host "Port: $Port | Baud: $Baud | Output: $outFile"
Write-Host "WARNING: Keep this backup local and private (contains Wi-Fi/NVS data)." -ForegroundColor Yellow

python -m esptool --chip esp32s3 -p $Port -b $Baud read-flash 0x0 0x1000000 $outFile

if ($LASTEXITCODE -eq 0) {
    $hash = (Get-FileHash $outFile -Algorithm SHA256).Hash
    Write-Host "Backup complete! SHA-256: $hash" -ForegroundColor Green
} else {
    Write-Error "Backup failed with exit code $LASTEXITCODE"
}
