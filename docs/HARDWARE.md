# Especificações de Hardware Validadas — M5Stack StackChan

Todas as configurações abaixo foram validadas diretamente no BSP/HAL oficial (`firmware/main/hal/board/config.h` e `firmware/sdkconfig.defaults`) e **não foram alteradas**:

| Subsistema | Configuração Oficial Preservada |
|---|---|
| MCU | ESP32-S3 Dual-Core 240 MHz (`CONFIG_IDF_TARGET="esp32s3"`) |
| Flash | 16 MB (`CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y`, 80 MHz) |
| PSRAM | 8 MB Octal SPIRAM @ 80 MHz (`CONFIG_SPIRAM=y`, `CONFIG_SPIRAM_SPEED_80M=y`) |
| Display | 320×240 RGB565, `mirror_x=false`, `mirror_y=false`, `swap_xy=false`, DMA enabled |
| Áudio I2S | MCLK=`GPIO0`, WS=`GPIO33`, BCLK=`GPIO34`, DIN=`GPIO14`, DOUT=`GPIO13`, 24 kHz |
| Codec I2C | SDA=`GPIO12`, SCL=`GPIO11`, AW88298 (speaker) + ES7210 (mic) |
| Câmera | GC0308 DVP YUV422 320×240 @ 20 FPS, XCLK 20 MHz, D0..D7=`39,40,41,42,15,16,48,47`, VSYNC=`46`, HREF=`38`, PCLK=`45` |
| Servomotores | Yaw (360° contínuo) + Pitch (90°) com limites mecânicos originais do `Motion` |
| LEDs RGB | 12 LEDs endereçáveis via `led_strip` |
| Sensores | IMU 9-eixos, Touch capacitivo + 3 zonas na cabeça, PMIC AXP2101, RTC |
