<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
<div align="center">

# Native macOS on the OnePlus 13

**Your next Mac mini doesn't have to be a Mac mini**

The OnePlus 13 runs macOS directly: with a display, a keyboard and a mouse it is a desktop computer; in your hand it is a 6.82-inch 2K touchscreen. All eight cores of the Snapdragon 8 Elite and up to 24 GB of memory.

Not a virtual machine, a remote desktop or an emulator: the macOS kernel runs directly on the phone's hardware.

[![release](https://img.shields.io/github/v/release/yzddmr6/oneplus13-macos?include_prereleases&label=release&color=orange)](https://github.com/yzddmr6/oneplus13-macos/releases) ![macOS](https://img.shields.io/badge/macOS-27.3.1-lightgrey) [![license](https://img.shields.io/badge/license-BSD--2--Clause--Patent-blue)](LICENSES/)

[Highlights](#highlights) · [Screenshots](#screenshots) · [Tech specs](#tech-specs) · [Status](#status) · [Install](#install) · [FAQ](#faq) · [How it works](#how-it-works) · [Sponsor](#sponsor) · [Changelog](CHANGELOG.en.md) · [中文](README.md)

<a href="docs/images/desktop.en.jpg"><img src="docs/images/phone.en.jpg" alt="macOS on the OnePlus 13, showing About This Mac" width="100%"></a>

<sub>The screen is a capture from the device, the body is an illustration · <a href="docs/images/desktop.en.jpg">full size</a> (3168 × 1440)</sub>

</div>

> Installing erases all data of Android on the phone; back it up first and read the [disclaimer](#disclaimer) at the end.

Supports the **Chinese OnePlus 13** (PJZ110) with 12, 16 or 24 GB of memory and 256 GB, 512 GB or 1 TB of storage.

This project is built on [native macOS for the OnePlus Pad 2 Pro](https://github.com/yzddmr6/onepluspad-2pro-macos): the kernel patches, the drivers of the chip, the boot menu and the installer are one shared code base, in [yzddmr6/onepluspad-2pro-macos](https://github.com/yzddmr6/onepluspad-2pro-macos). This repository is the part that belongs to the OnePlus 13.

## Highlights

- **A desktop computer**: a display over USB-C, directly or through a dock, with keyboard, mouse, wired network and charging at the same time; push the alert slider to the top, and the phone's screen turns off while the external display stays.
- **Flagship performance**: Snapdragon 8 Elite, eight cores up to 4.32 GHz, still at about 86% of full speed after 12 minutes of full load; the GPU runs on this project's own driver, [TurnipMetal](https://github.com/yzddmr6/TurnipMetal), with Metal 4, hardware ray tracing and mesh shaders.
- **Large memory**: up to 24 GB, about 22.8 GB of it available to macOS, for running large models locally.
- **Native execution**: the XNU kernel drives the hardware directly, with no virtualization layer.
- **Touch in your hand**: a 6.82-inch 1440 × 3168 touchscreen at 120 Hz, with automatic rotation and automatic brightness.
- **Fast charging and sleep**: 100 W with the phone's own charger; the power key, a charger and a scheduled time wake the phone.
- **Beside Android**: the stock Android stays; switch from the boot menu or with `boot-switch`, and restore the factory partitions at any time.
- **Complete macOS**: sign in to an Apple Account and use the App Store, iCloud and push notifications; runs arm64 apps, including ad-hoc signed ones.
- **Fully open source**: kernel patches, drivers and toolchain are all open source; dependencies are pinned by version and checksum, and the whole system builds from source.

## Screenshots

All captured on the phone; click one to enlarge it.

| Local language models | Safari |
| :---: | :---: |
| <a href="docs/images/llm.en.jpg"><img src="docs/images/llm.en.jpg" alt="A language model running with MLX in Terminal" width="400"></a><br>Language models run locally with MLX, on the GPU | <a href="docs/images/safari.en.jpg"><img src="docs/images/safari.en.jpg" alt="Apple's website in Safari" width="400"></a><br>GPU-accelerated pages, scrolling at 120 Hz |
| **App Store** | **Benchmark** |
| <a href="docs/images/app-store.en.jpg"><img src="docs/images/app-store.en.jpg" alt="App Store" width="400"></a><br>Mac apps downloaded and updated directly | <a href="docs/images/benchmark.en.jpg"><img src="docs/images/benchmark.en.jpg" alt="GPU benchmark" width="400"></a><br>MotionMark in Safari, accelerated by the Adreno 830 |

## Tech specs

| Item | Specifications |
| --- | --- |
| **System** | macOS 27.3.1, with the XNU kernel running directly on the hardware |
| **Processor** | Snapdragon 8 Elite, all eight cores, up to 4.32 GHz; about 86% of full speed after 12 minutes of full load on all eight |
| **Graphics and compute** | Adreno 830, up to 1100 MHz; Metal 4, hardware ray tracing and mesh shaders; OpenGL, OpenCL, WebGPU, PyTorch, MLX and llama.cpp run on the GPU as well |
| **Memory and storage** | 12, 16 or 24 GB of memory; about 4.4 GB/s sequential read and 3.9 GB/s write on the internal storage |
| **Built-in display** | 6.82 inches, 1440 × 3168, 120 Hz, P3 wide colour; HiDPI scaling |
| **External display** | Over USB-C directly or through a dock, up to 5K at 60 Hz, 4K at 120 Hz or 1440p at 144 Hz, with Display Stream Compression (DSC) |
| **Video** | Hardware decoding of H.264, HEVC, VP9 and AV1, hardware encoding of H.264 and HEVC |
| **Sound and camera** | Two speakers, two microphones, front camera |
| **Connections** | 2.4 GHz and 5 GHz Wi-Fi, Bluetooth, USB 3 and docks |
| **Power** | 100 W with the phone's own charger; deep sleep; about 1.8 W for the whole phone when idle with the display on |

## Status

✅ supported　🟡 partly supported　❌ not supported yet　·　the [changelog](CHANGELOG.en.md#010) compares each with the OnePlus Pad 2 Pro

| Status | Feature | Details |
| :---: | --- | --- |
| ✅ | System | macOS 27.3.1 (26C91), starts straight to the desktop |
| ✅ | Performance | All eight CPU cores, about 86% of full speed after 12 minutes of full load; slows down by itself when too hot |
| ✅ | Storage | On the internal storage; data survives restarts |
| ✅ | Dual boot | Beside the stock Android; switch from the boot menu, the menu bar or `boot-switch` |
| ✅ | Apple Account and iCloud | App Store, push notifications, Calendar, Find My, iCloud Drive; no Advanced Data Protection, which needs Apple's secure hardware |
| ✅ | Built-in display | 120 Hz, HiDPI scaling, brightness, automatic brightness and automatic rotation |
| ✅ | External display | Over USB-C directly or through a dock, extended or mirrored, with sound; push the slider to the top to use only the external display |
| ✅ | Graphics and machine learning | Metal 4, OpenGL, OpenCL, WebGPU; PyTorch, MLX and llama.cpp use the GPU |
| ✅ | Video | H.264, HEVC, VP9 and AV1 hardware decoding; H.264 and HEVC hardware encoding |
| ✅ | Touchscreen and buttons | Multi-touch and on-screen keyboard; the power key sleeps and wakes, volume keys |
| ✅ | Sound | Two speakers and two microphones; the manufacturer's algorithm in the audio DSP protects the speakers |
| ✅ | Wi-Fi and Bluetooth | 2.4 GHz and 5 GHz from the system's menu; classic Bluetooth and Bluetooth Low Energy |
| ✅ | USB-C devices | Keyboards, mice, flash drives, wired network and docks; the phone can power a device |
| ✅ | Charging | 100 W with the phone's own charger; USB PD and ordinary chargers |
| ✅ | Sleep | The power key, a charger and a scheduled time wake the phone |
| ✅ | Torch | A switch in the menu bar, or `erhai-torch on` and `erhai-torch off` in Terminal |
| 🟡 | Camera | The front camera, for video calls; not the rear cameras yet |
| ❌ | Cellular network | Use Android for calls, messages and mobile data |
| ❌ | Fingerprint reader, NFC, infrared, vibration, wireless charging | Not supported yet |
| ❌ | Online system updates, FileVault, x86 apps | Not supported yet |

## Install

### Preparation

- A Chinese OnePlus 13 (PJZ110) with an unlocked bootloader, on ColorOS 16.0.9.402 or 16.0.10.501, with slot A active
- An x86_64 Linux computer that can use KVM, with 60 GiB of free space, and a USB-C data cable
- A network connection: about 13 GiB of system files come from Apple's servers; no Apple Account is needed

> Installing **erases all user data of Android**. If the version differs or slot B is active, install the official full package of 16.0.9.402 or 16.0.10.501 locally in Android; do not switch the active slot by command and do not flash single partitions. Do not take Android system updates afterwards.

### Steps

1. **Get the code**

   ```sh
   git clone https://github.com/yzddmr6/oneplus13-macos.git && cd oneplus13-macos
   ```

2. **Assemble the package**: put the phone in fastboot and connect it to the computer. This reads the phone's storage size, downloads the prebuilt archives and Apple's system files, and assembles them on the computer. Nothing is compiled and nothing is written to the phone.

   ```sh
   tools/build --bundle --prebuilt auto --inputs ~/op13/inputs --output ~/op13/build
   ```

3. **Install**: read the plan first; this writes nothing to the phone.

   ```sh
   tools/install --bundle ~/op13/build/bundle-android-macos --work ~/op13/install-1
   ```

   Then run the same command with `--erase-android` at the end. The installer first backs up the partition table and the boot partitions to `--work`; keep that directory. When it is done, the phone starts macOS.

Updates, the sizes of Android and macOS, and restoring Android are in [Installation, updates and recovery](docs/INSTALL.en.md).

## FAQ

- [Which phones are supported](docs/FAQ.en.md#which-phones-are-supported)
- [Does it erase my data, and can I go back to Android](docs/FAQ.en.md#does-it-erase-my-data-and-can-i-go-back-to-android)
- [Can I install from Windows or a Mac](docs/FAQ.en.md#can-i-install-from-windows-or-a-mac)
- [Can I take Android system updates afterwards](docs/FAQ.en.md#can-i-take-android-system-updates-afterwards)
- [Can it stay plugged in as a desktop computer](docs/FAQ.en.md#can-it-stay-plugged-in-as-a-desktop-computer)
- [Why is there no system image to download](docs/FAQ.en.md#why-is-there-no-system-image-to-download)
- [What if an installation goes wrong](docs/FAQ.en.md#what-if-an-installation-goes-wrong)
- [How do I collect logs](docs/FAQ.en.md#how-do-i-collect-logs)

## How it works

The stock bootloader is not modified. `boot_a` holds a selector that starts Android, or the boot menu and macOS; XNU runs directly on the phone, with the Apple kernel extensions that are kept and this project's drivers.

The kernel patches, the Snapdragon 8 Elite drivers, the boot menu and the installer come from [onepluspad-2pro-macos](https://github.com/yzddmr6/onepluspad-2pro-macos), at the commit in `pins/core.lock.toml`. This repository holds what belongs to the OnePlus 13:

| Directory | Contents |
| --- | --- |
| `board/` | Board parameters, each value with its source |
| `drivers/` | The drivers of the touch screen, the alert slider and the front camera |
| `boot/ram-linux/` | The Linux that runs in memory during the installation |
| `firmware/`, `pins/` | Stock firmware from the official update package, with its sources and checksums |

How the two repositories divide the work, and where the phone differs from the tablet, is in [Architecture](docs/ARCHITECTURE.en.md); building from source in [Build](docs/BUILD.en.md); every specification and measured figure in [Capabilities and figures](docs/CAPABILITIES.en.md). To take part, start with [Contributing](CONTRIBUTING.en.md).

## Sponsor

Porting macOS to a new mobile platform means implementing kernel patches and device drivers from scratch and debugging them repeatedly on real hardware, which takes substantial effort. This project is developed and maintained independently by its author. If it is useful to you, a donation helps accelerate its development. Entirely voluntary; thank you for your support.

Thank you to everyone who has donated; see the [sponsor list](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/SPONSORS.md).

<div align="center">
<table>
<tr><th>WeChat tip</th><th>WeChat official account: 熵减矩阵</th></tr>
<tr>
<td align="center"><img src="docs/images/sponsor-wechat.png" height="260" alt="WeChat tip code"></td>
<td align="center"><img src="docs/images/wechat-official-account.png" height="260" alt="WeChat official account: 熵减矩阵"></td>
</tr>
</table>
</div>

## Acknowledgements

This project uses code, designs or hardware data from UniXNU, Leo Zhang's UniXNU-xiaomipad8pro, Droid-VM, Mesa (Turnip), nixos-android-devices, OnePlusOSS and several community ports to the OnePlus 13. Sources and licences in full are in [NOTICE](NOTICE).

## License

Original code is BSD-2-Clause-Patent; the SPDX identifier in each file is authoritative and full texts are in [LICENSES/](LICENSES/). Third-party sources and the bundled stock firmware are described in [NOTICE](NOTICE). This repository publishes source and prebuilt archives without Apple files; the packages you assemble locally contain Apple files and must not be distributed.

## Disclaimer

<details>
<summary>By downloading, building, installing or using this project you confirm that you have read and agree to these terms (click to expand)</summary>

- This project is provided "as is", without warranty of any kind, express or implied, including but not limited to the warranties of merchantability, fitness for a particular purpose and non-infringement.
- Unlocking the bootloader, repartitioning and installing a third-party system carry risks, including total data loss, an unbootable phone, a void warranty or other damage. Decide for yourself whether you accept these risks, and back up before installing.
- In no event shall the authors or contributors be liable for any direct or indirect damage arising from installing or using this project, and no after-sales support is provided.
- If you do not agree with these terms, do not install.
- This project is not affiliated with or endorsed by Apple, Qualcomm or OnePlus. macOS is a trademark of Apple Inc. This repository neither contains nor distributes Apple binaries or macOS system files; you obtain the system files from Apple locally, must comply with Apple's software license agreements when using them, and are responsible for confirming that you do.

</details>
