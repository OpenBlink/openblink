# OpenBlink VM integration fixture

The legacy nRF firmware still uses the root CMake build. These separate
fixtures use mruby/c 4.0.0 with the pinned console-sink changes. Run them only
with the checked-in, trusted Ruby fixture. RITE header validation does not
make untrusted bytecode safe; public releases are held until the upstream fix.

- **Zephyr 3.7.2:** From the checkout's parent, run
  `west init -l --mf tests/sdk/west.yml openblink`, then `west update`.
  Install the pinned mrubyc-zephyr checkout's `.github/requirements.txt`.
  With `ZEPHYR_TOOLCHAIN_VARIANT=host` and a 32-bit host toolchain, run
  `west build -b native_sim openblink/tests/sdk/zephyr -d build/native`
  and `build/native/zephyr/zephyr.exe`.
- **Existing NCS workspace:** Build the same fixture with
  `west build --no-sysbuild -b native_sim <openblink>/tests/sdk/zephyr -- -DMRUBYC_ZEPHYR_DIR=<pinned-mrubyc-zephyr>`
  in the toolchain environment, with `ZEPHYR_TOOLCHAIN_VARIANT=host`.
- **ESP-IDF 5.5:** Use a checkout named `openblink` and place mrubyc-esp32 at
  `.vm-deps/mrubyc-esp32` at commit `192490e1730ab5cbf7373e28bf7df55386404c07`.
  Run `idf.py -C tests/sdk/esp-idf -B build/esp32 -DIDF_TARGET=esp32 build`.
  The local overrides are only in the test app. The root component manifest keeps a
  Registry dependency; final packaging, including the fixed dependency floor,
  is deferred. Use `idf.py ... qemu` with the ESP32 emulator and look for
  `OpenBlink VM lifecycle and timeout passed`.

## Owner and reload contract

The transport validates `L` via `openblink_receive`, then posts the request
using the captured VM generation. A separate, higher-priority supervisor
calls `openblink_vm_supervise` more often than the configured timeout. The
owner runs one generation at a time; on idle/error, wait for a consumer
notification rather than calling `openblink_vm_run` in a busy loop. The
fixture uses a 200 ms timeout, not a device default. Choose and verify
the device timeout with its supervisor schedule and storage latency.

The fixed, embedded Ruby control task polls on the owner every 10 ms.
It terminates the known UX/DIY tasks through mruby/c's public API. The
mruby/c HAL tick starts once through `mrbc_init` and is excluded during
cleanup. Use the mruby/c pool allocator, scheduler exit, hardware ticks, at least three VM IDs, and
single-core execution; on ESP-IDF, a VM tick must not be shorter than the
FreeRTOS tick. Do not start a second HAL timer. Regenerate the embedded
Ruby headers with the commands recorded in those headers (mrbc 4.0.0).

**`Task.create` limitation:** Dynamic tasks are not owned by OpenBlink's
slot controller. If they don't end by themselves, or a task blocks the
scheduler from reaching the stop check, `mrbc_run` may not return even
after a reload request. The supervisor then calls the reboot hook once
without changing the VM or storage. A reload lock postpones that deadline
until the holder unlocks or terminates; repeated `L` does not extend it.

**日本語:** `Task.create` の動的タスクはスロット管理の対象外です。
自発的に終了しない場合やスケジューラが停止確認に到達できない場合、
タイムアウト後に監視タスクが一度だけ再起動を要求します。
ロック中は期限を開始せず、連続する `L` でも期限を延長しません。

**简体中文：** `Task.create` 创建的动态任务不受插槽管理。
如果任务未自行退出，或调度器无法检查停止请求，监控任务在超时后只请求一次重启。
重载锁延迟计时；重复发送 `L` 不会延长超时。
