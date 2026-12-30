# XYIntelBattery · 星耀 14

[下载 XYIntelBattery · Lilu 电池桥 ZIP](https://github.com/toamdou/XYIntelBattery/releases/download/1.0/Xingyao14-Battery-1.0.zip) · [安装与回退](Tahoe/README.md) · [星耀整机索引](https://github.com/toamdou/xingyao14-macos-tahoe)

仓库根目录 `Install.command` 下载并核对固定版本。离线安装请解压 Release 中的 ZIP，运行包内 `Install.command`。

需要 Lilu 1.7.3+、VirtualSMC 1.3.9+ 和 SMCBatteryManager。充电控制还需配套 PanelBridge 和板级服务。已观察到 ChargeInhibit 请求，未证明持续停充或恢复。


## 从源码构建

`bash intel.sh` 使用 Command Line Tools 和 `deps/MacKernelSDK`、`deps/Lilu`、`deps/VirtualSMC` 生成插件与服务。`build/XYIntelBattery.kext` 和 `build/xybattery` 需要配套使用。版本仍显示 1.0.0，发行包插件 UUID 前缀为 `14121546`。不包含模拟电量或系统设置替代界面。
