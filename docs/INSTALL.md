<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# 安装、升级与恢复

[English](INSTALL.en.md)

安装在电脑上进行：`tools/build` 组装安装包，`tools/install` 经 USB 写入手机。整个过程不需要编译。

> [!CAUTION]
> 安装会清空手机上 Android 的全部用户数据。安装器只备份分区表和启动分区，不备份你的文件。

## 准备

### 手机

| 项目 | 要求 |
| --- | --- |
| 型号 | 一加 13 国行（PJZ110），各种内存和存储组合。国际版会被安装器拒绝 |
| Bootloader | 已解锁。解锁本身会清空手机，本项目不讲解锁方法 |
| 系统 | ColorOS 16.0.9.402 或 16.0.10.501 |
| 活动槽 | A。`fastboot getvar current-slot` 显示 `a` |

系统版本不对，或者活动槽是 B 时（接收过系统更新的手机常见），在 Android 的“设置 → 软件更新 → 本地安装”里安装官方的 16.0.9.402 或 16.0.10.501 完整包。系统会写入另一个槽，并从那里重启。然后再核对一次活动槽。

> [!WARNING]
> 不要用 `fastboot --set-active` 切换活动槽，也不要单独刷写 `modem`、`tz`、`abl` 等分区。另一个槽里可能是更旧的固件，低于手机的防回滚版本时，手机会无法启动，而且没有办法在家里修复。也不要升级到 ColorOS 17。

安装器在写入之前会核对型号、活动槽和原厂固件的版本，任何一项不对就停下，不写入手机。

### 电脑

| 项目 | 要求 |
| --- | --- |
| 系统 | x86_64 Linux，当前用户能读写 `/dev/kvm`（在 `kvm` 组里） |
| Python | 3.12 或更新 |
| 程序 | Ubuntu 24.04 上运行下面的命令。`tools/build` 开始前会列出缺少的每一项 |
| 空间 | 60 GiB，文件系统为 ext4、XFS 或 Btrfs |
| 网络 | 从 Apple 下载约 13 GiB 系统文件，从本仓的 Release 下载约 110 MiB |

```sh
sudo apt install git tar cpio dpkg zstd file busybox-static qemu-system-x86 mtools python3-cryptography liblzfse1 fastboot adb
```

`/dev/kvm` 没有权限时，运行 `sudo usermod -aG kvm $USER`，注销后重新登录。

下面的例子把下载、组装结果和备份都放在 `~/op13`。

| 目录 | 用途 |
| --- | --- |
| `~/op13/inputs` | 下载的文件，以后升级继续用 |
| `~/op13/build` | 组装出的安装包。里面有 Apple 的文件，只在自己的电脑上用，不要分发 |
| `~/op13/install-1` | 第一次安装的备份，**请长期保留**，还原 Android 要用它 |

### 进入 fastboot

- 在 Android 里：打开 USB 调试，在电脑上运行 `adb reboot bootloader`。
- 在 macOS 里：运行 `sudo boot-switch next fastboot`，手机随即重启；或者开机时按住音量键打开启动菜单，选 `Fastboot`。
- 没有反应时：按住电源键和音量上键直到黑屏，马上改为同时按住音量上、音量下和电源键。

## 安装

1. 取得代码：

   ```sh
   git clone https://github.com/yzddmr6/oneplus13-macos.git && cd oneplus13-macos
   ```

2. 手机进入 fastboot，用数据线连接电脑，组装安装包。这一步从手机读取存储容量，不写入手机：

   ```sh
   tools/build --bundle --prebuilt auto --inputs ~/op13/inputs --output ~/op13/build
   ```

   默认给 Android 留五分之二的空间，其余归 macOS。要自己定，加上 `--android-gib N`，至少 16。

3. 查看计划。手机会临时进入内存里的安装环境，读出分区表后列出将要写入的内容，不写入手机：

   ```sh
   tools/install --bundle ~/op13/build/bundle-android-macos --work ~/op13/install-1
   ```

4. 确认后，在同一条命令末尾加上 `--erase-android` 再运行一次。中途不要拔线。完成后手机自动进入 macOS。

中途断开时，不要重启手机，接好线后把 `tools/install` 换成 `tools/install resume`，其余参数不变，接着装。

默认的管理员账户是 `erhai`，密码 `yzddmr6`，首次登录后请及时修改。要在安装前指定账户、语言和地区，见[构建](BUILD.md#自己的账户语言和地区)。

### 会写哪些分区

| 分区 | 安装时 |
| --- | --- |
| `userdata` | 缩小并清空 |
| `macos_esp`、`macos_nvram`、`macos` | 新建 |
| `boot_a` | 换成启动选择程序，原来的先备份 |
| 其余分区，包括原厂引导程序和固件、Android 系统、`vbmeta`、`persist`、`modem` 和 B 槽 | 不写 |

## 装好以后

- 开机时按住音量键打开启动菜单，选择 Android、macOS 或 Fastboot。
- 在 macOS 里运行 `sudo boot-switch next android`，手机重启进入 Android。
- **不要接收 Android 的系统更新。** 更新会换掉启动分区和底层固件。请在 Android 的开发者选项里关闭“自动系统更新”。

## 升级

升级保留 macOS 的文件和设置，也不动 Android。手机进入 fastboot 并接上电脑，用上次的 `--inputs` 和 `--output`，已有的下载和系统盘会复用：

```sh
git pull
tools/build --bundle --update-only --prebuilt auto --inputs ~/op13/inputs --output ~/op13/build
tools/install update --bundle ~/op13/build/update-android-macos --work ~/op13/update-1
```

最后一条先列出计划，确认后加上 `--execute`。新版本启动不了时，启动菜单自动退回上一版。

## 还原 Android

```sh
tools/install restore-android --bundle ~/op13/build/bundle-android-macos --backup ~/op13/install-1/backup
```

先列出计划，确认后加上 `--erase-android`。它恢复原来的分区表和启动分区，清空 macOS 与 Android 的用户数据。

## 出错时

| 现象 | 处理 |
| --- | --- |
| 提示只支持活动槽 A，或原厂固件不是同一个版本 | 按[手机](#手机)的说明安装官方完整包，不要手动切槽 |
| 提示 USB 规则缺失 | 按提示运行它打印的两条命令，再重新开始 |
| `fastboot devices` 没有输出 | 换一根数据线或换一个 USB 接口 |
| 手机没有反应 | 按[进入 fastboot](#进入-fastboot)的最后一条操作，然后重新安装或还原。原厂引导程序没有改动，fastboot 一直可用 |
| 声音、电量或充电不工作 | 原厂固件不是同一个版本，处理同第一条 |
