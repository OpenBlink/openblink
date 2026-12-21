# OpenBlink

[English](README.md) · [日本語](README.ja.md)

OpenBlink 派生自 ViXion Blink，提供可移植的 Blink v1 解码器、字节码插槽和支持
整 VM 重载的 mruby/c 运行时。核心不包含 BLE/GATT、存储后端、出厂程序或板级 API。

- [集成指南](doc/integration.zh-CN.md)：Zephyr 3.7 LTS / NCS 3.4、ESP-IDF 5.5 及以上。
- 设备集成见 [openblink-demo-nrf](https://github.com/OpenBlink/openblink-demo-nrf) 和
  [openblink-demo-m5](https://github.com/OpenBlink/openblink-demo-m5)。
  在演示项目迁移前，此仓库保留旧版 nRF 固件。构建说明和发布文件见
  [v0.3.4](https://github.com/OpenBlink/openblink/tree/v0.3.4)。
- [安全策略](SECURITY.md)：0.4.0 尚未发布。使用当前开发依赖时，只能加载构建时
  提供的可信字节码。
