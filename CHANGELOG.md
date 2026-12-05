# Changelog

All notable changes to **m5stackChanJarvis — JARVIS AI Edition** are documented in this file.
This project follows [Semantic Versioning](https://semver.org/).

## [0.9.0-rc.1] - 2026-12-05

### Added
- **Foundation**: Forked from official `m5stack/StackChan` v1.6.2 (commit `28b9f0c`), verified clean baseline build on ESP-IDF v6.1.
- **Avatar Engine (`firmware/main/jarvis/avatar_engine`)**: Modular procedural rendering engine using LVGL 9.5 RGB565 Canvas with precomputed trigonometric LUTs and 8 selectable avatars:
  - Original StackChan (preserved)
  - JARVIS Orb (3D-projected holographic sphere, concentric rings, orbital particles, energy waves, HUD)
  - JARVIS Reactor (Arc Reactor core)
  - AI Neural Network (dynamic nodes and synapses)
  - Smiley AI
  - Cyber Eye
  - Audio Spectrum
  - HAL Interface
- **Visual State Machine (13 states)**: `BOOTING`, `IDLE`, `LISTENING`, `THINKING`, `SPEAKING`, `SUCCESS`, `ERROR`, `OFFLINE`, `SLEEPING`, `UPDATING`, `LOW_BATTERY`, `CHARGING`, `MUSIC` integrated with `StackChanAvatarDisplay` and HAL events.
- **Theme Engine (`firmware/main/jarvis/theme_engine`)**: 10 built-in themes + customizable primary/secondary colors, brightness, particle count, speed, orb scale, audio reactivity, FPS profile (`Eco`, `Balanced`, `Performance`, `Adaptive`), persisted in NVS.
- **Audio Visualizer (`firmware/main/jarvis/audio_visualizer`)**: Lock-free RMS, peak, VAD, and 8-band frequency envelope analyzer fed from audio buffers.
- **Motion Engine (`firmware/main/jarvis/motion_engine`)**: State-reactive servo choreography respecting original mechanical limits, with full disable toggle.
- **JARVIS App (`firmware/main/apps/app_jarvis`)**: Interactive touchscreen UI with gestures (tap, double-tap, swipe left/right/up/down, long-press), Smart Display mode, and JARVIS System Diagnostics screen.
- **JARVIS Control Center (`firmware/main/jarvis/web_server`)**: Embedded HTTP server with mDNS (`jarvis.local`), REST API, admin token authentication, and serial command/Wi-Fi provisioning handler.
- **Multi-Provider AI & Optional Backend (`firmware/main/jarvis/ai_provider`, `backend/`)**: Unified `AIProvider` interface + optional FastAPI proxy for OpenAI, Gemini, Claude, and Ollama.
- **Web Avatar Simulator (`simulator/`)**: Real-time 320×240 HTML5 Canvas simulator mirroring all 8 avatars, 10 themes, 13 states, audio intensity, particle count, and animation speed.
- **JARVIS Firmware Center (`webflash/`)**: ESP Web Tools installer with verified partition offsets, version selector, integrated 115200-baud Web Serial Monitor, telemetry dashboard, and Wi-Fi provisioning UI.
- **Backup & Recovery Scripts (`scripts/`)**: PowerShell and Bash scripts for full 16MB flash backup and restore, plus M5Burner recovery documentation.
- **CI/CD (`.github/workflows/`)**: Automated build, host tests, secret scanning, manifest validation, release packaging, and GitHub Pages deployment.

### Notes
- Published as a pre-release (`v0.9.0-rc.1`) pending full physical on-device validation of all interactive features.
