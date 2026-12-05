# Security Policy

## Reporting a Vulnerability
If you discover a security vulnerability in **m5stackChanJarvis**, please open a private security advisory on GitHub (`duillio/m5stackChanJarvis/security/advisories`) rather than a public issue.

## Security & Privacy Guarantees
- **No hardcoded credentials**: API keys, Wi-Fi passwords, and tokens are never stored in the repository, logs, or GitHub Pages assets.
- **Local-only Control Center**: The embedded HTTP server binds to the local network only, requires an administrative token for write operations, and redacts API keys in all API responses.
- **Privacy by default**: The camera is disabled by default and never records, stores, or transmits images without explicit user action.
- **No continuous audio streaming**: Wake-word detection runs locally via ESP-SR; audio is only transmitted when explicitly triggered by wake word or touch.
- **Hardware safety**: This firmware never modifies ESP32-S3 eFuses, Secure Boot, or Flash Encryption.
