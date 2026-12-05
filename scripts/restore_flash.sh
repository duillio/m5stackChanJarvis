#!/usr/bin/env bash
set -euo pipefail

PORT="${1:-/dev/ttyACM0}"
BACKUP_FILE="${2:?Usage: $0 <port> <backup.bin> [baud]}"
BAUD="${3:-460800}"

if [ ! -f "$BACKUP_FILE" ]; then
  echo "Backup file not found: $BACKUP_FILE" >&2
  exit 1
fi

echo "=== m5stackChanJarvis Flash Restore ==="
echo "WARNING: This will overwrite the entire 16 MB flash on $PORT!"
read -r -p "Type RESTORE to continue: " CONFIRM
if [ "$CONFIRM" != "RESTORE" ]; then
  echo "Cancelled."
  exit 0
fi

python3 -m esptool --chip esp32s3 -p "$PORT" -b "$BAUD" \
  --before default-reset --after hard-reset write-flash \
  --flash-mode dio --flash-size 16MB --flash-freq 80m \
  0x0 "$BACKUP_FILE"
