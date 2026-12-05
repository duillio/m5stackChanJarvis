#!/usr/bin/env bash
set -euo pipefail

PORT="${1:-/dev/ttyACM0}"
BAUD="${2:-460800}"
OUT_DIR="${3:-./backups}"
mkdir -p "$OUT_DIR"

TIMESTAMP=$(date +"%Y%m%d_%H%M%S")
OUT_FILE="${OUT_DIR}/stackchan_backup_${TIMESTAMP}.bin"

echo "=== m5stackChanJarvis Flash Backup (16 MB) ==="
echo "Port: $PORT | Baud: $BAUD | Output: $OUT_FILE"
echo "WARNING: Keep this backup local and private (contains Wi-Fi/NVS data)."

python3 -m esptool --chip esp32s3 -p "$PORT" -b "$BAUD" read-flash 0x0 0x1000000 "$OUT_FILE"
sha256sum "$OUT_FILE"
echo "Backup complete: $OUT_FILE"
