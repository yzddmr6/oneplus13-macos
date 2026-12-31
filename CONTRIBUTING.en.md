<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# Contributing

[中文](CONTRIBUTING.md)

## Which repository

| Change or problem | Repository |
| --- | --- |
| Only about the OnePlus 13: board parameters, the touch screen, the alert slider, camera sensors, stock firmware, the RAM Linux of the installation | This one |
| Kernel patches, Snapdragon 8 Elite drivers, the boot menu, the installer, assembling the system | [onepluspad-2pro-macos](https://github.com/yzddmr6/onepluspad-2pro-macos) |
| The Metal and Mesa graphics driver | [TurnipMetal](https://github.com/yzddmr6/TurnipMetal) |

When in doubt, use this one.

## Rules

Style, commit messages, self-review and checks follow the [CONTRIBUTING](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/CONTRIBUTING.en.md) of the shared code and its [examples](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/docs/contributing-examples.en.md). Run `tools/pr-check` here before you submit: it is the same checker, and it also runs on every pull request. For a change across modules or over 300 lines, open a [design proposal](https://github.com/yzddmr6/oneplus13-macos/issues/new/choose) first.

This repository adds three rules:

- Pull requests go to `dev`.
- Every value in `board/board.toml` names its source: a device tree, a file of the update package, or the phone it was read on.
- A change to the shared code is merged in its own repository first; then `pins/core.lock.toml` is updated here.

Changes that write partitions such as `xbl`, `abl`, `tz`, `hyp`, `vbmeta`, `persist` or `modem` are not accepted.

If an AI writes your code, have it read [AGENTS.md](AGENTS.md) first. Report security problems privately, as [SECURITY](SECURITY.en.md) describes.
