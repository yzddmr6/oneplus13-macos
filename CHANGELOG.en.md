<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# Changelog

[中文](CHANGELOG.md)

## 0.2.0

2027-01-01

This version fixes the garbled picture on 4K displays at high refresh rates, makes sleep more reliable, and installs on the newer ColorOS 16.0.10.501. The shared code is the latest after the 1.2.0 release for the OnePlus Pad 2 Pro: the on-screen keyboard appears where it should, password dialogs of applications accept the password, AirPods work as a microphone, and system calls and program starts are faster.

### External displays

- **4K at 120 Hz** is no longer garbled. After a start the display core ran at a frequency too low for 4K at high refresh rates; it now goes up while a display is connected, and back afterwards.
- **The desktop** can have another size than the display's resolution: sharp 2560 × 1440 on a 2K display, and six sharp sizes up to 3200 × 1800 on a 4K one.
- **Changing the display mode** keeps the picture whole, and full-screen programs are shown in every colour format.

### Charging and sleep

- **Sleep**: after some starts, every sleep was cancelled. Fixed.
- **SUPERVOOC chargers** are recognised when they are plugged in, also above 95% and at the charge limit, where they used to show as USB DCP. Neither this nor charging at 100 W has been tried with the original charger yet; reports are welcome.

### Menu bar

- The panel restarts into Android or fastboot, and has switches for auto-rotation, the on-screen keyboard and the flashlight; the refresh rate of the screen is now shown. The notes of 0.1.0 had switching systems from the menu bar, which was in fact missing.

### Installation and updates

- **ColorOS 16.0.10.501 is supported**; only 16.0.9.402 was accepted before.
- A partition table with partitions of your own can be updated as well.

### On-screen keyboard and input

- **The on-screen keyboard** appears when a finger taps where text can be typed, and not elsewhere; it now comes up in System Settings, in Edge's address bar and for renaming in Finder.
- **Password dialogs** of Passwords, System Settings and other programs accept the right login password.

### System and performance

Speculative memory accesses are switched on as on Apple's chips. The same phone, before and after:

| Measurement | 0.1.0 | 0.2.0 | Change |
| --- | ---: | ---: | ---: |
| First access to a memory page | 1,035 ns | 912 ns | 12% faster |
| Starting and ending a process | 1.75 ms | 1.58 ms | 10% faster |
| Opening, querying and closing a file | 9.9 µs | 9.4 µs | 6% faster |
| Going through the system's directories with `find` | 0.64 s | 0.56 s | 12% faster |

