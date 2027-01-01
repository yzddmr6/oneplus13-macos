<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# AI 助手安装流程

[English](AGENT-INSTALL.en.md)

本页写给帮用户在一加 13（PJZ110）上安装、升级或还原的 AI 助手。这里只给决策顺序：每一步先判断什么、运行哪条命令、看到什么算成功。说明和出错处理在[安装、升级与恢复](INSTALL.md)。

## 做法

- **先预览，再执行**：安装和还原先不带 `--erase-android` 运行，升级先不带 `--execute` 运行。把计划给用户看，得到明确同意后再加参数。
- **长命令留日志、放后台、等到结束**：加 `2>&1 | tee <日志文件>`，用一条阻塞的命令等它结束。不要中途打断，写盘中断后要用 `tools/install resume` 接着装。
- **只用文档里的命令**：分区只由 `tools/install` 改。备份目录 `--work` 只增不删。
- **不要做的事**：
  - 不要运行 `fastboot --set-active`、`fastboot flash`、`fastboot erase`，也不要建议用户运行；唯一的例外是已经装好 macOS 的手机[切回 A 槽](FAQ.md#装好以后开机停在-fastboot或者没有启动菜单直接进了-android)。另一个槽里的旧固件可能低于防回滚版本，切过去手机就无法启动，也没有办法在家里修复；
  - 不要降级或升级 ColorOS 来“试一试”，尤其不要装 ColorOS 17；
  - 不要回锁 Bootloader；
  - 不要给日常使用的手机加 `--development`；
  - 不要上传或分享组装出的安装包和备份。
- **安装器拒绝就停下**：它写盘前核对型号、活动槽、分区和原厂固件。不要修改代码或数据去绕过核对。

## 第 0 步：问清楚

1. **要做什么**：安装、升级、继续中断的安装，还是还原 Android。
2. **型号和系统版本**：必须是国行 PJZ110，ColorOS 16.0.9.402 或 16.0.10.501。
3. **Android 留多大**：默认五分之二，至少 16 GiB。
4. **账户、语言和地区**：默认是公开的账户、简体中文和中国的 Wi‑Fi 规定。要换的，先按[构建](BUILD.md#自己的账户语言和地区)写一个文件，组装时加 `--recipe`。
5. **装过本项目的**：当时的 `--work` 目录在哪。还原 Android 要用里面的 `backup`。
6. **确认清盘**：安装会清空 Android 的用户数据，还原会清空 macOS 和 Android 的用户数据。用户明确同意后才执行。

## 第 1 步：检查电脑和手机

```sh
python3 --version
ls -l /dev/kvm
id -nG
fastboot --version
cat VERSION
```

要求 Python 3.12 或更新，`/dev/kvm` 存在且当前用户在 `kvm` 组里，`VERSION` 等于 Release 页面的最新版本。需要 `sudo` 的命令交给用户运行。

让用户把手机充到一半以上，[进入 fastboot](INSTALL.md#进入-fastboot) 并接上电脑：

```sh
fastboot devices
fastboot getvar product 2>&1
fastboot getvar is-userspace 2>&1
fastboot getvar current-slot 2>&1
fastboot getvar unlocked 2>&1
```

| 看到 | 判断 | 下一步 |
| --- | --- | --- |
| `is-userspace: no`、`current-slot: a`、`unlocked: yes` | 可以继续 | 第 2 步 |
| `is-userspace: yes` | 在 fastbootd | `fastboot reboot bootloader`，重新检查 |
| `current-slot: b` | 活动槽是 B | 按[手机](INSTALL.md#手机)的说明在 Android 里本地安装官方完整包 |
| `unlocked: no` | 没有解锁 | 请用户自己解锁，这会清空手机 |
| 没有输出 | 不在 fastboot，或线有问题 | 请用户重新进入 fastboot，或换一根线 |

## 第 2 步：组装安装包

手机停在 fastboot，运行：

```sh
tools/build --bundle --prebuilt auto --inputs ~/op13/inputs --output ~/op13/build 2>&1 | tee ~/op13/build.log
```

要下载约 13 GiB，再组装系统盘，期间可能很久没有新行。成功的标志是 `Bundle: <路径>`。失败时先看最后一行 `==>`，修好后用同一条命令重跑，已完成的部分会复用。

## 第 3 步：执行

| 要做的事 | 预览 | 执行时加 |
| --- | --- | --- |
| 安装 | `tools/install --bundle ~/op13/build/bundle-android-macos --work ~/op13/install-1` | `--erase-android` |
| 升级 | `tools/install update --bundle ~/op13/build/update-android-macos --work ~/op13/update-1`，安装包用 `--update-only` 组装 | `--execute` |
| 继续中断的安装 | `tools/install resume`，其余参数和原来相同 | `--erase-android` |
| 还原 Android | `tools/install restore-android --bundle ~/op13/build/bundle-android-macos --backup ~/op13/install-1/backup` | `--erase-android` |

每次用一个新的 `--work` 目录。预览里要核对的：分区表里 `userdata` 和 `macos` 的大小符合用户的选择，写入清单里只有 `userdata`、`macos_esp`、`macos_nvram`、`macos` 和 `boot_a`。

安装和升级都会先临时启动一次新系统，成功后才写 `boot_a`。手机重启一两次是正常的，不要拔线。

## 第 4 步：装好以后

请用户在“终端”里运行 `sw_vers`，确认 `27.3.1` 和 `26C91`，再用 `passwd` 改掉默认密码。提醒用户：

- 长期保留 `--work` 目录；
- 不要接收 Android 的系统更新，在开发者选项里关闭“自动系统更新”。
