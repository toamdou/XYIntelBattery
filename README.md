# XYIntelBattery

星耀 14 P916F-HPT-R 的实验性 VirtualSMC 电池插件，面向 macOS Tahoe 的 Intel 电池设置界面。硬件平台为 AMD，使用 MacBookPro16,2 机型配置。

## 进度

- 在 macOS 26.7.6 上确认插件已提交 SMC 键，电源管理根域出现 `VAC-T`，PanelBridge 限充接口可读。
- `BDVT` 和 `CH0C` 保存最近的系统请求。原生开关写入、优化充电暂停和自动恢复仍需实机验收。没有实现电芯动态降压，也未验证 macOS 27。
- 后台服务读取 `Charging Inhibited`，只在连续收到请求时尝试使用已有的 80% 策略。策略单元测试覆盖去重、手动限制和解除请求。

## 构建

需要 macOS、Xcode Command Line Tools 和 Python 3.9 以上。把以下依赖放在指定位置，或通过环境变量指定路径。

| 变量 | 默认位置 | 来源 |
|---|---|---|
| `SDK` | `deps/MacKernelSDK` | [MacKernelSDK](https://github.com/acidanthera/MacKernelSDK) |
| `LILU` | `deps/Lilu` | [Lilu](https://github.com/acidanthera/Lilu) 源码 |
| `VSMC` | `deps/VirtualSMC` | [VirtualSMC](https://github.com/acidanthera/VirtualSMC) 源码 |
| `OCVALIDATE` | `deps/ocvalidate` | 与当前 [OpenCore](https://github.com/acidanthera/OpenCorePkg) 版本匹配的校验程序 |

运行 `sh intel.sh` 编译 x86_64 驱动和服务、执行策略测试并生成 `build/XYIntelBattery/`。单独测试策略可运行 `cc test.c -o policy-test && ./policy-test`。

## 安装范围

仓库仅包含源码及脚本。安装需要现有的 `XY74Panel.kext` 及其 PMC2 接口、VirtualSMC、SMCBatteryManager 和 Lilu。请先阅读[安装及回退说明](说明.md)。安装会改写选定分区上的 OpenCore 配置并启用 EC 写入，使用前请准备备用启动盘。请勿用于未经验证的其他机型。
