<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# 安全说明

[English](SECURITY.en.md)

这是使用自编内核和驱动的开发移植，不能提供原厂 Apple 设备的安全保证。请勿在此系统保存敏感数据。

- Bootloader 必须解锁。启动镜像不建立 Apple 的硬件信任链，[板级参数](board/board.toml)使用开发启动策略（`lp-sip0`、`lp-sip1`），不能据此宣称完整的 SIP 或 Apple 安全启动保护。
- 系统开机自动登录安装时的账户，密码以可还原的形式保存在系统盘上。用了公开的默认账户的，装好后请用 `passwd` 改掉密码。构建输出里有账户数据和 Apple 的文件，不要分发。
- 没有 Apple 安全隔区（Secure Enclave）。钥匙串、SecureToken 和软件密钥都由内核里的软件实现，没有硬件隔离，也没有硬件防重放；不支持 FileVault、硬件绑定的通行密钥和 iCloud 高级数据保护。
- 系统分区只读和分区写入规则是防误写措施，不提供静态数据加密。拿到手机的人可以读出 macOS 分区里的数据。
- USB 网络和内核诊断控制台默认开启，USB root shell 默认关闭。只有用 `--development` 构建的系统才打开它，它没有认证，只连接可信的主机，日常使用的手机不要这样构建。
- 传感器校准取自本机的 `persist` 分区，只存在这台手机上。提交日志前请删去序列号和账户信息。

内核、钥匙包、信任缓存和各驱动接口的细节对两个项目相同，见通用代码的[安全说明](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/SECURITY.md)。

## 报告问题

请通过本仓库 GitHub 页面的私密漏洞报告（Security → Report a vulnerability）报告漏洞，不要在公开 issue 中附漏洞利用细节、凭据或设备私有数据。问题在通用代码里的，报告到[那边的同一处](https://github.com/yzddmr6/onepluspad-2pro-macos/security/advisories/new)；拿不准就报告到这里。不承诺响应时限。

报告应含受影响的源码提交、最小复现和影响范围；去掉账户、校准与密钥信息。修复可用后再协调公开细节。
