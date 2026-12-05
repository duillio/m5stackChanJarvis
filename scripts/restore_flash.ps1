param(
    [Parameter(Mandatory=$true)]
    [string]$Port,
    [Parameter(Mandatory=$true)]
    [string]$BackupFile,
    [int]$Baud = 460800
)

$ErrorActionPreference = "Stop"
if (!(Test-Path $BackupFile)) { Write-Error "Backup file not found: $BackupFile"; exit 1 }

Write-Host "=== m5stackChanJarvis Flash Restore ===" -ForegroundColor Yellow
Write-Host "WARNING: This will overwrite the entire 16 MB flash on $Port!" -ForegroundColor Red
$confirm = Read-Host "Type RESTORE to continue"
if ($confirm -ne "RESTORE") { Write-Host "Cancelled."; exit 0 }

python -m esptool --chip esp32s3 -p $Port -b $Baud --before default-reset --after hard-reset write-flash --flash-mode dio --flash-size 16MB --flash-freq 80m 0x0 $BackupFile
