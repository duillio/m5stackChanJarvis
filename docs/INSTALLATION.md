# Guia de Instalação — m5stackChanJarvis

## Opção 1: WebFlash pelo Navegador (Recomendado)

1. Conecte o M5Stack StackChan (CoreS3) ao computador via cabo USB-C de dados.
2. Abra **https://duillio.github.io/m5stackChanJarvis/** no Google Chrome, Microsoft Edge ou Opera (com suporte a Web Serial).
3. **Recomendado**: Faça backup da flash original antes de gravar ([docs/RECOVERY.md](RECOVERY.md)).
4. Selecione o canal de versão desejado e escolha:
   - **Instalar preservando configurações (NVS)** — mantém Wi-Fi e preferências salvas.
   - **Instalação limpa (destrutiva)** — apaga toda a flash antes de gravar.
5. Clique em **Install JARVIS Firmware** e selecione a porta serial do ESP32-S3 (`USB JTAG/serial debug unit`).
6. Aguarde a conclusão e acompanhe o boot no **Monitor Serial Integrado** (115200 baud).

## Opção 2: Linha de Comando (`esptool`)

Usando os offsets reais validados pelo ESP-IDF v6.1 (`flasher_args.json`):

```bash
python -m esptool --chip esp32s3 -p COM7 -b 460800 \
  --before default-reset --after hard-reset write-flash \
  --flash-mode dio --flash-size 16MB --flash-freq 80m \
  0x0 bootloader.bin \
  0x8000 partition-table.bin \
  0xd000 ota_data_initial.bin \
  0x20000 stack-chan.bin \
  0xa00000 generated_assets.bin
```

> **Verificação de integridade**: Sempre confira os hashes SHA-256 publicados no arquivo `SHA256SUMS.txt` da release antes de gravar.

## Opção 3: Compilar do Código-Fonte

```bash
git clone https://github.com/duillio/m5stackChanJarvis.git
cd m5stackChanJarvis/firmware
python3 ./fetch_repos.py
source $IDF_PATH/export.sh
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

## Pós-Instalação
- **Acesso ao JARVIS Control Center**: Após conectar ao Wi-Fi, acesse `http://jarvis.local` ou `http://<IP-DO-STACKCHAN>/`.
- **Provisionamento Wi-Fi via Serial**: Use o painel lateral do WebFlash ou envie `JARVIS:WIFI_SET:<SSID>:<PASSWORD>` a 115200 baud (a senha não é exibida nos logs).
