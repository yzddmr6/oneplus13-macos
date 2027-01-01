<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# Capabilities and figures

[简体中文](CAPABILITIES.md)

This page lists the supported formats, specifications and measured figures; the [front page](../README.en.md#status) has the overview of what is supported. The figures are from the Chinese OnePlus 13 with 24 GB and 1 TB.

[Overview](#overview) · [Power and scheduling](#power-and-scheduling) · [Processor, memory and storage](#processor-memory-and-storage) · [Graphics and compute](#graphics-and-compute) · [Video](#video) · [Display](#display) · [Sound and camera](#sound-and-camera) · [Input](#input) · [Connectivity](#connectivity) · [Charging and sleep](#charging-and-sleep)

## Overview

| Hardware | Coverage |
| --- | --- |
| CPU | 8 / 8 cores, every frequency level, up to 4.32 GHz |
| GPU | 14 / 14 frequency levels, 160–1100 MHz; Metal 3 and Metal 4 |
| Video decoding | 4 / 4 formats: H.264, HEVC, VP9, AV1 |
| Video encoding | 2 / 2 formats: H.264, HEVC |
| Display | 1440 × 3168, 120 Hz |
| Speakers, microphones | 2 / 2 speakers, two microphones |
| Cameras | 1 / 4: the front one; the three rear ones are not supported yet |
| Sensors | Ambient light, acceleration; the gyroscope and magnetometer are not offered to macOS |
| Deep sleep | The SoC's core power domain is off and the memory refreshes itself |

## Power and scheduling

| State | Figure |
| --- | --- |
| Idle with the display on, whole phone | About 1.8 W |
| All eight cores loaded for 12 minutes, the phone lying flat without extra cooling | About 94% of full speed in the third minute, then steady at about 86%; the SoC holds about 104 °C |

How tasks are placed, and how the CPU, the GPU and the memory change frequency and power off, is the shared code's: see its [Power and scheduling](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/CAPABILITIES.en.md#power-and-scheduling).

## Processor, memory and storage

| Item | Specification and figures |
| --- | --- |
| Integer throughput, one thread | about 470 million per second |
| Integer throughput, eight threads | about 3,230 million per second |
| Memory | 22.83 GB usable on the 24 GB model; memory compression and encrypted swap |
| Memory bandwidth, triad with eight threads | about 43 GB/s |
| Memory pages | 16 KiB for 64-bit programs, as on a Mac with Apple silicon |
| Storage, sequential read | About 4.4 GB/s (queue depth 8) |
| Storage, sequential write | About 3.9 GB/s (queue depth 8) |
| Storage, 4 KiB random read | About 143,000 per second (queue depth 32) |

## Graphics and compute

The GPU driver is [TurnipMetal](https://github.com/yzddmr6/TurnipMetal); its [architecture page](https://github.com/yzddmr6/TurnipMetal/blob/main/docs/ARCHITECTURE.md) describes the design, the supported features and the limits.

| Item | Support |
| --- | --- |
| Metal | Metal 3 and Metal 4; GPU families Apple 1–3, Mac 1–2, Common 1–3, Metal 4 |
| Geometry | Tessellation, object and mesh shaders, vertex amplification, variable rasterization rate |
| Ray tracing | In hardware: triangles, bounding boxes, multi-level instances, intersection functions and queries |
| Pixels | Tile shaders, imageblocks, raster order groups, programmable blending, 2 / 4 / 8× multisampling |
| Resources | Sparse heaps, buffers and textures, argument buffers, indirect command buffers; textures up to 16,384 × 16,384 |
| Other graphics interfaces | OpenGL, OpenCL; WebGL 2 and WebGPU in Safari |
| Compute frameworks | Core ML, MPSGraph, Metal Performance Shaders; PyTorch, MLX, llama.cpp |
| Memory for the GPU | 17 GiB in total and 14 GiB for one app on the 24 GB model |

| Measurement | Figure |
| --- | ---: |
| MotionMark 1.3.1 (Safari, browserbench.org) | 4,359 |
| Qwen3 0.6B in MLX (4-bit) | 74 tokens per second |
| Qwen3 4B in MLX (4-bit) | 15.6 tokens per second |

## Video

The hardware codec is behind the system's VideoToolbox, which Safari, Chrome, Firefox and the system's applications use directly.

| Format | Decode | Encode | Profiles | Largest size |
| --- | :---: | :---: | --- | --- |
| H.264 | ✅ | ✅ | Baseline, Main, High, 8-bit | 8192 × 4352 |
| HEVC, 8-bit | ✅ | ✅ | Main; decoding also Main Still Picture (HEIC photos) | 8192 × 4352 |
| HEVC, 10-bit | ✅ | ✅ | Main 10 | Decoding 8192 × 4352, encoding 4096 × 2176 |
| VP9, 8 and 10-bit | ✅ | — | Profiles 0 and 2 | 4096 × 2304 |
| AV1, 8 and 10-bit | ✅ | — | Main | 8192 × 4352 |

All of it is progressive 4:2:0 video. The SoC has no VP9 or AV1 encoder.

## Display

| Item | Specification and figures |
| --- | --- |
| Built-in display | 6.82 inches, 1440 × 3168, P3 wide colour, 120 Hz |
| Brightness | 2–798 nits |
| Scaling | Five HiDPI sizes: 720 × 1584, 630 × 1386, 540 × 1188, 450 × 990, 360 × 792 |
| Automatic adjustment | Automatic brightness, Night Shift, rotation in four directions |
| Pointer | Drawn by the display hardware; moving it does not redraw the desktop |
| External display | One, extended or mirrored; up to 5120 × 2880 at 60 Hz or 2560 × 1440 at 144 Hz uncompressed; Display Stream Compression (DSC) for more, such as 3840 × 2160 at 120 Hz; the desktop can have another size than the display's resolution |
| External display only | With an external display connected, the alert slider at the top turns off only the phone's display |

## Sound and camera

| Item | Specification and figures |
| --- | --- |
| Speakers | Two, 48 kHz stereo, with left and right following the rotation of the display; the stock algorithm in the audio DSP limits the output by the voice coils' temperature and excursion |
| Microphones | Two, 48 kHz stereo |
| Other sound devices | Digital USB headphones and sound cards, external displays, Bluetooth headphones |
| Camera | The front one, 30 frames per second, first frame about 0.3 seconds after it is opened |

## Input

| Item | Specification and figures |
| --- | --- |
| Touch screen | Multi-touch; scrolling, zooming and multi-finger gestures, on-screen keyboard |
| Buttons | The power button for sleep and wake, the volume buttons; a short press of the power button together with a volume button takes a screenshot |
| Alert slider | At the top it acts like the closed lid of a notebook |

## Connectivity

| Item | Specification and figures |
| --- | --- |
| Wi‑Fi | 802.11ax / ac / n, 2.4 GHz and 5 GHz, two spatial streams |
| Wi‑Fi security | Open, WPA2, WPA3, enterprise (802.1X), protected management frames |
| Bluetooth | Classic and Low Energy |
| USB-C | USB 3 host; display, peripherals and charging at the same time through a dock; supplies 5 V at 1.25 A |

## Charging and sleep

| Charger | How it charges |
| --- | --- |
| The phone's own SUPERVOOC, up to 100 W | Directly through the charge pumps, run by the stock charging firmware in the audio DSP |
| USB PD | 9 V, up to 3 A |
| QC | 9 V |
| A computer's USB port | The current the computer allows |

- **Battery protection**: voltage and current follow the cells' temperature; no charging when they are too cold or too hot; the full voltage falls with the number of cycles.
- **What wakes the phone**: the power button, connecting a charger, a scheduled time.
- **During sleep**: Wi‑Fi is off and reconnects after waking; Bluetooth keeps its pairings and connections.
