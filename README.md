# m5stackChanJarvis — JARVIS AI Edition

[![License: MIT](https://img.shields.io/badge/License-MIT-00d4ff.svg)](LICENSE)
[![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v6.1-blue.svg)](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32s3/)
[![Target](https://img.shields.io/badge/Target-ESP32--S3%20CoreS3-00aaff.svg)](https://docs.m5stack.com/en/StackChan)
[![WebFlash](https://img.shields.io/badge/WebFlash-JARVIS%20Firmware%20Center-00f0ff.svg)](https://duillio.github.io/m5stackChanJarvis/)

[🇺🇸 Read in English](README.en.md)

Firmware personalizada de inteligência artificial para o robô **M5Stack StackChan (CoreS3)**, baseada na firmware oficial [`m5stack/StackChan`](https://github.com/m5stack/StackChan) (commit base `28b9f0c`, v1.6.2), preservando todas as funcionalidades originais e adicionando uma experiência visual, sonora e interativa inspirada no assistente **JARVIS**.

> **Status atual**: Pré-release funcional compilada com ESP-IDF v6.1. Todos os binários foram gerados e validados em compilação + testes automatizados de host. **Validação física completa em hardware ainda recomendada antes de uso em produção.**

---

## Links Rápidos

- **WebFlash (Instalação pelo Navegador)**: https://duillio.github.io/m5stackChanJarvis/
- **Simulador de Avatares (320×240 em tempo real)**: https://duillio.github.io/m5stackChanJarvis/simulator/
- **Releases e Binários**: https://github.com/duillio/m5stackChanJarvis/releases
- **Guia de Instalação**: [docs/INSTALLATION.md](docs/INSTALLATION.md)
- **Backup e Recuperação da Firmware Original**: [docs/RECOVERY.md](docs/RECOVERY.md)
- **Arquitetura Técnica**: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)
- **Especificações de Hardware**: [docs/HARDWARE.md](docs/HARDWARE.md)

---

## Principais Recursos

### Avatar Engine Procedural (8 Avatares Integrados)
Renderização procedural em tempo real (RGB565 / LVGL 9.5 Canvas com tabelas trigonométricas pré-calculadas, sem vídeos MP4/GIF):
1. **Original StackChan** — Preserva o rosto e expressões clássicas da M5Stack.
2. **JARVIS Orb** *(principal)* — Esfera holográfica 3D simulada, anéis concêntricos, partículas orbitais, núcleo energético e HUD futurista.
3. **JARVIS Reactor** — Reator Arc circular com segmentos giratórios e brilho pulsante.
4. **AI Neural Network** — Rede neural animada com nós e sinapses dinâmicas.
5. **Smiley AI** — Rosto expressivo minimalista e reativo.
6. **Cyber Eye** — Olho cibernético com íris mecânica e varredura óptica.
7. **Audio Spectrum** — Visualizador espectral com barras, onda sonora e partículas.
8. **HAL Interface** — Núcleo óptico minimalista com lente central luminosa.

### 13 Estados Visuais Integrados
`BOOTING`, `IDLE`, `LISTENING`, `THINKING`, `SPEAKING`, `SUCCESS`, `ERROR`, `OFFLINE`, `SLEEPING`, `UPDATING`, `LOW_BATTERY`, `CHARGING`, `MUSIC` — com transições suaves de cor, velocidade e intensidade vinculadas aos eventos reais do sistema e da IA.

### 10 Temas Personalizáveis (Salvos em NVS)
`JARVIS Blue`, `Arc Reactor`, `Cyberpunk`, `Matrix Green`, `Ultron Red`, `Purple AI`, `Golden AI`, `White Hologram`, `AMOLED Black`, `Rainbow Dynamic`.

### Sincronização de Áudio em Tempo Real
Análise lock-free (RMS + bandas de frequência + envelope suavizado + VAD) diretamente dos buffers do `AudioCodec`, reagindo à voz sintetizada e ao microfone sem conflito com I2S/ESP-SR.

### JARVIS Control Center (Interface Web Local)
Servidor HTTP embarcado com descoberta mDNS (`http://jarvis.local`), REST API protegida por token administrativo, controle de avatares, temas, brilho, servomotores, diagnóstico em tempo real, envio de mensagens (TTS/overlay), configuração de provedores de IA e protocolo serial compatível com o WebFlash.

### Inteligência Artificial Multi-Provedor + Backend Opcional
- Preserva integralmente o AI Agent original (Xiaozhi / M5Stack).
- Arquitetura extensível `AIProvider` com suporte a OpenAI, Google Gemini, Anthropic Claude, Ollama e APIs OpenAI-compatible.
- Backend opcional em Python/FastAPI (`backend/`) para provedores que exigem proxy/TTS/visão avançada.

### Smart Display, Diagnóstico e Automação
- **Modo Smart Display**: Relógio digital/holográfico, data, status MQTT/HTTP e cotações opcionais com cache.
- **JARVIS System Diagnostics**: CPU, Heap, PSRAM, FPS, RSSI, IP, bateria, servos, câmera, versão e logs categorizados.
- **Automação Residencial**: Webhooks REST e integração MQTT/Home Assistant.
- **Economia de Energia**: Redução progressiva de brilho (60s), FPS (120s) e repouso (300s), com despertar imediato por toque.

---

## Hardware Validado (M5Stack StackChan Oficial)

| Componente | Especificação Validada no BSP / `sdkconfig.defaults` |
|---|---|
| SoC | ESP32-S3 Dual-Core 240 MHz |
| Base | M5Stack CoreS3 |
| Memória | 16 MB Flash (QIO/DIO) + 8 MB PSRAM (80 MHz) |
| Display | 2.0" Capacitive Touch 320×240 RGB565 |
| Áudio | Codec AW88298 (speaker 1W) + ES7210 (microfone duplo), 24 kHz |
| Câmera | GC0308 DVP YUV422 320×240 @ 20 FPS |
| Servos | 2 servomotores com feedback (Yaw 360°, Pitch 90°) |
| LEDs | 12 LEDs RGB endereçáveis |
| Conectividade | Wi-Fi 2.4 GHz, BLE (NimBLE), ESP-NOW |
| Bateria | 550 mAh + PMIC AXP2101 |

---

## Compilação Local

Requisitos: **ESP-IDF v6.1** (`>=6.1.0,<6.2.0`), Python 3.12+, Git.

```bash
git clone https://github.com/duillio/m5stackChanJarvis.git
cd m5stackChanJarvis/firmware
python3 ./fetch_repos.py
source $IDF_PATH/export.sh
idf.py build
```

Testes unitários de host (sem hardware):
```bash
cd firmware
cmake -S tests -B build-host-tests
cmake --build build-host-tests
ctest --test-dir build-host-tests --output-on-failure
```

---

## Créditos e Licenças

Este projeto é baseado na firmware open-source oficial da **M5Stack** e na comunidade **Stack-chan**:
- [m5stack/StackChan](https://github.com/m5stack/StackChan) — Commit base `28b9f0c` (v1.6.2), MIT License.
- [m5stack/StackChan-BSP](https://github.com/m5stack/StackChan-BSP) — Board Support Package oficial.
- [stack-chan/stack-chan](https://github.com/stack-chan/stack-chan) — Shinya Ishikawa (`@stack_chan`) e Takao Akaki (`@mongonta555`).
- [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) — Motor de voz e agente de IA.
- [ESP Web Tools](https://github.com/esphome/esp-web-tools) — Instalação via Web Serial.
