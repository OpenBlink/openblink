# OpenBlink

[日本語](README.ja.md) · [简体中文](README.zh-CN.md)

OpenBlink, a fork of ViXion Blink, provides a portable Blink v1 decoder,
bytecode slots, and an mruby/c runtime with whole-VM reload. The core does
not provide BLE/GATT, storage backends, factory programs, or board APIs.

- [Integration guide](doc/integration.md): Zephyr 3.7 LTS / NCS 3.4 and ESP-IDF 5.5+.
- Device integrations: [openblink-demo-nrf](https://github.com/OpenBlink/openblink-demo-nrf)
  and [openblink-demo-m5](https://github.com/OpenBlink/openblink-demo-m5).
  The legacy nRF firmware remains in this checkout until the demos migrate.
  Its build instructions and release files are available at
  [v0.3.4](https://github.com/OpenBlink/openblink/tree/v0.3.4).
- [Security policy](SECURITY.md): 0.4.0 is not released. Use only trusted,
  build-time bytecode with current development dependencies.
