# OpenBlink 統合ガイド

[English](integration.md) · [简体中文](integration.zh-CN.md)

## ビルド

- **Zephyr 3.7 LTS / NCS 3.4：** OpenBlink と mrubyc-zephyr を west または `ZEPHYR_EXTRA_MODULES` で追加します。`CONFIG_MRUBYC=y`、`CONFIG_MRUBYC_SCHEDULER_EXIT=y`、`CONFIG_OPENBLINK=y` を設定し、シングルコアとハードウェア tick を使います。公開前は `mrbc_hal_set_write_handler` に対応する各モジュールを完全な Git SHA に固定します。
- **ESP-IDF 5.5 以降（ESP32 / ESP32-S3）：** `idf.py` または ESP-IDF VS Code 拡張を使います。公開後はアプリの `idf_component.yml` に `openblink/openblink: "==0.4.0"` を指定します。公開前は完全な Git SHA と Component Manager 3.1 以降のアプリ側 overrides、または固定 SHA のローカル fixture を使い、公開用 manifest や staging を開発依存に使いません。`CONFIG_FREERTOS_UNICORE` と `CONFIG_MRUBYC_SCHEDULER_EXIT` を有効にし、VM tick を FreeRTOS の tick より短くしないでください。[ビルド確認用サンプル](../samples/esp-idf/CMakeLists.txt)も参照してください。
- 共通条件は mruby/c の**プールアロケータ**（libc 不可）と VM ID 3 個以上です。アラインメントを満たすプール、一時保存用バッファ、スロット別の 2 つのバッファを用意します。HAL tick を二重に起動しないでください。

## ポートと VM の運用

1. 通信・保存先の初期化後、[ポート ops](../include/openblink/port.h)、保存 ID、一時バッファを渡して `openblink_init` を呼びます。エラーとバイト数はコールバックの契約に従い、保存は可能な限りアトミックにします。コールバック引数のポインターを保持せず、工場出荷時イメージは deinit まで有効にします。BLE、永続化、ボード API は利用側の責任です。
2. 起動前に [`openblink_vm_init`](../include/openblink/vm.h) を呼びます。mruby/c のタスク、ヒープ、クラスを操作するのは単一の owner タスクだけです。owner は `openblink_vm_run` を呼び、`OPENBLINK_VM_RELOAD` なら再実行、idle/error なら通知を待ち、`OPENBLINK_VM_REBOOTING` なら再開しません。API 登録は世代ごとに行います。`ops->console_sink` は標準出力（fd 1）と標準エラー出力（fd 2）を同期的に受け取り、両デモは BLE とローカル出力の両方に送ります。コールバックのブロックや HAL の再入は不可です。他の fd や割り込みからの書き込みは既定のローカル出力に送ります。
3. 通信とスロット I/O は保存用ロックで直列化し、Blink v1 フレームを `openblink_receive` に渡します。検証済みの `L` は引き渡し時の世代番号とともに、保存用ロックの外で `openblink_vm_request_reload` に渡し、待機中の owner を起こします。高優先度の監視タスクは独立した要求用ロックを使い、タイムアウトより短い周期で `openblink_vm_supervise` を呼びます。owner は両スロットのタスクを停止してから VM を再構成します。期限を過ぎると監視タスクが一度だけ再起動フックを呼びます。期限は対象機器で測定・検証してください。
4. **`Task.create`：** 動的タスクはスロット管理の対象外です。協調的に終了させてください。スケジューラが戻らなければ再起動に切り替わります。`Blink.lock` は解除または保持タスク終了まで計時を保留します。連続要求で開始済みの期限は延びません。

## バイトコードとセキュリティ

ロード対象は RITE0400 のみです。保存済み RITE0300 は検出し、有効な工場出荷時イメージがあればそれを使います。旧データを消去・上書きしません。CVE-2026-86547 の修正（`625769f`）を含む mruby/c の正式版を両 SDK に取り込んで検証するまでは、ビルド時に用意した信頼できるバイトコードのみをロードし、信頼できない入力をロード経路に渡さないでください。CRC・ヘッダー検査は緩和策ではありません。[SECURITY.md](../SECURITY.md) を参照してください。
