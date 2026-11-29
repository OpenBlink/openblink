# OpenBlink

[![English](https://img.shields.io/badge/language-English-blue.svg)](README.md)
[![中文](https://img.shields.io/badge/language-中文-red.svg)](README.zh-CN.md)
[![日本語](https://img.shields.io/badge/language-日本語-green.svg)](README.ja.md)
[![Ask DeepWiki](https://deepwiki.com/badge.svg)](https://deepwiki.com/OpenBlink/openblink)

## OpenBlink 是什么

**_OpenBlink_** 是一个从 **_ViXion Blink_** 分叉的开源项目。

- **即时重写** — Ruby 代码的更改在不到 0.1 秒内反映到实际设备上，无需微控制器重启（我们称之为"Blink"）
- **完全无线** — 所有程序传输和调试控制台输出均通过蓝牙低功耗运行，无需线缆
- **嵌入式中的 Ruby** — 使用面向微控制器的轻量级 Ruby VM [mruby/c](https://github.com/mrubyc/mrubyc)，以高生产力和高可读性进行开发
- **面向所有人** — 不仅面向嵌入式工程师，还面向系统设计师、机械工程师、爱好者、学生以及希望定制自己设备的终端用户（"可 DIY 的价值"）

## 目录

- [OpenBlink 生态系统](#openblink-生态系统)
- [理念与目标](#理念与目标)
- [快速开始](#快速开始)
- [已验证的硬件](#已验证的硬件)
- [开发环境版本](#开发环境版本)
- [文档](#文档)
- [贡献](#贡献)
- [许可证](#许可证)
- [致谢](#致谢)

## OpenBlink 生态系统

OpenBlink 由多个协同工作的代码仓库组成：

- **[openblink](https://github.com/OpenBlink/openblink)** — 核心固件（本仓库）
- **[openblink-vscode-extension](https://github.com/OpenBlink/openblink-vscode-extension)** — 用于 Ruby 代码编辑和通过 BLE 进行无线 Blink 的 VSCode 扩展
- **[openblink-webide](https://github.com/OpenBlink/openblink-webide)** — 基于浏览器的 Web IDE
- **[openblink-cli](https://github.com/OpenBlink/openblink-cli)** — OpenBlink 命令行工具

## 理念与目标

OpenBlink 坚信**嵌入式编程应当面向所有人开放**，而不仅仅是专业软件工程师的专属领域。

### 可编程的世界

搭载微控制器的嵌入式设备真正**无处不在**——从家用电器、可穿戴设备到工业设备和车辆，它们遍布物理世界的每一个角落，直接影响着现实世界的运行方式。然而，运行在这些设备上的固件传统上一直是制造商的专属领域；终端用户没有任何方式对其进行修改。

OpenBlink 挑战这一现状。在启用 OpenBlink 的设备上，**终端用户自己可以安全、无线地重写固件的一部分**，开启日常嵌入式设备变得可编程的未来。我们的目标是实现这一真正*可编程世界*的愿景。

而且重写速度极快：不超过眨眼的时间——这就是 "Blink" 名称的由来。

### Build & Blink

用自己的双手 _Build（构建）_ 某样东西。将它 _Blink（瞬间闪现）_ 为现实。

Build & Blink 体现了 DIY 的精神——自己动手创造，然后看着它在眼前的真实设备上活起来，这种简单的喜悦。你不需要是专业工程师，也不需要征得制造商的许可。如果你有想法，现在就可以用自己的代码、按自己的方式去尝试。

而且这不是玩具：同样的 Build & Blink 工作流可以无缝扩展到专业开发中。工程师用它来调优实际产品、运行出厂检测、迭代量产固件——使用完全相同的工具和即时反馈。OpenBlink 的存在，就是为了将这种能力交到你的手中，从你的第一次实验到产品出货。

### 思维速度的原型开发

当你编辑 Ruby 代码并保存时，正在运行的设备会在 0.1 秒内反映更改。微控制器**不会**重启：只有目标任务被重新加载，其他一切——包括 BLE 连接和调试控制台——继续运行。这种紧密的反馈循环让你能够以思维的速度进行迭代。

传统的设备定制方法依赖于固件开发者必须预先定义的配置参数。这产生了一个两难困境：设置项太少，用户无法表达自己的需求；太多，界面就变得令人不知所措且无法掌握。更糟的是，无论怎样精心设计的选项组合都无法预见所有用例。

OpenBlink 通过将 Ruby 作为设备行为的领域专用语言，从根本上绕过了这一问题。你不是从固定菜单中选择，而是编写代码——这意味着你可以**重写逻辑本身**：替换状态机、重新设计控制算法、或者彻底改变设备对输入的响应方式，一次保存即可完成。这种表达力正是 OpenBlink 区别于传统参数调优方法的关键所在。

**为什么选择 Ruby？** Ruby 从一开始就是为了让程序员感到快乐而设计的——它的语法读起来像自然语言，灵活的文法（可选括号、块、关键字参数）使其成为编写简洁、自文档化领域专用代码的最佳语言之一。这意味着即使从未接触过嵌入式开发的人也能读懂 `LED.set(part: :led1, state: true)` 并理解它的作用。同时，[mruby/c](https://github.com/mrubyc/mrubyc)——专为微控制器构建的轻量级 Ruby VM——使得在仅有 15 KB 堆内存的设备上运行 Ruby 成为可能，而 mruby 编译器生成的紧凑字节码完全可以在单次 BLE 传输中完成。Ruby 赋予 OpenBlink **对人类的友好性与对微控制器的适配性**这一罕见的组合。

### 分层任务架构

OpenBlink 固件将嵌入式软件分为三层：

| 层                                         | 语言 | 可无线重写？ |
| ------------------------------------------ | ---- | ------------ |
| **关键任务**（驱动程序、BLE 协议栈、RTOS） | C    | 否           |
| **UX 任务**（设备行为、LED 模式）          | Ruby | 是           |
| **DIY 任务**（终端用户程序）               | Ruby | 是           |

只有 Ruby 层在 [mruby/c](https://github.com/mrubyc/mrubyc) VM 上执行。C 层在 Blink 过程中保持不变，确保系统稳定性和无线连接不受影响。

### 面向所有人

OpenBlink 的设计使得不仅是嵌入式软件工程师，**系统设计师、机械工程师、爱好者、学生和终端用户**都能修改真实设备的行为。

**面向工程师和设计师：**

- 在运行中的产品上调优传感器阈值、控制序列和 LED 反馈模式——无需重新构建/烧录/重启
- 编写与量产固件并行运行的出厂检测程序，无需在出货代码库中嵌入测试逻辑
- 让机械工程师在实际组装状态的设备上直接调整电机时序或触觉反馈，无需与软件团队反复沟通
- 实现**完美的感官调优**——在传统开发中，调整控制参数需要漫长的迭代周期，但使用 OpenBlink 后设备会即时反映每一次调整，工程师可以凭感觉和直觉进行调优，直到结果恰到好处
- 超越**千人一面的产品**——传统量产以统计平均值（如 3σ 范围）为目标，但 OpenBlink 使得根据个体用户定制设备行为变得切实可行，为真正个性化的产品打开了大门，让产品适应每个人，而非强迫所有人接受同一个模式

**面向爱好者和学生：**

- 用 Ruby 学习嵌入式编程，即时获得视觉反馈——修改一行代码，保存，立即看到 LED 模式的变化
- 以交互方式试验 I2C 传感器和执行器，无需重新编译 C 代码即可尝试不同的命令序列
- 构建并分享创意项目——无线连接意味着你可以在穿戴设备的同时对其编程
- **在真实硬件上进行 Vibe Coding** — 将 OpenBlink 与 AI 编程助手搭配使用，用自然语言描述你想要的效果；AI 编写 Ruby 代码，你保存，设备就会执行。即时反馈循环让你和 AI 能够在物理设备上实时协作迭代，而非仅在模拟器中

**面向终端用户（"可 DIY 的价值"）：**

- 定制你拥有的设备的行为——个性化快捷方式、自动化日常操作，或根据你的特定需求调整产品
- 在商业制造的设备上运行你自己的程序，将成品变成你的个人平台

权限级别的 API 限制确保了开放性与稳定性的共存：设备仅暴露与每个信任级别相适应的方法，因此制造商可以安心地将其产品向用户编程开放。

### 从教育到生产

一个生态系统覆盖**学习 → 爱好 → 生产**的全过程。无论你是第一次让 LED 闪烁，还是交付产品，使用的都是相同的工具链、相同的语言和相同的工作流。

### Happy Hacking

OpenBlink 非常重视**在真实硬件上进行黑客创造的乐趣**。每一个设计决策都服务于这一目标：

- **不会犯致命错误** — 有 bug 的 Ruby 程序不会使设备变砖；C 层固件和 BLE 协议栈持续运行，因此你随时可以发送修复。这一安全网鼓励你大胆实验、不断尝试——OpenBlink 是为在实践中学习的人而打造的。
- **即时反馈** — 更改在 0.1 秒内生效，让你保持在紧密的编辑-测试循环中，不打断心流。
- **无需重启** — 微控制器持续运行，这意味着你的无线调试控制台会话永远不会被中断。
- **完全无线** — 在穿戴设备的同时进行开发，或对安装在难以触及位置的传感器编程——没有线缆的束缚。

这些特质共同为每一位 Build & Blink 的人创造了**快乐的黑客体验**。

## 快速开始

### 前置条件

在构建 OpenBlink 之前，请准备以下开发环境：

- **nRF Connect SDK** v3.3.0 — 请参阅 [官方安装指南](https://docs.nordicsemi.com/bundle/ncs-latest/page/nrf/installation/install_ncs.html)
- **nRF Connect SDK 工具链** v3.3.0
- **west**（随 nRF Connect SDK 一同安装）
- **Ruby**（生成 mruby/c autogen 文件所需）

### 克隆仓库

```console
$ git clone https://github.com/OpenBlink/openblink.git
$ cd openblink
$ git submodule update --init --recursive
```

### 构建

请根据你的硬件选择板目标：

```console
# nRF54L15-DK
$ west build -b nrf54l15dk/nrf54l15/cpuapp --sysbuild

# nRF52840-DK
$ west build -b nrf52840dk/nrf52840 --sysbuild
```

### 烧录

```console
$ west flash
```

烧录完成后，设备会以 `OpenBlink` 为名开始 BLE 广播。通过 [VSCode 扩展](https://github.com/OpenBlink/openblink-vscode-extension) 或 [Web IDE](https://github.com/OpenBlink/openblink-webide) 连接即可开始 Blink。

## 已验证的硬件

以下硬件平台已通过 OpenBlink 测试：

- Nordic nRF54L15-DK (Board target: `nrf54l15dk/nrf54l15/cpuapp`)
- Nordic nRF52840-DK (Board target: `nrf52840dk/nrf52840`)

## 开发环境版本

- nRF Connect SDK toolchain v3.3.0
- nRF Connect SDK v3.3.0

## 文档

- **[mruby API 规范](./doc/mruby_api.zh-CN.md)** — OpenBlink 设备上可用的 Ruby 类和方法
- **[Bluetooth 通信规范](./doc/bluetooth_specification.zh-CN.md)** — BLE 服务、特征和 Blink 协议的详细信息
- **[DeepWiki](https://deepwiki.com/OpenBlink/openblink)** — 由 AI 驱动的代码库综合文档
- **[doc/](./doc)** — 完整的文档目录（包含各语言翻译版本）

## 贡献

欢迎贡献！请随时通过 GitHub 提交 [Issues](https://github.com/OpenBlink/openblink/issues) 或 [Pull Requests](https://github.com/OpenBlink/openblink/pulls)。提交 bug 时，请附上板目标、SDK 版本和复现步骤。

## 许可证

OpenBlink 采用 **BSD 3-Clause License** 发布。完整文本请参阅 [LICENSE](./LICENSE)。

## 致谢

- **ViXion Blink** — OpenBlink 从 ViXion Blink 分叉而来
- **[mruby/c](https://github.com/mrubyc/mrubyc)** — 面向微控制器的轻量级 Ruby VM
- **[Zephyr RTOS](https://www.zephyrproject.org/)** 和 **[nRF Connect SDK](https://www.nordicsemi.com/Products/Development-software/nrf-connect-sdk)** — 基础 RTOS 和 SDK
