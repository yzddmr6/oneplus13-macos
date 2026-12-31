<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# Architecture

[简体中文](ARCHITECTURE.md)

This page explains two things: how the two repositories divide the work, and where the OnePlus 13 differs from the tablet. The boot chain, the kernel collection, the system disk, the trust caches, the graphics and the installer work the same way on both devices; the shared code's [architecture page](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/ARCHITECTURE.en.md) describes them, and is called "the shared architecture" below.

## Two repositories

The OnePlus 13 and the OnePlus Pad 2 Pro use the same Snapdragon 8 Elite. There is one copy of the kernel patches, the SoC's drivers, the boot menu, the assembly of the system and the installer, in [onepluspad-2pro-macos](https://github.com/yzddmr6/onepluspad-2pro-macos). This repository holds only what belongs to the OnePlus 13 and copies none of the shared code.

| Directory | Contents |
| --- | --- |
| `board/board.toml` | Board parameters: memory, partitions, display, touch, buttons, power, charging, sound, sensors, temperatures. Every value names its source |
| `board/modules.toml` | Which drivers the kernel collection links and in what order, and where this repository's drivers, firmware and lock files are |
| `board/gop.toml`, `dodge.dts`, `uefi.patch` | The boot screen's buffer, the device tree for booting, the changes to the board's UEFI |
| `board/status-profile.json5` | What the menu bar application shows |
| `drivers/` | The touch screen, the alert slider, the front camera's sensor, the description of the GPU firmware |
| `boot/ram-linux/` | The installation environment: the Linux that runs in the phone's memory during an installation |
| `firmware/` | Stock firmware from the official full update package |
| `pins/` | The commit of the shared code; the source and checksum of every firmware file |
| `tools/build`, `tools/install` | The entry points for building and installing. They fetch the pinned shared code and give it this repository's `board/` |

The shared code generates everything that depends on the board from `board/`; it never asks whether the device is a phone. Data expresses what differs between boards with the same SoC: the phone's `board.toml` has no sections for a keyboard cover or a stylus, and `modules.toml` does not list their drivers. The names `Erhai` and `Sm8750` in the drivers are historical and do not mean that a driver is only for the tablet.

`pins/core.lock.toml` pins a full commit. Updating it gives the phone that commit's kernel, drivers and installer.

## Booting

```text
The phone's stock bootloader (unchanged)
└─▶ boot_a: Stage 0
     ├─▶ the stock Android kernel
     └─▶ the board's UEFI → the boot menu on macos_esp
          └─▶ DarwinLoader → XNU → the macOS desktop
```

The [boot chain](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/ARCHITECTURE.en.md#boot-chain) section of the shared architecture describes each part, the boot guard and the fallback to the previous version. On the phone:

- **The menu is used with the buttons.** The touch controller is not the tablet's, and the boot menu has no driver for it yet. The volume buttons move, the power button confirms.
- **The boot image carries no device tree.** The phone's bootloader uses its own from flash, and Stage 0 and the UEFI read the memory size and the reserved regions from it. The 12, 16 and 24 GB models need no separate adaptation.
- **Only slot A is supported.** The boot selector is in `boot_a`; slot B is left as it is.

## The installation environment

`fastboot boot` runs `installer.img` in the phone's memory without writing to its storage. It has two stages. The phone's bootloader starts an uploaded image on the device tree in flash and ignores the image's ramdisk, so the first stage is a small Linux with everything built into the kernel, which starts the second one on the memory map the bootloader reported. The second stage is the Linux kernel released with the shared code on the phone's device tree; it runs the installation service on the USB serial port.

`tools/install` on the computer decides what is written; the service only carries it out. Before the first byte is written, the installer checks the model, the unlocked state, the active slot, the stock partition table, the memory layout and the stock firmware in slot A, and backs up the partition table and the boot partitions. If anything does not match, it stops. The principles are in the shared architecture's [Installer safety design](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/ARCHITECTURE.en.md#installer-safety-design).

## Display

The phone's panel keeps the last frame itself (MIPI command mode). The display controller sends a new frame only when the picture changes, and the link rests while it does not. The tablet's panel has no such memory and is scanned all the time. These are two paths of one display driver, chosen by `[display.panel]` in `board.toml`.

The display controller powers off during system sleep and rebuilds the whole link in about 25–29 milliseconds on waking. An external display uses two other mixers and does not affect the phone's display.

## Sound

Each of the two speakers has a smart amplifier. The audio DSP runs the stock speaker protection: from the current and voltage the amplifiers report, it works out the voice coils' temperature and excursion, and lowers the output when they reach the limit. If the protection is not running, the driver lowers the highest volume and the speakers still work.

The four channels belong to the four corners of the display, so left and right follow the way you hold the phone.

## Power

The battery is two cells in series. The stock charging firmware in the audio DSP identifies the charger and runs the phone's own fast charging. The macOS driver sets the current limits by the cells' temperature and voltage and decides when the battery is full and when to charge again. The parameters come from the phone's device tree. A phone has one of two kinds of cells; where they differ, the stricter value is used.

## The alert slider

With the slider at the top, the system behaves like a notebook with its lid closed: on external power with an external display, only the phone's display turns off; otherwise the phone sleeps. Sliding it down opens the lid.

## Names

The OnePlus 13's code name is dodge; files and drivers use it. The tablet's is erhai.
