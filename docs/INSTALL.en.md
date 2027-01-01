<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# Installation, updates and recovery

[中文](INSTALL.md)

The installation runs on a computer: `tools/build` assembles the installation package and `tools/install` writes it to the phone over USB. Nothing is compiled.

> [!CAUTION]
> The installation erases all user data of Android on the phone. The installer backs up the partition table and the boot partitions, not your files.

## Preparation

### The phone

| Item | Requirement |
| --- | --- |
| Model | Chinese OnePlus 13 (PJZ110), any memory and storage size. The installer refuses models of other regions |
| Bootloader | Unlocked. Unlocking erases the phone; this project does not explain how to do it |
| System | ColorOS 16.0.9.402 or 16.0.10.501 |
| Active slot | A. `fastboot getvar current-slot` prints `a` |

If the system version differs, or the active slot is B, as on many phones that took a system update, install the official full package of 16.0.9.402 or 16.0.10.501 in Android under Settings → Software update → Local install. The system is written to the other slot and starts from it. Then check the active slot again.

> [!WARNING]
> Do not switch the active slot with `fastboot --set-active`, and do not flash single partitions such as `modem`, `tz` or `abl`. The other slot may hold older firmware. Below the phone's anti-rollback version, the phone no longer starts and cannot be repaired at home. Do not update to ColorOS 17 either.

Before it writes, the installer checks the model, the active slot and the version of the stock firmware. If any of them is wrong it stops and writes nothing to the phone.

### The computer

| Item | Requirement |
| --- | --- |
| System | x86_64 Linux; your user can read and write `/dev/kvm` (group `kvm`) |
| Python | 3.12 or later |
| Programs | On Ubuntu 24.04, the command below. `tools/build` lists what is missing before it starts |
| Space | 60 GiB on ext4, XFS or Btrfs |
| Network | About 13 GiB of system files from Apple and 110 MiB from this repository's release |

```sh
sudo apt install git tar cpio dpkg zstd file busybox-static qemu-system-x86 mtools python3-cryptography liblzfse1 fastboot adb
```

If you have no access to `/dev/kvm`, run `sudo usermod -aG kvm $USER`, log out and log in again.

The examples below keep the downloads, the result and the backup in `~/op13`.

| Directory | Use |
| --- | --- |
| `~/op13/inputs` | Downloads, used again by later updates |
| `~/op13/build` | The installation package. It contains Apple's files: use it on your own computer and do not distribute it |
| `~/op13/install-1` | The backup of the first installation. **Keep it**: restoring Android needs it |

### Entering fastboot

- From Android: turn on USB debugging and run `adb reboot bootloader` on the computer.
- From macOS: run `sudo boot-switch next fastboot`, which restarts the phone, or hold a volume key at startup to open the boot menu and choose `Fastboot`.
- When nothing responds: hold the power and volume up keys until the screen goes black, then at once hold volume up, volume down and power.

## Installation

1. Get the code:

   ```sh
   git clone https://github.com/yzddmr6/oneplus13-macos.git && cd oneplus13-macos
   ```

2. Put the phone in fastboot, connect it to the computer, and assemble the package. This reads the storage size from the phone and writes nothing to it:

   ```sh
   tools/build --bundle --prebuilt auto --inputs ~/op13/inputs --output ~/op13/build
   ```

   Android keeps two fifths of the storage and macOS gets the rest. To choose the size yourself, add `--android-gib N`, at least 16.

3. Read the plan. The phone starts an installation environment in memory, and the installer reads the partition table and lists what it would write. Nothing is written:

   ```sh
   tools/install --bundle ~/op13/build/bundle-android-macos --work ~/op13/install-1
   ```

4. Run the same command again with `--erase-android` at the end. Leave the cable in. The phone starts macOS when it is done.

If the connection breaks, do not restart the phone. Connect it again and run the command with `tools/install resume` in place of `tools/install`.

The default administrator is `erhai` with the password `yzddmr6`; change it after the first login. To set the account, language and region before the installation, see [Build](BUILD.en.md#your-own-account-language-and-region).

### Which partitions are written

| Partition | During the installation |
| --- | --- |
| `userdata` | Made smaller and erased |
| `macos_esp`, `macos_nvram`, `macos` | Created |
| `boot_a` | Replaced by the boot selector, after a backup |
| All others, including the stock bootloader and firmware, the Android system, `vbmeta`, `persist`, `modem` and slot B | Not written |

## Afterwards

- Hold a volume key at startup to open the boot menu and choose Android, macOS or Fastboot.
- `sudo boot-switch next android` in macOS restarts the phone into Android.
- **Do not take Android system updates.** They replace the boot partition and the low-level firmware. Turn off "Automatic system updates" in Android's developer options.

## Updates

An update keeps the files and settings of macOS and leaves Android alone. Put the phone in fastboot and connect it. Use the `--inputs` and `--output` of last time, so that the downloads and the system disk are reused:

```sh
git pull
tools/build --bundle --update-only --prebuilt auto --inputs ~/op13/inputs --output ~/op13/build
tools/install update --bundle ~/op13/build/update-android-macos --work ~/op13/update-1
```

The last command prints the plan; add `--execute` to carry it out. If the new version does not start, the boot menu returns to the previous one by itself.

## Restoring Android

```sh
tools/install restore-android --bundle ~/op13/build/bundle-android-macos --backup ~/op13/install-1/backup
```

It prints the plan; add `--erase-android` to carry it out. It restores the original partition table and boot partitions and erases the user data of macOS and Android.

## When something goes wrong

| What you see | What to do |
| --- | --- |
| Only active slot A is supported, or the stock firmware is not of one version | Install the official full package as described under [The phone](#the-phone). Do not switch slots by hand |
| The USB rule is missing | Run the two commands it prints and start again |
| `fastboot devices` prints nothing | Try another cable or USB port |
| The phone does not respond | Follow the last point of [Entering fastboot](#entering-fastboot), then install again or restore. The stock bootloader is unchanged, so fastboot remains available |
| Sound, battery status or charging does not work | The stock firmware is not of one version: as in the first row |
