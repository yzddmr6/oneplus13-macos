<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# 构建

[English](BUILD.en.md)

`tools/build` 是构建的唯一入口。它按 `pins/core.lock.toml` 取得通用代码，放在 `--output` 下的 `core/`，再用本仓的 `board/` 构建。

| 方式 | 需要 | 用途 |
| --- | --- | --- |
| 预构建包 `--prebuilt auto` | x86_64 Linux、KVM | 安装和升级，见[安装、升级与恢复](INSTALL.md) |
| 源码构建 | 另需 Docker、Apple 的 SDK 和 KDK | 修改代码 |

两种方式都从 Apple 下载系统文件，在本机组装系统盘。

## 组装安装包

```sh
tools/build --bundle --prebuilt auto --inputs ~/op13/inputs --output ~/op13/build
```

输出在 `~/op13/build/bundle-android-macos`，里面有 Apple 的文件和账户数据，只在自己的电脑上使用。用同一个输出目录再次运行，已完成的部分会复用。

| 参数 | 说明 |
| --- | --- |
| `--inputs` | 下载的文件和缓存，可以是空目录 |
| `--output` | 构建目录，必须在源码目录之外 |
| `--prebuilt auto` | 从与 `VERSION` 同号的 Release 下载预构建包。也可以写一个网址，或者放着这些文件的目录 |
| `--android-gib N` | 给 Android 留多少 GiB，至少 16。不写时留五分之二 |
| `--disk-sectors N` | 手机的扇区数（每扇区 4096 字节）。不写时从接在电脑上、处于 fastboot 的手机读取；已经装了 macOS 的，分区大小也从手机读取 |
| `--update-only` | 只打包升级要用的文件，输出 `update-android-macos`。用上次的输出目录，系统盘不重新组装 |
| `--recipe 文件` | 自己的账户、语言和地区，见下 |
| `--development` | 开发构建：打开没有认证的 USB root shell。不要用在日常使用的手机上 |

### 自己的账户、语言和地区

写一个 TOML 文件，用 `--recipe` 传入：

```toml
[settings]
user = "alice"
password = "change-me"
auto_login = true
language = "en"
locale = "en_DE"
time_zone = "Europe/Berlin"
```

给了这个文件，默认账户就不再使用。Wi‑Fi 的监管国家码取 `locale` 的地区部分。全部的键，以及怎样把自己的文件放进系统盘，见通用代码的[自定义账户与文件](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/BUILD.md#自定义账户与文件)。

### 预构建包

| 文件 | 内容 |
| --- | --- |
| `erhai-prebuilt-boot.tar.zst` | Stage 0、板级 UEFI、启动菜单 |
| `erhai-prebuilt-kernel.tar.zst` | 自编的 XNU 内核，各驱动未链接的目标文件 |
| `erhai-prebuilt-userland.tar.zst` | 图形驱动、命令行工具和系统服务 |
| `erhai-prebuilt-host-tools.tar.zst` | 组装系统盘用的 APFS 工具 |
| `installer.img` | 一加 13 的安装环境 |
| `prebuilt-manifest.json`、`PREBUILT-SHA256SUMS` | 每个组件的版本标识和校验值 |

使用前核对每个文件的 SHA-256，以及每个组件的版本标识是否等于从本地源码算出的值，不同就停止。这些包不含 Apple 的文件。它们只适用于一加 13，不能和平板的预构建包混用。

## 源码构建

主机要求、Apple SDK 和 KDK 的取得方法与平板相同，见通用代码的[源码构建](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/BUILD.md#源码构建)。准备好以后，去掉 `--prebuilt auto`：

```sh
tools/build --bundle --inputs /path/to/inputs --output /path/to/build
```

修改通用代码时，用 `--core` 指向自己的检出，不需要先改 `pins/`：

```sh
tools/build --bundle --core /path/to/onepluspad-2pro-macos --inputs /path/to/inputs --output /path/to/build
```

### 临时启动

不写存储，只在内存里试一次：

```sh
tools/build --desktop --inputs /path/to/inputs --output /path/to/build
fastboot boot /path/to/build/dodge-desktop.img
```

`dodge-desktop.img` 启动已经装在手机里的系统盘；不加 `--desktop` 得到的 `dodge-ram.img` 只启动内核，到寻找系统盘为止。日志在屏幕、USB 串口和一段复位后仍保留的内存里。两种镜像到时间自动复位，回到 fastboot。每个新镜像先这样试过，再装进手机。

## 发布附件

在完成源码构建的目录上生成 Release 的附件：

```sh
tools/build --dist /path/to/dist --inputs /path/to/inputs --output /path/to/build
```

## 检查

```sh
tools/pr-check
```

它用锁定的通用代码里的检查程序检查本仓的提交，并运行 `board/tests` 和各驱动的主机测试；不接触手机。贡献者、CI 和发版运行同一条命令。

## 更新通用代码

1. 把 `pins/core.lock.toml` 的 `commit` 改成通用代码里已经公开的提交。
2. 通用代码新增了板级参数或驱动的，按它的[为别的板构建](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/BUILD.md#为别的板构建)补进 `board/`。
3. 构建，在手机上过一遍屏幕、触摸、睡眠与唤醒、Wi‑Fi、声音、相机、视频和充电。
