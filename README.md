<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
<div align="center">

# 一加 13 运行原生 macOS

**你的下一台 Mac mini，何必是 Mac mini**

一加 13 直接运行 macOS：接上显示器、键盘和鼠标，是一台桌面主机；拿在手里，是一块 6.82 英寸的 2K 触控屏。骁龙 8 至尊版八核全开，最高 24 GB 内存。

不是虚拟机、远程桌面或模拟器：macOS 的内核直接运行在手机的硬件上。

[![release](https://img.shields.io/github/v/release/yzddmr6/oneplus13-macos?include_prereleases&label=release&color=orange)](https://github.com/yzddmr6/oneplus13-macos/releases) ![macOS](https://img.shields.io/badge/macOS-27.3.1-lightgrey) [![license](https://img.shields.io/badge/license-BSD--2--Clause--Patent-blue)](LICENSES/)

[亮点](#亮点) · [界面](#界面) · [技术规格](#技术规格) · [支持状态](#支持状态) · [安装](#安装) · [常见问题](#常见问题) · [工作原理](#工作原理) · [赞助](#赞助) · [更新记录](CHANGELOG.md) · [English](README.en.md)

<a href="docs/images/desktop.jpg"><img src="docs/images/phone.jpg" alt="一加 13 运行 macOS，屏幕上是“关于本机”" width="100%"></a>

<sub>屏幕画面为真机截图，机身为示意图 · <a href="docs/images/desktop.jpg">查看原图</a>（3168 × 1440）</sub>

</div>

> 安装会清除手机上 Android 的全部数据，请提前备份，并阅读文末的[免责声明](#免责声明)。

支持 **一加 13 国行**（PJZ110），12、16、24 GB 内存，256 GB、512 GB、1 TB 存储。

本项目与[一加平板 2 Pro 原生 macOS](https://github.com/yzddmr6/onepluspad-2pro-macos)同源：内核补丁、芯片驱动、启动菜单和安装器共用一份代码，都在 [yzddmr6/onepluspad-2pro-macos](https://github.com/yzddmr6/onepluspad-2pro-macos)；本仓是一加 13 自己的部分。

## 亮点

- **桌面主机**：USB‑C 直连显示器或接扩展坞，键盘、鼠标、有线网和充电同时使用；把机身侧面的三段滑块推到最上，手机屏幕关闭，只用外接显示器。
- **旗舰性能**：骁龙 8 至尊版，八核最高 4.32 GHz，连续满载 12 分钟仍有约 86% 的性能；GPU 由自研的 [TurnipMetal](https://github.com/yzddmr6/TurnipMetal) 驱动，支持 Metal 4、硬件光线追踪与网格着色器。
- **大内存**：最高 24 GB，macOS 可用约 22.8 GB，可在本地运行大模型。
- **原生运行**：XNU 内核直接驱动硬件，不经过虚拟化层。
- **掌上触控**：6.82 英寸、1440 × 3168、120 Hz 触控屏，横竖屏自动旋转，自动亮度。
- **快充与睡眠**：原装充电器 100 W 快充；电源键、插上充电器和预约的时间都能唤醒。
- **与 Android 共存**：保留原厂 Android，开机菜单或系统里的 `boot-switch` 切换，可还原成出厂分区。
- **完整的 macOS**：可登录 Apple 账户，使用 App Store、iCloud 与系统推送；支持 arm64 应用，包括 ad-hoc 签名的应用。
- **完全开源**：内核补丁、驱动与工具链全部开源，依赖锁定版本与校验值，可从源码完整构建。

## 界面

手机上的真机截图，点击可看大图。

| 本地大模型 | Safari |
| :---: | :---: |
| <a href="docs/images/llm.jpg"><img src="docs/images/llm.jpg" alt="终端里用 MLX 运行大模型" width="400"></a><br>用 MLX 在本地运行大模型，由 GPU 加速 | <a href="docs/images/safari.jpg"><img src="docs/images/safari.jpg" alt="Safari 浏览 Apple 官网" width="400"></a><br>GPU 加速的网页，120 Hz 滚动 |
| **App Store** | **性能测试** |
| <a href="docs/images/app-store.jpg"><img src="docs/images/app-store.jpg" alt="App Store" width="400"></a><br>直接下载和更新 Mac 应用 | <a href="docs/images/benchmark.jpg"><img src="docs/images/benchmark.jpg" alt="GPU 性能测试" width="400"></a><br>Safari 运行 MotionMark，由 Adreno 830 加速 |

## 技术规格

| 项目 | 规格与能力 |
| --- | --- |
| **系统** | macOS 27.3.1，XNU 内核直接运行在硬件上 |
| **处理器** | 骁龙 8 至尊版，八核全部启用，最高 4.32 GHz；八核连续满载 12 分钟仍有约 86% 的性能 |
| **图形与计算** | Adreno 830，最高 1100 MHz；Metal 4、硬件光线追踪与网格着色器；OpenGL、OpenCL、WebGPU 与 PyTorch、MLX、llama.cpp 同样由 GPU 加速 |
| **内存与存储** | 12、16 或 24 GB 内存；内置存储顺序读约 4.4 GB/s，写约 3.9 GB/s |
| **内置屏幕** | 6.82 英寸，1440 × 3168，120 Hz，P3 广色域；HiDPI 缩放 |
| **外接显示器** | USB‑C 直连或经扩展坞，最高 5K 60 Hz、4K 120 Hz、1440p 144 Hz，支持显示流压缩（DSC） |
| **视频** | 硬件解码 H.264、HEVC、VP9、AV1，硬件编码 H.264、HEVC |
| **声音与相机** | 双扬声器、双麦克风，前置相机 |
| **连接** | 2.4 GHz 与 5 GHz Wi‑Fi、蓝牙、USB 3 与扩展坞 |
| **电源** | 原装充电器 100 W 快充；深度睡眠；亮屏空闲时整机约 1.8 W |

## 支持状态

✅ 支持　🟡 部分支持　❌ 暂不支持　·　与一加平板 2 Pro 的逐项对照见[更新记录](CHANGELOG.md#010)

| 状态 | 功能 | 说明 |
| :---: | --- | --- |
| ✅ | 系统 | macOS 27.3.1（26C91），开机直接进入桌面 |
| ✅ | 性能 | 八核 CPU 全部启用，连续满载 12 分钟仍有约 86% 的性能；过热时自动降频 |
| ✅ | 存储 | 安装于内置存储，数据在重启后保留 |
| ✅ | 多系统 | 与原厂 Android 共存，开机菜单、状态栏或 `boot-switch` 切换 |
| ✅ | Apple 账户与 iCloud | App Store、推送、日历、查找、iCloud 云盘；不支持依赖 Apple 安全芯片的高级数据保护 |
| ✅ | 内置屏幕 | 120 Hz，HiDPI 缩放，亮度调节、自动亮度与自动旋转 |
| ✅ | 外接显示器 | USB‑C 直连或经扩展坞，扩展或镜像，声音可经显示器播放；滑块推到最上只用外接显示器 |
| ✅ | 图形与机器学习 | Metal 4、OpenGL、OpenCL、WebGPU；PyTorch、MLX 与 llama.cpp 使用 GPU |
| ✅ | 视频 | H.264、HEVC、VP9、AV1 硬件解码，H.264、HEVC 硬件编码 |
| ✅ | 触控屏与按键 | 多点触控、屏幕键盘；电源键睡眠与唤醒，音量键 |
| ✅ | 声音 | 双扬声器、双麦克风；扬声器由音频芯片里的原厂算法保护 |
| ✅ | Wi‑Fi 与蓝牙 | 2.4 GHz 与 5 GHz，从系统菜单连接；经典蓝牙与低功耗蓝牙 |
| ✅ | USB‑C 外设 | 键盘、鼠标、U 盘、有线网与扩展坞；手机可以给外设供电 |
| ✅ | 充电 | 原装充电器 100 W 快充，USB PD 与普通充电器 |
| ✅ | 睡眠 | 电源键、插上充电器和预约的时间都能唤醒 |
| ✅ | 手电筒 | 状态栏里开关，或在终端运行 `erhai-torch on`、`erhai-torch off` |
| 🟡 | 相机 | 前置相机，可用于视频通话；后置相机暂不支持 |
| ❌ | 蜂窝网络 | 通话、短信与移动数据请在 Android 里使用 |
| ❌ | 指纹、NFC、红外、振动、无线充电 | 暂不支持 |
| ❌ | 系统在线更新、FileVault、x86 应用 | 暂不支持 |

## 安装

### 准备

- 一加 13 国行（PJZ110），已解锁 Bootloader，系统为 ColorOS 16.0.9.402 或 16.0.10.501，活动槽为 A
- 一台 x86_64 Linux 电脑，能使用 KVM，有 60 GiB 可用空间；一根 USB‑C 数据线
- 可以上网：从 Apple 服务器下载约 13 GiB 系统文件，不需要 Apple 账号

> 安装将**清除 Android 的全部用户数据**。版本不对或活动槽为 B 时，在 Android 里本地安装官方的 16.0.9.402 或 16.0.10.501 完整包，不要用命令切换活动槽，也不要单独刷写分区。装好以后不要再接收 Android 的系统更新。

### 步骤

1. **取得代码**

   ```sh
   git clone https://github.com/yzddmr6/oneplus13-macos.git && cd oneplus13-macos
   ```

2. **组装安装包**：手机进入 fastboot 模式，用数据线连接电脑。这一步读取手机的存储容量，下载预构建包和 Apple 的系统文件，在电脑上组装，不需要编译，也不写入手机。

   ```sh
   tools/build --bundle --prebuilt auto --inputs ~/op13/inputs --output ~/op13/build
   ```

3. **安装**：先看计划，这一步不写入手机。

   ```sh
   tools/install --bundle ~/op13/build/bundle-android-macos --work ~/op13/install-1
   ```

   确认后在同一条命令末尾加上 `--erase-android`。安装器先把分区表和启动分区备份到 `--work`，请长期保留；完成后手机自动进入 macOS。

升级、调整 Android 与 macOS 的大小、还原 Android，见[安装、升级与恢复](docs/INSTALL.md)。

## 常见问题

- [支持哪些手机](docs/FAQ.md#支持哪些手机)
- [会清空数据吗，能装回 Android 吗](docs/FAQ.md#会清空数据吗能装回-android-吗)
- [只有 Windows 或 Mac 能装吗](docs/FAQ.md#只有-windows-或-mac-能装吗)
- [装好以后能接收 Android 的系统更新吗](docs/FAQ.md#装好以后能接收-android-的系统更新吗)
- [能一直插着电当主机用吗](docs/FAQ.md#能一直插着电当主机用吗)
- [为什么不提供系统镜像下载](docs/FAQ.md#为什么不提供系统镜像下载)
- [装坏了怎么救](docs/FAQ.md#装坏了怎么救)
- [怎么取日志](docs/FAQ.md#怎么取日志)

## 工作原理

原厂引导程序不修改。`boot_a` 里是启动选择程序，进入 Android，或者启动菜单与 macOS；XNU 直接运行在手机上，保留的 Apple 内核扩展与本项目的驱动一起工作。

内核补丁、骁龙 8 至尊版的驱动、启动菜单和安装器来自 [onepluspad-2pro-macos](https://github.com/yzddmr6/onepluspad-2pro-macos)，锁定的提交在 `pins/core.lock.toml`。本仓是一加 13 自己的部分：

| 目录 | 内容 |
| --- | --- |
| `board/` | 板级参数，每个数值写明出处 |
| `drivers/` | 触摸屏、滑块与前置相机的驱动 |
| `boot/ram-linux/` | 安装时在内存里运行的 Linux |
| `firmware/`、`pins/` | 取自官方更新包的原厂固件，以及来源和校验值 |

两个仓库怎样分工、手机和平板有什么不同，见[架构](docs/ARCHITECTURE.md)；从源码构建见[构建](docs/BUILD.md)；逐项规格与实测指标见[能力与指标](docs/CAPABILITIES.md)。想参与开发，先看[参与开发](CONTRIBUTING.md)。

## 赞助

将 macOS 移植到全新的移动平台，需要从零实现内核补丁与设备驱动，并在真机上反复调试验证，难度和工作量都很大。本项目由作者独立开发与维护，如果它对你有帮助，欢迎通过捐赠为项目加速。完全自愿，感谢支持。

感谢每一位捐赠者的支持，名单见[捐赠者名单](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/SPONSORS.md)。

<div align="center">
<table>
<tr><th>微信赞赏</th><th>公众号：熵减矩阵</th></tr>
<tr>
<td align="center"><img src="docs/images/sponsor-wechat.png" height="260" alt="微信赞赏码"></td>
<td align="center"><img src="docs/images/wechat-official-account.png" height="260" alt="公众号：熵减矩阵"></td>
</tr>
</table>
</div>

## 致谢

本项目使用了以下项目的代码、设计或硬件资料：UniXNU、Leo Zhang 的 UniXNU-xiaomipad8pro、Droid-VM、Mesa（Turnip）、nixos-android-devices、OnePlusOSS，以及一加 13 的多个社区移植。完整来源与许可见 [NOTICE](NOTICE)。

## 许可

原创代码采用 BSD-2-Clause-Patent，以各文件的 SPDX 标识为准，全文见 [LICENSES/](LICENSES/)；第三方来源与随仓原厂固件的说明见 [NOTICE](NOTICE)。本仓库发布源码与不含 Apple 文件的预构建包，在本机组装出的安装包含 Apple 文件，不可分发。

## 免责声明

<details>
<summary>下载、构建、安装或使用本项目，即表示你已阅读并同意以下条款（点击展开）</summary>

- 本项目按“现状”提供，不附带任何明示或默示的担保，包括但不限于适销性、特定用途适用性和不侵权的担保。
- 解锁 Bootloader、重新分区和安装第三方系统都有风险，可能导致数据全部丢失、手机无法启动、失去保修，或带来其他损失。你需要自己判断是否接受这些风险，并在安装前自行备份。
- 无论在什么情况下，作者和贡献者都不对因安装或使用本项目而产生的任何直接或间接损失承担责任，也不提供售后支持。
- 不同意这些条款，请不要安装。
- 本项目与 Apple、Qualcomm、OnePlus 都没有关联，也没有得到它们的认可。macOS 是 Apple Inc. 的商标。本仓库不包含、也不分发 Apple 的二进制文件和 macOS 系统文件；系统文件由你在本地从 Apple 获取，使用时须遵守 Apple 的软件许可协议，是否符合由你自己确认。

</details>
