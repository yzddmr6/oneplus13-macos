<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# Installation guide for AI assistants

[简体中文](AGENT-INSTALL.md)

For AI assistants that help a user install, update or restore a OnePlus 13 (PJZ110). This page gives only the order of decisions: what to find out at each step, which command to run and what success looks like. Explanations and error handling are in [Installation, updates and recovery](INSTALL.en.md).

## How to work

- **Preview first, then execute.** Run an installation or a restore without `--erase-android` first, and an update without `--execute`. Show the user the plan and add the option only after they clearly agree.
- **Log long commands, run them in the background and wait for the end.** Add `2>&1 | tee <log file>` and wait with one blocking command. Do not interrupt: an installation that stops while writing has to be continued with `tools/install resume`.
- **Use only the documented commands.** Only `tools/install` changes partitions. Never delete from the backup directory `--work`.
- **Never**:
  - run `fastboot --set-active`, `fastboot flash` or `fastboot erase`, or suggest them to the user; the only exception is a phone with macOS installed that has to [go back to slot A](FAQ.en.md#after-the-installation-the-phone-stops-in-fastboot-or-starts-android-without-the-boot-menu). Old firmware in the other slot may be below the rollback protection: after the switch the phone does not start and cannot be repaired at home;
  - downgrade or upgrade ColorOS "to try", least of all to ColorOS 17;
  - relock the bootloader;
  - use `--development` for a phone that is used every day;
  - upload or share the assembled bundle or the backups.
- **When the installer refuses, stop.** It checks the model, the active slot, the partitions and the stock firmware before it writes. Do not change code or data to get around a check.

## Step 0: ask

1. **What to do**: install, update, continue an interrupted installation, or restore Android.
2. **Model and system version**: it has to be the Chinese PJZ110 with ColorOS 16.0.9.402 or 16.0.10.501.
3. **How much Android keeps**: two fifths by default, at least 16 GiB.
4. **Account, language and region**: the defaults are a public account, Simplified Chinese and China's Wi‑Fi rules. To change them, write a file as described in [Build](BUILD.en.md#your-own-account-language-and-region) and add `--recipe` when assembling.
5. **If the project is already installed**: where the `--work` directory of that time is. Restoring Android needs the `backup` in it.
6. **Agreement to erase**: an installation erases Android's user data, a restore erases the user data of macOS and Android. Execute only after the user clearly agrees.

## Step 1: check the computer and the phone

```sh
python3 --version
ls -l /dev/kvm
id -nG
fastboot --version
cat VERSION
```

Python 3.12 or newer, `/dev/kvm` present and the user in the `kvm` group, `VERSION` equal to the newest release. Leave commands that need `sudo` to the user.

Have the user charge the phone to at least half, [enter fastboot](INSTALL.en.md#entering-fastboot) and connect the computer:

```sh
fastboot devices
fastboot getvar product 2>&1
fastboot getvar is-userspace 2>&1
fastboot getvar current-slot 2>&1
fastboot getvar unlocked 2>&1
```

| What you see | Meaning | Next |
| --- | --- | --- |
| `is-userspace: no`, `current-slot: a`, `unlocked: yes` | Ready | Step 2 |
| `is-userspace: yes` | fastbootd | `fastboot reboot bootloader`, then check again |
| `current-slot: b` | Slot B is active | Install the official full package from within Android, as described under [The phone](INSTALL.en.md#the-phone) |
| `unlocked: no` | Locked | The user has to unlock it, which erases the phone |
| Nothing | Not in fastboot, or a bad cable | Enter fastboot again, or try another cable |

## Step 2: assemble the bundle

With the phone in fastboot:

```sh
tools/build --bundle --prebuilt auto --inputs ~/op13/inputs --output ~/op13/build 2>&1 | tee ~/op13/build.log
```

It downloads about 13 GiB and then assembles the system disk, which can print nothing for a long time. Success is the line `Bundle: <path>`. After a failure, look at the last `==>` line, fix the cause and run the same command again; finished parts are reused.

## Step 3: execute

| Task | Preview | Add to execute |
| --- | --- | --- |
| Install | `tools/install --bundle ~/op13/build/bundle-android-macos --work ~/op13/install-1` | `--erase-android` |
| Update | `tools/install update --bundle ~/op13/build/update-android-macos --work ~/op13/update-1`, with a bundle assembled with `--update-only` | `--execute` |
| Continue an interrupted installation | `tools/install resume` with the other options unchanged | `--erase-android` |
| Restore Android | `tools/install restore-android --bundle ~/op13/build/bundle-android-macos --backup ~/op13/install-1/backup` | `--erase-android` |

Use a new `--work` directory each time. In the preview, check that `userdata` and `macos` have the sizes the user chose, and that only `userdata`, `macos_esp`, `macos_nvram`, `macos` and `boot_a` are written.

An installation or update starts the new system once before it writes `boot_a`. One or two restarts are normal; keep the cable connected.

## Step 4: afterwards

Have the user run `sw_vers` in Terminal and confirm `27.3.1` and `26C91`, then change the default password with `passwd`. Remind them to:

- keep the `--work` directory for good;
- take no Android system updates, and turn off "Automatic system updates" in the developer options.
