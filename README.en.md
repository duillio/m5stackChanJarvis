# m5stackChanJarvis — JARVIS AI Edition

[![License: MIT](https://img.shields.io/badge/License-MIT-00d4ff.svg)](LICENSE)
[![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v6.1-blue.svg)](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32s3/)
[![Target](https://img.shields.io/badge/Target-ESP32--S3%20CoreS3-00aaff.svg)](https://docs.m5stack.com/en/StackChan)
[![WebFlash](https://img.shields.io/badge/WebFlash-JARVIS%20Firmware%20Center-00f0ff.svg)](https://duillio.github.io/m5stackChanJarvis/)

[🇧🇷 Ler em Português](README.md)

Custom AI-powered firmware for the **M5Stack StackChan (CoreS3)** robot, built on top of the official [`m5stack/StackChan`](https://github.com/m5stack/StackChan) firmware (upstream commit `28b9f0c`, v1.6.2). It preserves all factory capabilities while introducing a procedural holographic **JARVIS** visual identity, real-time audio reactivity, multiple avatars, customizable themes, a local web Control Center, an optional FastAPI multi-provider AI bridge, and browser-based WebFlash installation.

> **Maturity notice**: Compilable and validated via ESP-IDF v6.1 + host unit tests, published as a pre-release pending full on-device hardware verification.

---

## Quick Links

- **WebFlash Portal (JARVIS Firmware Center)**: https://duillio.github.io/m5stackChanJarvis/
- **Web Avatar Simulator (320×240)**: https://duillio.github.io/m5stackChanJarvis/simulator/
- **GitHub Releases**: https://github.com/duillio/m5stackChanJarvis/releases
- **Installation Guide**: [docs/INSTALLATION.md](docs/INSTALLATION.md)
- **Backup & Factory Recovery**: [docs/RECOVERY.md](docs/RECOVERY.md)
- **Technical Architecture**: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)
- **Hardware Specifications**: [docs/HARDWARE.md](docs/HARDWARE.md)

---

## Highlights

- **Procedural Avatar Engine (8 built-in avatars)**: Original StackChan, JARVIS Orb (default), JARVIS Reactor, AI Neural Network, Smiley AI, Cyber Eye, Audio Spectrum, HAL Interface — switchable at runtime via touchscreen or Control Center and persisted in NVS.
- **13 Real-Time Visual States**: `BOOTING`, `IDLE`, `LISTENING`, `THINKING`, `SPEAKING`, `SUCCESS`, `ERROR`, `OFFLINE`, `SLEEPING`, `UPDATING`, `LOW_BATTERY`, `CHARGING`, `MUSIC`.
- **10 Customizable Themes**: JARVIS Blue, Arc Reactor, Cyberpunk, Matrix Green, Ultron Red, Purple AI, Golden AI, White Hologram, AMOLED Black, Rainbow Dynamic.
- **Real-Time Audio Visualizer**: Lock-free RMS + 8-band energy analysis tapped safely from the existing `AudioCodec` stream.
- **JARVIS Control Center**: Local embedded HTTP server (`http://jarvis.local` via mDNS) with REST API, avatar/theme/motion/brightness controls, diagnostics, and serial provisioning protocol.
- **Multi-Provider AI Ready**: Preserves Xiaozhi AI Agent while providing a modular `AIProvider` interface + optional Python FastAPI backend (`backend/`) for OpenAI, Gemini, Claude, and Ollama.
- **WebFlash + Integrated Web Serial Monitor**: One-click flashing via ESP Web Tools with real flash offsets verified from ESP-IDF `flasher_args.json`, plus a live 115200-baud serial console and Wi-Fi provisioning helper.

---

## Build From Source

Requires **ESP-IDF v6.1** (`>=6.1.0,<6.2.0`), Python 3.12+, Git.

```bash
git clone https://github.com/duillio/m5stackChanJarvis.git
cd m5stackChanJarvis/firmware
python3 ./fetch_repos.py
source $IDF_PATH/export.sh
idf.py build
```

Run host-side unit tests:
```bash
cd firmware
cmake -S tests -B build-host-tests
cmake --build build-host-tests
ctest --test-dir build-host-tests --output-on-failure
```

---

## Credits & License

Licensed under the **MIT License** (see [LICENSE](LICENSE)), preserving all upstream attributions to **M5Stack Technology CO LTD**, **Shinya Ishikawa (`@stack_chan`)**, **Takao Akaki (`@mongonta555`)**, and **Xiaozhi-ESP32** contributors.
