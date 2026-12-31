<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# 参与开发

[English](CONTRIBUTING.en.md)

## 提到哪个仓库

| 改动或问题 | 仓库 |
| --- | --- |
| 只和一加 13 有关：板级参数、触摸屏、滑块、相机传感器、原厂固件、安装时的内存 Linux | 本仓 |
| 内核补丁、骁龙 8 至尊版的驱动、启动菜单、安装器、系统组装 | [onepluspad-2pro-macos](https://github.com/yzddmr6/onepluspad-2pro-macos) |
| Metal 与 Mesa 图形驱动 | [TurnipMetal](https://github.com/yzddmr6/TurnipMetal) |

拿不准就提到本仓。

## 规范

写法、提交说明、自审和检查以通用代码的 [CONTRIBUTING](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/CONTRIBUTING.md) 和它的[示例](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/contributing-examples.md)为准。提交前在本仓运行 `tools/pr-check`，它是同一个检查程序，每个拉取请求也会自动运行。跨模块或超过 300 行的改动，先开一个[设计提案](https://github.com/yzddmr6/oneplus13-macos/issues/new/choose)。

本仓只多三条：

- 拉取请求指向 `dev`。
- `board/board.toml` 的每个数值写明出处：设备树、更新包里的文件，或在哪台手机上读到。
- 通用代码的改动先合进它自己的仓库，再在这里更新 `pins/core.lock.toml`。

会写 `xbl`、`abl`、`tz`、`hyp`、`vbmeta`、`persist`、`modem` 等分区的改动不收。

用 AI 写代码的，让它先读 [AGENTS.md](AGENTS.md)。安全问题请按 [SECURITY](SECURITY.md) 私下报告，不要公开提交。
