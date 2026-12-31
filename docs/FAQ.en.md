<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# Frequently asked questions

[简体中文](FAQ.md)

## Which phones are supported

The Chinese OnePlus 13 (PJZ110) with 12, 16 or 24 GB of memory and 256 GB, 512 GB or 1 TB of storage. It was tested on a phone with 24 GB and 1 TB; the memory maps and partitions of the others follow the same rules and were checked on a computer.

Models of other regions, the OnePlus 13T and the 13R are not supported. The installer checks the model and stops without writing to a phone that is not a PJZ110.

## Does it erase my data, and can I go back to Android

The installation erases all user data of Android; back it up first. The stock Android system itself stays, and the boot menu starts it.

The factory partitions can be restored: `tools/install restore-android` puts back the partition table and the boot partitions from the backup the installation made on your computer, and erases the user data once more. See [Restoring Android](INSTALL.en.md#restoring-android). The bootloader stays unlocked.

## Can I install from Windows or a Mac

Not with this version. Assembling the system disk needs an x86_64 Linux computer with KVM, see [The computer](INSTALL.en.md#the-computer). After the installation you need it again only for updates.

## Can I take Android system updates afterwards

No. They replace the boot partition and the low-level firmware: the boot menu disappears, and macOS may no longer start. Turn off "Automatic system updates" in Android's developer options. Do not install ColorOS 17 either; the low-level firmware it brings cannot be downgraded.

## Why should I not switch the active slot with a command

The phone has two sets of firmware, A and B. The set that was not updated may be older. If it is below the phone's rollback protection, the phone does not start after the switch and cannot be repaired at home. To get back to slot A, install the official full package with Android's local installation, which switches the slot itself; see [The phone](INSTALL.en.md#the-phone).

## After the installation the phone stops in fastboot, or starts Android without the boot menu

The bootloader did not start slot A, and the boot menu is in slot A's `boot_a`. On a phone where this project has installed macOS, the installer checked the firmware in slot A, so you can switch back to it. Your data is not affected:

```sh
fastboot --set-active=a
fastboot reboot
```

Use this only on a phone with macOS installed. If the phone has taken an Android system update since, do not use it; open an issue first.

## Why is there no system image to download

The system files belong to Apple. Your computer downloads them from Apple's servers and assembles them locally. A release holds only the source, the installation environment and prebuilt parts without Apple's files. The assembled bundle contains Apple's files and your account data: keep it on your own computer and do not distribute it.

## Do the App Store and iCloud work

Yes. Apple Account, the App Store and the basic iCloud services (push, Calendar, Find My, iCloud Drive and so on) work. The phone has no Apple security chip, so iCloud Advanced Data Protection and FileVault are not supported. x86 applications and App Store applications made for iPhone and iPad do not run.

## Which apps do not work

Besides those above, third-party kernel extensions (such as Tuxera NTFS, some virtual network adapters and some security software), Android emulators and Parallels Desktop. With an Apple Account signed in, Handoff, Universal Clipboard, iMessage and Home do not work. The reasons, and the other limits, are the same in both projects; see the shared code's [FAQ](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/FAQ.en.md#what-does-not-work-and-what-are-the-limitations).

## Can I still make calls and use mobile data

In Android, yes. macOS has no cellular network; use Wi‑Fi, a USB Ethernet adapter or another phone's hotspot.

## Can it stay plugged in as a desktop computer

Yes. Charging stops when the battery is full and resumes after the level has dropped a little; the phone slows down when it gets too hot. A dock carries the display, keyboard, mouse, Ethernet and charging at the same time. The phone has one USB-C port, so choose a dock with a power input.

Slide the alert slider on the side to the top to turn the phone's display off and use only the external one, like closing the lid of a notebook. Without an external display, the top position puts the phone to sleep.

## The text is too small or too large

Choose one of the five sizes in System Settings → Displays. The picture rotates when you hold the phone sideways.

## How do I type and take screenshots without a keyboard

Tap a text field and the on-screen keyboard appears; on the lock screen and the login page it is always at the top. A short press of the power button together with a volume button takes a screenshot of the whole display.

## Can I run PyTorch and large models on the GPU

Yes. PyTorch from `pip` (device `mps`), MLX and the Metal build of llama.cpp work unchanged. The GPU can use up to three quarters of the memory, so a phone with 24 GB runs larger models.

## What are the default account and password

The account is `erhai` with the password `yzddmr6`, an administrator. The system skips the setup assistant and logs in by itself. After installing, run `passwd` in Terminal to change the password. You can also choose your own account, language and region when you assemble the bundle, see [Build](BUILD.en.md#your-own-account-language-and-region).

## Which settings differ from stock macOS

The setup assistant is skipped, the default language is Simplified Chinese, Wi‑Fi follows the rules of China, and a few background services that need Apple hardware are off. The full table is the same for both projects: see the shared code's [FAQ](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/FAQ.en.md#which-settings-differ-from-native-macos).

## What if an installation goes wrong

The stock bootloader is unchanged, so you can always [enter fastboot](INSTALL.en.md#entering-fastboot) and continue the installation, install again or restore Android. Look up what you see under [When something goes wrong](INSTALL.en.md#when-something-goes-wrong).

## How do I see the version

Run `ioreg -p IODeviceTree -n chosen -r -l | grep system-firmware-version` in Terminal; it prints the project's version and the 12-digit commit. `/Library/Application Support/oneplus13-macos/VERSION` also has the build date.

## How do I collect logs

Give the version, the steps to reproduce the problem and the logs that belong to it:

- **Installation or update**: the full output on the computer. Do not attach the backup files.
- **System log**: soon after the problem, run `log show --last 10m --style compact > ~/Desktop/system-log.txt`.
- **Kernel log**: `sudo dmesg > ~/Desktop/kernel-log.txt`.
- **An application crashed**: the reports are in `/Library/Logs/DiagnosticReports` and `~/Library/Logs/DiagnosticReports`.
- **The phone restarted by itself**: soon after the restart, run these two and attach both files.

  ```sh
  sudo sysctl -n machdep.sm8750_last_reset machdep.sm8750_last_panic > ~/Desktop/last-reset.txt
  sudo sysctl -n machdep.sm8750_last_console > ~/Desktop/last-console.txt
  ```

- **Slow or no charging**: after unplugging the charger and before a restart, run `ioreg -r -c ErhaiPower -d 1 | grep LastCharge > ~/Desktop/last-charge.txt`, and name the charger's model.

Remove serial numbers, Wi‑Fi names, accounts and other personal information first. Do not report security problems in a public issue, see [Security](../SECURITY.en.md).

## Where the bundled stock firmware comes from, and what rights it carries

The stock GPU, video, Wi‑Fi, sound and sensor files are taken unchanged from the OnePlus 13's official full update package `PJZ110_16.0.9.402(CN01)`: this model's own are in `firmware/`, those that are the same on every device with this chip in `firmware/vendor/sm8750/` of the shared code. [pins/vendor-firmware.lock.toml](../pins/vendor-firmware.lock.toml) and [pins/sensors.lock.toml](../pins/sensors.lock.toml) record each file's partition, path and SHA-256.

They are marked `LicenseRef-OnePlus-C34-Stock`. That records where they come from; it is not a licence and grants no rights. The files remain the property of OnePlus, Qualcomm and their licensors, under their original terms. They are bundled because they are the same on every OnePlus 13, so that nobody has to download the 10 GB package to extract them. Calibration, identity and credentials that differ between phones are not in the repository. If a rights holder objects to the distribution, open an issue and we will remove the files.
