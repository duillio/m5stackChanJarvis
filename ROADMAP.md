# Roadmap — m5stackChanJarvis

## v0.1.0 — Foundation (Completed)
- [x] Clone and audit official `m5stack/StackChan` (v1.6.2, commit `28b9f0c`)
- [x] Validate hardware specs and unmodified ESP-IDF v6.1 baseline compilation
- [x] Public GitHub repository `duillio/m5stackChanJarvis` with `main` & `develop` branches
- [x] Backup & recovery scripts (PowerShell/Bash) and M5Burner guide

## v0.2.0 — JARVIS Avatar Engine (Completed)
- [x] Modular `AvatarEngine` with 8 procedural avatars
- [x] Primary **JARVIS Orb** holographic sphere renderer
- [x] Original StackChan avatar preserved
- [x] 13-state visual state machine integrated with AI/system events

## v0.3.0 — Voice Reactive & Motion (Completed)
- [x] Real-time RMS + 8-band `AudioVisualizer`
- [x] JARVIS Portuguese (pt-BR) personality & initialization sequence
- [x] State-driven `MotionEngine` respecting factory servo limits

## v0.5.0 — Control Center & Themes (Completed)
- [x] 10 customizable NVS-persisted themes + performance profiles
- [x] Embedded `JARVIS Control Center` HTTP server + mDNS (`jarvis.local`)
- [x] JARVIS System Diagnostics & Smart Display mode
- [x] Interactive 320×240 Web Avatar Simulator

## v0.9.0-rc.1 — Release Candidate (Current)
- [x] JARVIS Firmware Center (ESP Web Tools WebFlash + Web Serial Monitor)
- [x] Optional FastAPI multi-provider AI backend (OpenAI, Gemini, Claude, Ollama)
- [x] Host unit tests for Avatar Engine, Audio Visualizer, Theme Engine, State Machine, and Motion Math
- [x] GitHub Actions CI/CD + GitHub Pages deployment + SHA-256 checksums

## v1.0.0 — JARVIS AI Edition (Planned after Physical Validation)
- [ ] Full on-device hardware verification on M5Stack StackChan CoreS3
- [ ] Real FPS, PSRAM, and thermal endurance benchmarks (24h soak test)
- [ ] Custom WakeNet wake word evaluation ("JARVIS") alongside ESP-SR default
- [ ] On-device face/presence tracking via GC0308 camera with privacy shutter mode
- [ ] Home Assistant MQTT auto-discovery integration test
