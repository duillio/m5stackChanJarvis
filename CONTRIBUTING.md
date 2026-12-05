# Contributing to m5stackChanJarvis

Thank you for your interest in contributing to **m5stackChanJarvis — JARVIS AI Edition**!

## Branching Model
- `main`: Release-ready code.
- `develop`: Active integration branch for new features and fixes.

## Development Workflow
1. Fork the repository and branch off `develop`.
2. Ensure `firmware/tests` host unit tests pass (`ctest --test-dir build-host-tests --output-on-failure`).
3. Verify the ESP32-S3 firmware compiles cleanly with ESP-IDF v6.1 (`idf.py build`).
4. Run `python3 firmware/scan_secrets.py` to guarantee no credentials or API keys are committed.
5. Open a Pull Request targeting `develop` with a clear description and test evidence (distinguishing host/CI tests from physical hardware tests).

## Hardware Safety Rules
- Never modify factory GPIO assignments, I2C addresses, power management limits, or servo mechanical bounds without explicit hardware verification.
- Never modify eFuses, Secure Boot, or Flash Encryption settings.
