<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# Build

[简体中文](BUILD.md)

`tools/build` is the only entry point. It fetches the shared code at the commit in `pins/core.lock.toml` into `core/` under `--output` and builds with this repository's `board/`.

| Way | Needs | For |
| --- | --- | --- |
| Prebuilt parts, `--prebuilt auto` | x86_64 Linux, KVM | Installing and updating, see [Installation, updates and recovery](INSTALL.en.md) |
| From source | Also Docker, Apple's SDKs and KDK | Changing the code |

Both download the system files from Apple and assemble the system disk locally.

## Assembling the bundle

```sh
tools/build --bundle --prebuilt auto --inputs ~/op13/inputs --output ~/op13/build
```

The result is `~/op13/build/bundle-android-macos`. It contains Apple's files and account data; use it only on your own computer. Run the command again with the same output directory and the finished parts are reused.

| Option | Meaning |
| --- | --- |
| `--inputs` | Downloads and caches; may be an empty directory |
| `--output` | The build directory, outside the source directory |
| `--prebuilt auto` | Download the prebuilt parts of the release with the number in `VERSION`. A URL or a directory with these files also works |
| `--android-gib N` | How many GiB Android keeps, at least 16. The default is two fifths |
| `--disk-sectors N` | The phone's number of sectors (4096 bytes each). By default it is read from the phone connected in fastboot mode; if macOS is already installed, so are the partition sizes |
| `--update-only` | Package only what an update writes, as `update-android-macos`. With the output directory of last time, the system disk is not assembled again |
| `--recipe FILE` | Your own account, language and region, see below |
| `--development` | A development build: turns on a USB root shell without authentication. Not for a phone you use every day |

### Your own account, language and region

Write a TOML file and pass it with `--recipe`:

```toml
[settings]
user = "alice"
password = "change-me"
auto_login = true
language = "en"
locale = "en_DE"
time_zone = "Europe/Berlin"
```

With this file the default account is not used. Wi‑Fi takes its regulatory country from the region in `locale`. All keys, and how to put your own files on the system disk, are in the shared code's [Custom account and files](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/BUILD.en.md#custom-account-and-files).

### Prebuilt parts

| File | Contents |
| --- | --- |
| `erhai-prebuilt-boot.tar.zst` | Stage 0, the board's UEFI, the boot menu |
| `erhai-prebuilt-kernel.tar.zst` | The XNU kernel and the unlinked object files of the drivers |
| `erhai-prebuilt-userland.tar.zst` | The graphics driver, command-line tools and system services |
| `erhai-prebuilt-host-tools.tar.zst` | The APFS tools that assemble the system disk |
| `installer.img` | The OnePlus 13's installation environment |
| `prebuilt-manifest.json`, `PREBUILT-SHA256SUMS` | The version of every component, and the checksums |

Before use, every file's SHA-256 is checked, and every component's version must equal the one computed from the local source; otherwise the build stops. The parts contain none of Apple's files. They fit only the OnePlus 13 and cannot be mixed with the tablet's.

## Building from source

The host requirements and the way to get Apple's SDKs and KDK are the tablet's: see [Source build](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/BUILD.en.md#source-build) in the shared code. Then leave out `--prebuilt auto`:

```sh
tools/build --bundle --inputs /path/to/inputs --output /path/to/build
```

To change the shared code, point `--core` at your own checkout; `pins/` can stay as it is:

```sh
tools/build --bundle --core /path/to/onepluspad-2pro-macos --inputs /path/to/inputs --output /path/to/build
```

### Starting an image once

This runs in memory and does not write to the storage:

```sh
tools/build --desktop --inputs /path/to/inputs --output /path/to/build
fastboot boot /path/to/build/dodge-desktop.img
```

`dodge-desktop.img` starts the system disk already installed on the phone. `dodge-ram.img`, built without `--desktop`, starts only the kernel, up to the search for a system disk. The log is on the display, on the USB serial port and in memory that survives a reset. Both images reset by themselves after a while and return to fastboot. Try every new image this way before you install it.

## Release files

In a directory where a build from source has finished:

```sh
tools/build --dist /path/to/dist --inputs /path/to/inputs --output /path/to/build
```

## Checks

```sh
tools/pr-check
```

It runs the checker of the pinned shared code on this repository's commits, and the host tests in `board/tests` and beside the drivers. It does not touch the phone. Contributors, CI and releases run the same command.

## Updating the shared code

1. Set `commit` in `pins/core.lock.toml` to a commit that is public in the shared repository.
2. If the shared code has new board parameters or drivers, add them to `board/` as its [section on other boards](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/BUILD.en.md#building-for-another-board) describes.
3. Build, and go through display, touch, sleep and wake, Wi‑Fi, sound, camera, video and charging on the phone.
