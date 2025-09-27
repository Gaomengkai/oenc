# Secure Messenger

A secure messaging application using modern cryptography.

## Features

- **X25519 Key Exchange**: Elliptic curve Diffie-Hellman key agreement
- **ChaCha20-Poly1305 Encryption**: Authenticated encryption with associated data  
- **Windows GUI**: Native Win32 API interface
- **Forward Secrecy**: Ephemeral keys generated on each startup
- **Auto-Dependencies**: Automatic libsodium download and configuration

## Quick Start

```bash
git clone <repository-url>
cd secure-messenger
mkdir build && cd build
cmake ..
cmake --build . --config Release
./bin/Release/SecureMessenger.exe
```

## Security

⚠️ **For educational purposes only**. Please review the code and conduct proper security audits before using in production.

## License

See LICENSE file for details.