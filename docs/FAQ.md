<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# 常见问题

[English](FAQ.en.md)

## 支持哪些手机

一加 13 国行（PJZ110），12、16、24 GB 内存和 256 GB、512 GB、1 TB 存储都可以装。真机验证在 24 GB + 1 TB 的手机上完成，其余组合的内存表和分区按同一套规则计算，并在电脑上核对过。

国际版、一加 13T、一加 13R 不支持。安装器核对型号，不是 PJZ110 就停下，不写入手机。

## 会清空数据吗，能装回 Android 吗

安装会清空 Android 的全部用户数据，请先备份。原厂 Android 系统本身保留，装好后可以从启动菜单进入。

能还原成出厂的分区：`tools/install restore-android` 用安装时存在电脑上的备份恢复分区表和启动分区，会再清空一次用户数据，见[还原 Android](INSTALL.md#还原-android)。Bootloader 保持解锁。

## 只有 Windows 或 Mac 能装吗

这一版不能，组装系统盘需要一台能使用 KVM 的 x86_64 Linux 电脑，见[准备](INSTALL.md#电脑)。装好以后不再需要它，升级时才会再用到。

## 装好以后能接收 Android 的系统更新吗

不能。更新会换掉启动分区和底层固件，启动菜单会消失，macOS 也可能启动不了。请在 Android 的开发者选项里关闭“自动系统更新”。也不要安装 ColorOS 17，它换掉的底层固件不能降级。

## 为什么不能用命令切换活动槽

手机有 A、B 两套固件。没有升级过的那一套可能更旧，低于手机的防回滚版本时，切过去就无法启动，也没有办法在家里修复。需要回到 A 槽时，用 Android 的本地安装装一次官方完整包，由系统自己切换，见[准备](INSTALL.md#手机)。

## 装好以后开机停在 fastboot，或者没有启动菜单、直接进了 Android

引导程序没有启动 A 槽，启动菜单在 A 槽的 `boot_a` 里。已经用本项目装好 macOS 的手机，A 槽的固件在安装时核对过，可以切回去，数据不受影响：

```sh
fastboot --set-active=a
fastboot reboot
```

这条命令只给已经装好的手机用。装过 Android 系统更新的不要用，先提 Issue。

## 为什么不提供系统镜像下载

系统文件属于 Apple，由你的电脑从 Apple 的服务器下载，在本机组装。Release 只有源码、安装环境和不含 Apple 文件的预构建包。组装出的安装包含 Apple 的文件和你的账户数据，只在自己的电脑上使用，不要分发。

## 能用 App Store 和 iCloud 吗

可以。Apple 账户、App Store 和基础 iCloud 服务（推送、日历、查找、iCloud 云盘等）都能用。手机没有 Apple 的安全芯片，依赖它的 iCloud 高级数据保护和 FileVault 不支持。x86 应用，以及 App Store 里为 iPhone 和 iPad 设计的应用不能运行。

## 哪些应用不能用

除了上面说的，还有第三方内核扩展（例如 Tuxera NTFS、部分虚拟网卡和安全软件）、安卓模拟器和 Parallels Desktop。登录 Apple 账户后，“接力”、通用剪贴板、iMessage 和“家庭”不能用。原因和其他限制两个项目相同，见通用代码的[常见问题](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/FAQ.md#哪些不能用有哪些限制)。

## 还能打电话、上移动网络吗

在 Android 里可以。macOS 里没有蜂窝网络，可以用 Wi‑Fi、USB 有线网卡或另一台手机的热点上网。

## 能一直插着电当主机用吗

可以。充满后自动停止充电，电量降到一定程度再补；过热时自动降频。接扩展坞时，画面、键鼠、有线网和充电同时使用；手机只有一个 USB-C 口，请选带供电口的扩展坞。

把机身侧面的三段滑块推到最上，手机屏幕关闭，只用外接显示器，相当于合上笔记本的盖子。没有接外接显示器时，推到最上会让手机睡眠。

## 屏幕上的字太小或太大怎么办

在“系统设置 → 显示器”里选缩放，共五档。横过来拿时画面自动旋转。

## 没有键盘怎么打字、怎么截图

手指点进文本框，屏幕键盘就升起；锁屏和登录页上它一直在屏幕顶部。同时短按电源键和音量键，截取全屏。

## 能用 GPU 跑 PyTorch 和大模型吗

能。用 `pip` 安装的 PyTorch（设备选 `mps`）、MLX，以及 llama.cpp 的 Metal 版本都不用改。GPU 最多能用内存的四分之三，24 GB 的手机可以运行更大的模型。

## 默认账户和密码是什么

账户是 `erhai`，密码 `yzddmr6`，也是管理员。开机跳过设置助理，自动登录进桌面。装好以后请在“终端”里运行 `passwd` 改掉密码。也可以在组装安装包时换成自己的账户、语言和地区，见[构建](BUILD.md#自己的账户语言和地区)。

## 和原生 macOS 有哪些设置不同

跳过了设置助理，默认语言是简体中文，Wi‑Fi 按中国的规定工作，关闭了几个需要 Apple 硬件的后台服务。完整的表两个项目相同，见通用代码的[常见问题](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/FAQ.md#装完和原生-macos-有哪些设置不同)。

## 装坏了怎么救

原厂引导程序没有改动，随时可以[进入 fastboot](INSTALL.md#进入-fastboot)，继续中断的安装、重新安装，或者还原 Android。按现象查[出错时](INSTALL.md#出错时)。

## 怎么看版本

终端运行 `ioreg -p IODeviceTree -n chosen -r -l | grep system-firmware-version`，输出里有项目版本和 12 位提交号。`/Library/Application Support/oneplus13-macos/VERSION` 里还有构建日期。

## 怎么取日志

提 Issue 时请附上版本、复现步骤和相关的日志：

- **安装或升级出错**：电脑上的完整输出。不要附上备份文件。
- **系统日志**：问题出现后尽快运行 `log show --last 10m --style compact > ~/Desktop/system-log.txt`。
- **内核日志**：`sudo dmesg > ~/Desktop/kernel-log.txt`。
- **应用崩溃**：报告在 `/Library/Logs/DiagnosticReports` 和 `~/Library/Logs/DiagnosticReports`。
- **手机自己重启了**：重启后尽快运行下面两条，附上两个文件。

  ```sh
  sudo sysctl -n machdep.sm8750_last_reset machdep.sm8750_last_panic > ~/Desktop/last-reset.txt
  sudo sysctl -n machdep.sm8750_last_console > ~/Desktop/last-console.txt
  ```

- **充电慢或充不进**：拔下充电器后、重启之前，运行 `ioreg -r -c ErhaiPower -d 1 | grep LastCharge > ~/Desktop/last-charge.txt`，并写明充电器的型号。

附上之前去掉序列号、Wi‑Fi 名称、账户等个人信息。安全问题不要公开提 Issue，见[安全说明](../SECURITY.md)。

## 随仓的原厂固件从哪来，有什么权利

GPU、视频、Wi‑Fi、声音和传感器的原厂文件原样取自一加 13 的官方完整更新包 `PJZ110_16.0.9.402(CN01)`：本机型自己的在 `firmware/`，同芯片设备都一样的在共用代码的 `firmware/vendor/sm8750/`。每个文件的来源分区、路径和 SHA-256 记在 [pins/vendor-firmware.lock.toml](../pins/vendor-firmware.lock.toml) 和 [pins/sensors.lock.toml](../pins/sensors.lock.toml)。

这些文件标为 `LicenseRef-OnePlus-C34-Stock`。它只记录来源，不是许可，不授予任何权利：文件仍归一加、高通和它们的许可方所有，原来的条款照旧适用。随仓提供它们，是因为每台一加 13 的这些文件都一样，用户不用自己下载 10 GB 的更新包再提取。每台手机不同的校准、身份数据和凭据都不在仓库里。权利人反对分发时，可以提 Issue 要求移除，我们会移除。