- Programs that assign work by processor cluster are no longer terminated, and what is written past the end of a mapped file no longer makes saving fail.
- **The graphics driver** is the released TurnipMetal 1.2.0, with faster matrix multiplication and large pictures; see its [changelog](https://github.com/yzddmr6/TurnipMetal/blob/main/CHANGELOG.en.md).

### Bluetooth, Wi‑Fi and camera

- **AirPods** work as a microphone.
- **Wi‑Fi** reconnects sooner after sleep, joins networks whose name ends in a space, and reports a refused join at once.
- **AirDrop** makes its link anew after changing the channel, and receives aggregated packets whole.
- The camera recovers by itself from a stuck bus, and is no longer reported as in use after a video call.

Who made the changes in the shared code is in the [changelog of the OnePlus Pad 2 Pro](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/dev/CHANGELOG.en.md) and its commits. To update, see [installation, updates and recovery](docs/INSTALL.en.md#updates); macOS keeps its files and settings.

## 0.1.0

2026-12-31

The first public release of native macOS on the OnePlus 13, a preview. macOS 27.3.1 runs directly on the phone's hardware beside the stock Android; with a display, a keyboard and a mouse it is a desktop computer. Read the [disclaimer](README.en.md#disclaimer) before you use it.

The kernel patches, the Snapdragon 8 Elite drivers, the boot menu and the installer are one code base with [native macOS on the OnePlus Pad 2 Pro](https://github.com/yzddmr6/onepluspad-2pro-macos), so the phone starts with most of what the tablet can do.

### Highlights

- **A desktop computer**: a display over USB‑C, directly or through a dock, with keyboard, mouse, flash drives, wired network and charging at the same time. With the alert slider at the top, the phone's screen turns off and the external display stays.
- **Flagship performance**: all eight cores, up to 4.32 GHz, still at about 86% of full speed after 12 minutes of full load.
- **Complete graphics**: the driver is [TurnipMetal](https://github.com/yzddmr6/TurnipMetal), with Metal 4, hardware ray tracing and mesh shaders; OpenGL, OpenCL and WebGPU run on the GPU as well.
- **Local language models**: up to 24 GB of memory, about 22.8 GB of it available to macOS. MLX runs Qwen3 4B, quantized to 4 bits, at about 15 tokens a second.
- **Complete macOS**: sign in to an Apple Account, use the App Store, iCloud and push notifications, and run arm64 apps.
- **Beside Android**: the stock Android stays, one restart away, and the factory partitions can be restored.

### Status, compared with the tablet

The phone matches the tablet in the system, performance, graphics, video, external displays, Bluetooth, USB devices and sleep. They differ in these:

- **The phone has more**: up to 24 GB of memory, charging at up to 100 W, 2.4 GHz Wi‑Fi, and an alert slider that turns the phone's screen off.
- **The phone still lacks**: the rear cameras, True Tone, direct charging with PPS chargers, installation from its own screen, and Ubuntu beside macOS.
- **Only on the tablet**: the stylus, the keyboard cover and its trackpad, and the 90 Hz and 144 Hz display.

✅ supported　🟡 partly supported　❌ not supported yet. The last column compares with the OnePlus Pad 2 Pro.

**System and performance**

| Status | Feature | OnePlus 13 | The tablet |
| :---: | --- | --- | --- |
| ✅ | System | macOS 27.3.1 (26C91), starts straight to the desktop | The same |
| ✅ | Processor | All eight cores; slows down by itself when too hot | The same |
| ✅ | Memory | 12, 16 or 24 GB; about 22.8 GB available of 24 GB | Up to 16 GB |
| ✅ | Storage | Installed on the internal storage, data kept across restarts | The same |
| ✅ | Apple Account | App Store, push notifications, Calendar, Find My, iCloud Drive | The same |
| ✅ | Several systems | Beside Android; switch from the boot menu, the menu bar or with `boot-switch` | Can also have Ubuntu |
| ❌ | System updates over the air, FileVault, x86 apps | Not supported yet | Not supported either |

**Graphics, video and displays**

| Status | Feature | OnePlus 13 | The tablet |
| :---: | --- | --- | --- |
| ✅ | Graphics | Adreno 830; Metal 4, ray tracing, mesh shaders, OpenGL, OpenCL, WebGPU | The same |
| ✅ | Machine learning | PyTorch, MLX and llama.cpp on the GPU | The same |
| ✅ | Video | Hardware decoding of H.264, HEVC, VP9 and AV1, hardware encoding of H.264 and HEVC | The same |
| ✅ | Built-in display | 6.82 inches, 1440 × 3168, 120 Hz; five scaled sizes, automatic brightness, automatic rotation in four directions | Also 90 and 144 Hz and True Tone |
| ✅ | External display | Up to 5K at 60 Hz, 4K at 120 Hz or 1440p at 144 Hz, with DSC; extended or mirrored | The same |
| ✅ | External display only | Push the alert slider to the top | Close the keyboard cover |

**Input, sound and cameras**

| Status | Feature | OnePlus 13 | The tablet |
| :---: | --- | --- | --- |
| ✅ | Touchscreen | Multi-touch, on-screen keyboard | The same |
| ✅ | Buttons | The power key sleeps and wakes, volume keys, both together take a screenshot | The same |
| ✅ | Speakers and microphones | Two speakers protected by the manufacturer's algorithm in the audio DSP; two microphones | Six speakers |
| 🟡 | Cameras | The front camera, for video calls; the three rear cameras are not supported yet | One front and one rear, both supported |
| ✅ | Torch | `erhai-torch on` and `erhai-torch off` in Terminal | The same |

**Connections and power**

| Status | Feature | OnePlus 13 | The tablet |
| :---: | --- | --- | --- |
| ✅ | Wi‑Fi | 2.4 GHz and 5 GHz; WPA2, WPA3 and enterprise networks | 5 GHz |
| ✅ | Bluetooth | Classic Bluetooth and Bluetooth Low Energy | The same |
| ✅ | USB‑C devices | USB 3; keyboards, mice, flash drives, wired network and docks, and power for a device | The same |
| ✅ | Charging | Up to 100 W with the phone's own charger; 9 V from USB PD and QC chargers | Up to 80 W, and direct charging with PPS |
| ✅ | Sleep | Deep sleep; the power key, a charger and a scheduled time wake it | The keyboard cover wakes it too |
| ❌ | Cellular network | Use Android for calls, messages and mobile data | — |
| ❌ | Fingerprint reader, NFC, infrared, vibration, wireless charging | Not supported yet | — |

### Measured performance

The OnePlus 13 has 24 GB and 1 TB; the tablet's figures are from its [capabilities and figures](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/CAPABILITIES.en.md).

| Item | OnePlus 13 | OnePlus Pad 2 Pro |
| --- | ---: | ---: |
| Integer throughput, one thread (million operations a second) | About 470 | 470.8 |
| Integer throughput, eight threads (million operations a second) | About 3,230 | 3,214 |
| Memory bandwidth, eight-thread triad | About 43 GB/s | 45.4 GB/s |
| Storage, sequential read (queue depth 8) | About 4.4 GB/s | About 4.35 GB/s |
| Storage, 4 KiB random read (queue depth 32) | About 143,000 a second | About 107,000 a second |
| MotionMark 1.3.1 (Safari) | 4,359 | About 4,500 |
| MLX with Qwen3 0.6B (4-bit) | 74 tokens a second | 75 tokens a second |
| Idle with the display on, whole device | About 1.8 W | About 2 W |

More specifications and figures are in [Capabilities and figures](docs/CAPABILITIES.en.md).

### Installation

- For the Chinese OnePlus 13 (PJZ110) with ColorOS 16.0.9.402 and an unlocked bootloader.
- Two commands on an x86_64 Linux computer, without compiling and without an Apple account. The tablet can be installed from its own screen; the phone cannot yet.
- The installer checks the phone's model and stock firmware and backs up the partition table and boot partitions to the computer before it writes anything. Updates keep the files and settings of macOS.
- Installing erases all user data of Android. The steps are in [Install, update and restore](docs/INSTALL.en.md).
