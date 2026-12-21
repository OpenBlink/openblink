# OpenBlink 集成指南

[English](integration.md) · [日本語](integration.ja.md)

## 构建

- **Zephyr 3.7 LTS / NCS 3.4：** 将 OpenBlink 和 mrubyc-zephyr 加入 west 或 `ZEPHYR_EXTRA_MODULES`。启用 `CONFIG_MRUBYC=y`、`CONFIG_MRUBYC_SCHEDULER_EXIT=y` 和 `CONFIG_OPENBLINK=y`，使用单核和硬件节拍。发布前，将各模块固定到支持 `mrbc_hal_set_write_handler` 的完整 Git SHA。
- **ESP-IDF 5.5 及以上（ESP32 / ESP32-S3）：** 使用 `idf.py` 或 ESP-IDF VS Code 扩展。发布后在应用的 `idf_component.yml` 中指定 `openblink/openblink: "==0.4.0"`。发布前，使用完整 Git SHA 与 Component Manager 3.1 及以上的应用端 overrides，或使用固定提交的本地测试依赖；不要改变发布清单或从 staging 解析开发依赖。启用 `CONFIG_FREERTOS_UNICORE` 和 `CONFIG_MRUBYC_SCHEDULER_EXIT`，VM 节拍不得短于 FreeRTOS 节拍。参见[构建验证示例](../samples/esp-idf/CMakeLists.txt)。
- 两种 SDK 都要求使用 mruby/c 的**内存池分配器**，不能使用 libc 分配器，且至少提供三个 VM ID。调用方提供对齐的内存池、暂存缓冲区和两个独立的插槽镜像缓冲区。不要重复启动 mruby/c 的 HAL 计时器。

## 移植接口与 VM 生命周期

1. 初始化传输和存储，再调用 `openblink_init`，传入[移植回调](../include/openblink/port.h)、存储 ID 和暂存缓冲区。回调要遵守错误码和字节数约定；尽可能使用原子写入，不保留回调参数指针，出厂镜像必须保持有效直至反初始化。BLE、持久化和板级 API 由使用方负责。
2. 启动前调用 [`openblink_vm_init`](../include/openblink/vm.h)。只能由一个 VM 所有者任务操作 mruby/c 的任务、堆和类。所有者调用 `openblink_vm_run`，遇到 `OPENBLINK_VM_RELOAD` 时继续运行，空闲或错误时等待通知，遇到 `OPENBLINK_VM_REBOOTING` 时不得重启 VM。每一代 VM 都会注册 API。`ops->console_sink` 同步接收标准输出（fd 1）和标准错误（fd 2），两个演示都会将其发送到 BLE 和本地输出。回调不能阻塞或重入 HAL。其他文件描述符和中断中的写入仍走平台默认的本地输出。
3. 使用存储锁串行化传输与插槽 I/O，并将 Blink v1 帧交给 `openblink_receive`。验证 `L` 后，在存储锁之外调用 `openblink_vm_request_reload`，传入交接时取得的代号，并唤醒空闲的所有者。独立的高优先级监控任务使用单独的请求锁，并以短于超时时限的周期调用 `openblink_vm_supervise`。所有者停止两个插槽任务后重建 VM；超时时监控任务只调用一次重启回调。请在目标设备上确定并验证超时时限。
4. **`Task.create`：** 动态任务不受插槽控制器管理，应自行协作退出。如果调度器不能返回，重载会回退到设备重启。`Blink.lock` 将计时推迟至解锁或持锁任务退出。重复重载请求不会延长已经开始的时限。

## 字节码与安全

仅加载 RITE0400 字节码。检测到存储中的 RITE0300 时，如有有效的出厂镜像，则回退到该镜像，不会删除或覆盖原数据。在两个 SDK 都集成并验证包含 CVE-2026-86547 修复（`625769f`）的 mruby/c 正式版之前，只能加载构建时提供的可信字节码，不能向不受信任的输入开放加载路径。CRC 和头部校验不是缓解措施。参见 [SECURITY.md](../SECURITY.md)。
