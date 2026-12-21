# OpenBlink integration

[日本語](integration.ja.md) · [简体中文](integration.zh-CN.md)

## Build

- **Zephyr 3.7 LTS / NCS 3.4:** add the OpenBlink checkout and mrubyc-zephyr as west modules or in `ZEPHYR_EXTRA_MODULES`. Set `CONFIG_MRUBYC=y`, `CONFIG_MRUBYC_SCHEDULER_EXIT=y` and `CONFIG_OPENBLINK=y`; use a single core and hardware ticks. Before release, pin module revisions to full Git SHAs with support for `mrbc_hal_set_write_handler`.
- **ESP-IDF 5.5+ (ESP32 / ESP32-S3):** use `idf.py` or the ESP-IDF VS Code extension. After release, depend on `openblink/openblink: "==0.4.0"` in the app's `idf_component.yml`. Before release, use full Git SHAs and Component Manager 3.1+ app-side overrides, or local fixture checkouts at the pinned commits; do not modify the production manifest or resolve development dependencies from staging. Enable `CONFIG_FREERTOS_UNICORE` and `CONFIG_MRUBYC_SCHEDULER_EXIT`; the VM tick must not be shorter than a FreeRTOS tick. See the [build-only consumer](../samples/esp-idf/CMakeLists.txt).
- Both SDKs require the mruby/c **pool allocator**, not libc allocation, and at least three VM IDs. Supply your own aligned pool, staging buffer and two distinct image buffers. Do not start a second mruby/c HAL tick.

## Port and lifecycle

1. Initialize the consumer's transport and storage, then call `openblink_init` with the [port ops](../include/openblink/port.h), storage IDs and staging buffer. Errors and byte counts must follow the callback contract. Prefer atomic writes, do not retain callback byte pointers, and keep factory images valid until deinit. The consumer owns BLE, persistence and board APIs.
2. Call [`openblink_vm_init`](../include/openblink/vm.h) before starting the VM. Keep all mruby/c tasks, heap and classes on a single owner task. The owner calls `openblink_vm_run`; loop on `OPENBLINK_VM_RELOAD`, wait for notification after idle or error, and do not restart after `OPENBLINK_VM_REBOOTING`. VM API registration runs per generation. `ops->console_sink` receives stdout (fd 1) and stderr (fd 2) synchronously; the demos send both to BLE and mirror them locally. The callback must not block or reenter the HAL. Other descriptors and ISR writes stay on the platform's local output path.
3. Serialize transport and slot I/O with the storage lock. Feed Blink v1 frames to `openblink_receive`. For a validated `L`, call `openblink_vm_request_reload` with the VM generation captured at handoff, outside the storage lock, and wake an idle owner. A higher-priority supervisor uses an independent mailbox lock and calls `openblink_vm_supervise` periodically, more frequently than the configured timeout. The owner ends the two slot tasks before rebuilding the VM; on timeout the supervisor calls the port's reboot hook once. Select and verify the timeout on the target.
4. **`Task.create`:** the owner cannot stop arbitrary dynamic tasks through the slot controller. They must exit cooperatively; if the scheduler does not return, reload falls back to reboot. `Blink.lock` postpones the timeout until release or task exit. Repeated reload requests do not extend an active deadline.

## Bytecode and security

Only RITE0400 bytecode is loaded. Stored RITE0300 is detected and falls back to a valid factory image when available, without deleting or overwriting the stored bytes. Until the official mruby/c release containing the CVE-2026-86547 fix (`625769f`) is adopted and verified in both SDKs, load only trusted build-time bytecode and do not expose loading to untrusted inputs. CRC and header checks are not mitigations. See [SECURITY.md](../SECURITY.md).
