# OpenBlink

[English](README.md) · [简体中文](README.zh-CN.md)

OpenBlink は ViXion Blink のフォークです。Blink v1 デコーダー、バイトコード
スロット、VM 全体を再ロードできる mruby/c ランタイムを提供します。コアには
BLE/GATT、ストレージ実装、工場出荷時プログラム、ボード API は含まれません。

- [統合ガイド](doc/integration.ja.md)：Zephyr 3.7 LTS / NCS 3.4、ESP-IDF 5.5 以降。
- デバイス連携は [openblink-demo-nrf](https://github.com/OpenBlink/openblink-demo-nrf) と
  [openblink-demo-m5](https://github.com/OpenBlink/openblink-demo-m5) が担当します。
  デモ移行までは旧 nRF ファームウェアをこのリポジトリに残します。
  ビルド手順やリリースは [v0.3.4](https://github.com/OpenBlink/openblink/tree/v0.3.4) を参照してください。
- [セキュリティ方針](SECURITY.md)：0.4.0 は未公開です。現行の開発用依存では、
  ビルド時に用意した信頼できるバイトコードのみを使用してください。
