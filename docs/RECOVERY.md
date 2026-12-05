# Backup e Recuperação da Firmware Original

> **Importante**: Nunca publique arquivos de backup da flash em repositórios públicos — eles contêm credenciais Wi-Fi, tokens e dados de calibração do seu dispositivo (partição NVS em `0x9000`).

## 1. Layout de Partições Validado (16 MB Flash)

| Partição | Tipo | Offset | Tamanho | Observação |
|---|---|---|---|---|
| Bootloader | — | `0x000000` | ~24 KB | ESP32-S3 2nd stage bootloader |
| Partition Table | — | `0x008000` | 3 KB | Tabela customizada |
| `nvs` | data/nvs | `0x009000` | 16 KB | Wi-Fi, calibração e preferências |
| `otadata` | data/ota | `0x00D000` | 8 KB | Controle de slot OTA |
| `phy_init` | data/phy | `0x00F000` | 4 KB | Dados RF |
| `ota_0` | app/ota_0 | `0x020000` | ~5.06 MB (`0x4f0000`) | Firmware principal |
| `ota_1` | app/ota_1 | `0x510000` | ~5.06 MB (`0x4f0000`) | Slot OTA secundário |
| `assets` | data/spiffs | `0xA00000` | 4 MB | Fontes, modelos ESP-SR e assets |
| `coredump` | data/coredump | `0xE00000` | 64 KB | Diagnóstico de falhas |

## 2. Fazer Backup Completo (16 MB)

### Windows (PowerShell)
```powershell
.\scripts\backup_flash.ps1 -Port COM7
```

### Linux / macOS (Bash)
```bash
chmod +x scripts/backup_flash.sh
./scripts/backup_flash.sh /dev/ttyACM0
```

O backup será salvo localmente em `./backups/stackchan_backup_<timestamp>.bin` (diretório ignorado pelo `.gitignore`).

## 3. Restaurar Backup Local

### Windows (PowerShell)
```powershell
.\scripts\restore_flash.ps1 -Port COM7 -BackupFile .\backups\stackchan_backup_YYYYMMDD_HHMMSS.bin
```

### Linux / macOS (Bash)
```bash
./scripts/restore_flash.sh /dev/ttyACM0 ./backups/stackchan_backup_YYYYMMDD_HHMMSS.bin
```

## 4. Restaurar Firmware de Fábrica via M5Burner (Oficial)

Caso não possua backup local, utilize o **M5Burner** oficial da M5Stack:
1. Baixe o M5Burner em https://docs.m5stack.com/en/uiflow/m5burner/intro
2. Conecte o StackChan CoreS3 via USB-C (se necessário, segure o botão de boot/reset para entrar em modo download).
3. Pesquise por **StackChan** na categoria **CoreS3**.
4. Clique em **Download** e depois em **Burn** selecionando a porta serial do dispositivo.

## 5. Segurança de eFuses
Esta firmware **não modifica** eFuses, Secure Boot nem Flash Encryption. A restauração via backup local ou M5Burner é sempre reversível.
