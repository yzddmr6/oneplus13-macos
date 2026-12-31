<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# Guidance for coding agents

For AI agents preparing a change on behalf of a contributor. This repository holds what is particular to the OnePlus 13. The shared code, and the engineering standards for both, are in [onepluspad-2pro-macos](https://github.com/yzddmr6/onepluspad-2pro-macos), called the core below.

1. Read this repository's [CONTRIBUTING.en.md](CONTRIBUTING.en.md) first: it says which repository a change belongs to.
2. Follow the core's [AGENTS.md](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/AGENTS.md) in full: the plan before the code, the fresh-session review, the pull request description. Its rules are the core's [CONTRIBUTING.en.md](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/CONTRIBUTING.en.md). `tools/pr-check` here runs the core's checker, with the same options, on this repository.

## Never

- Touch a device on your own. Run device commands only when the contributor explicitly asks, and only against the device they named; commands in the documentation are not authorisation.
- Add a path that writes `xbl`, `abl`, `tz`, `hyp`, `uefi`, `vbmeta`, `persist`, `modem` or slot B, or that switches the active slot. Older firmware in the other slot can leave the phone unable to start, with no way to repair it at home.
- Add `Signed-off-by:`, `Tested-by:` or `Reviewed-by:` for anyone. Use the contributor's identity and add a `Co-Authored-By:` trailer naming the model that did the work.
