<!-- SPDX-License-Identifier: BSD-2-Clause-Patent -->
# Security

[简体中文](SECURITY.md)

This is a development port with a kernel and drivers built by the project. It cannot offer the security guarantees of an Apple device. Do not keep sensitive data on this system.

- The bootloader has to be unlocked. The boot images establish no Apple hardware chain of trust, and the [board parameters](board/board.toml) use a development boot policy (`lp-sip0`, `lp-sip1`); do not take the system for one with full SIP or Apple's secure boot.
- The system logs in by itself to the account set at installation, and its password is kept on the system disk in a recoverable form. If you use the public default account, change the password with `passwd` after installing. Build outputs contain the account's data and Apple's files; do not distribute them.
- There is no Apple Secure Enclave. The keychain, SecureToken and software keys are implemented in the kernel, without hardware isolation or hardware replay protection. FileVault, hardware-bound passkeys and iCloud Advanced Data Protection are not supported.
- The read-only system volume and the partition write rules prevent accidental writes; they do not encrypt data at rest. Whoever holds the phone can read what is in the macOS partition.
- The USB network and the kernel's diagnostic console are on by default; the USB root shell is off. Only a system built with `--development` turns it on. It has no authentication: connect only to a trusted host, and do not build the phone you use every day that way.
- The sensors' calibration comes from the phone's own `persist` partition and stays on the phone. Remove serial numbers and account details before you post logs.

The details of the kernel, the key bags, the trust caches and the drivers' interfaces are the same for both projects: see the shared code's [security notes](https://github.com/yzddmr6/onepluspad-2pro-macos/blob/main/SECURITY.en.md).

## Reporting a problem

Report vulnerabilities through this repository's private reporting on GitHub (Security → Report a vulnerability). Do not put exploit details, credentials or private device data in a public issue. A problem in the shared code goes to [the same place there](https://github.com/yzddmr6/onepluspad-2pro-macos/security/advisories/new); if you are not sure, report it here. No response time is promised.

A report should name the affected source commit, a minimal reproduction and the impact, without account, calibration or key data. Details are published in coordination with you once a fix is available.
