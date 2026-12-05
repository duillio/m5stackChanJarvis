# Arquitetura Técnica — m5stackChanJarvis

## Visão Geral
A firmware **m5stackChanJarvis** estende a firmware oficial [`m5stack/StackChan`](https://github.com/m5stack/StackChan) (v1.6.2, commit `28b9f0c`) preservando o framework **Mooncake**, o **HAL** original, os drivers do **CoreS3** e o agente de IA **Xiaozhi-ESP32 v2.5.2**.

```
firmware/main/
├── apps/
│   ├── app_jarvis/          # App principal JARVIS (touch gestures, menus, Smart Display, Diagnostics)
│   ├── app_ai_agent/        # Preservado (Xiaozhi AI Agent)
│   ├── app_avatar/          # Preservado (WebSocket/BLE Avatar)
│   ├── app_dance/           # Preservado
│   ├── app_espnow_ctrl/     # Preservado
│   ├── app_app_center/      # Preservado
│   ├── app_ezdata/          # Preservado
│   ├── app_setup/           # Preservado
│   └── app_launcher/        # Preservado (inclui AppJarvis no launcher)
├── jarvis/
│   ├── jarvis_state.h/cpp       # Máquina de estados (13 estados) + configuração NVS
│   ├── theme_engine.h/cpp       # 10 temas + perfis de desempenho (Eco/Balanced/Perf/Adaptive)
│   ├── audio_visualizer.h/cpp   # Análise RMS, peak, VAD e 8 bandas de frequência (lock-free)
│   ├── avatar_engine.h/cpp      # Motor procedural RGB565 (LVGL 9.5 Canvas) com 8 avatares
│   ├── motion_engine.h/cpp      # Coreografia de servos por estado (respeitando limites de fábrica)
│   ├── ai_provider.h/cpp        # Interface multi-provedor (Xiaozhi, OpenAI, Gemini, Claude, Ollama)
│   ├── web_server.h/cpp         # JARVIS Control Center (HTTP REST + mDNS jarvis.local + Serial)
│   └── diagnostics.h/cpp        # Telemetria de sistema (CPU, Heap, PSRAM, FPS, Wi-Fi, logs)
├── hal/board/stackchan_display.cc # Integrado ao AvatarEngine (alternância dinâmica Original <-> JARVIS)
└── stackchan/                     # Preservado integralmente
```

## Renderização Procedural (Avatar Engine)
- Utiliza um canvas LVGL 9.5 RGB565 (`320×240`) alocado em **PSRAM** (153.6 KB), renderizado diretamente em memória com tabela pré-calculada de seno/cosseno (256 entradas) e preenchimento rápido de primitivas (círculos, arcos, linhas Bresenham, partículas com brilho aditivo RGB565).
- Quando o avatar `Original StackChan` está selecionado, o `DefaultAvatar` nativo da M5Stack é utilizado sem qualquer overhead adicional.
- Quando qualquer um dos 7 avatares JARVIS está ativo, `JarvisAvatar` herda de `stackchan::avatar::Avatar`, mantendo compatibilidade 100% com `GetStackChan().avatar()`, `StackChanAvatarDisplay`, `SetStatus()`, `SetEmotion()` e `SetChatMessage()`.

## Sincronização de Áudio
- `AudioVisualizer::feedSamples()` calcula RMS, pico, detecção de atividade vocal (VAD) e 8 bandas de energia com suavização exponencial usando operações atômicas/lock-free, evitando bloqueios nas tarefas I2S de tempo real.
- Durante `SPEAKING` e `LISTENING`, o nível de áudio modula o raio do núcleo, velocidade dos anéis, dispersão de partículas e barras espectrais.

## Wake Word
- A firmware preserva o motor local **ESP-SR 2.4.7** (`WakeNet9L`) configurado no upstream (`CONFIG_SR_WN_WN9L_HISTACKCHAN_TTS3=y`).
- Como modelos WakeNet personalizados para a frase exata *"JARVIS"* exigem treinamento proprietário junto à Espressif, a firmware documenta essa limitação, suporta detecção local existente + ativação instantânea por toque simples na tela e comandos configuráveis via Control Center.
