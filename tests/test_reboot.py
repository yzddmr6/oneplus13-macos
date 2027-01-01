#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause-Patent
"""Host unit tests for boot/ram-linux/reboot (PMIC SDAM2 restart_reason clearing)."""
import os
from pathlib import Path
import stat
import subprocess
import tempfile
import unittest

REPO = Path(__file__).resolve().parents[1]
REBOOT = REPO / 'boot/ram-linux/reboot'


class RebootWrapperTest(unittest.TestCase):
    def run_wrapper(self, argv0, initial_byte, *, board_text='REASON_REGISTER=0x48\n',
                    installer_text='SDAM_OF_SUFFIX=pmic@0/nvram@7100\nSDAM_HEADER_OFFSET=68\nSDAM_HEADER_B64=BA==\n',
                    args=('-f',)):
        with tempfile.TemporaryDirectory(prefix='op13-reboot-') as tmp:
            root = Path(tmp)
            etc = root / 'etc'
            etc.mkdir()
            if board_text is not None:
                (etc / 'board').write_text(board_text)
            if installer_text is not None:
                (etc / 'installer-board').write_text(installer_text)

            # Non-matching decoy SDAM0 (nvram@7000) must stay untouched.
            decoy_target = root / 'dt/soc@0/spmi@c400000/pmic@0/nvram@7000'
            decoy_target.mkdir(parents=True)
            sdam0 = root / 'sys/spmi_sdam0'
            sdam0.mkdir(parents=True)
            os.symlink(decoy_target, sdam0 / 'of_node')
            decoy_data = bytes([0xaa]) * 256
            (sdam0 / 'nvmem').write_bytes(decoy_data)

            # Matching SDAM2 (nvram@7100) filled with non-zero sentinels outside 0x48.
            of_target = root / 'dt/soc@0/spmi@c400000/pmic@0/nvram@7100'
            of_target.mkdir(parents=True)
            sdam1 = root / 'sys/spmi_sdam1'
            sdam1.mkdir(parents=True)
            os.symlink(of_target, sdam1 / 'of_node')
            buf = bytearray([0xaa] * 256)
            buf[0x44] = 0x04   # SDAM_HEADER_VALUE (BA==)
            buf[0x48] = initial_byte
            (sdam1 / 'nvmem').write_bytes(buf)

            log = root / 'busybox.log'
            fake_bb = root / 'fake-busybox'
            fake_bb.write_text(f'#!/bin/sh\nprintf "%s\\n" "$@" >"{log}"\n')
            fake_bb.chmod(0o755)

            script = (
                REBOOT.read_text()
                .replace('/etc/board', str(etc / 'board'))
                .replace('/etc/installer-board', str(etc / 'installer-board'))
                .replace('/sys/bus/nvmem/devices/spmi_sdam*', str(root / 'sys/spmi_sdam*'))
                .replace('/bin/busybox', str(fake_bb))
            )
            bin_dir = root / 'bin'
            bin_dir.mkdir()
            wrapper = bin_dir / 'reboot'
            wrapper.write_text(script)
            wrapper.chmod(0o755)
            target = bin_dir / argv0
            if argv0 != 'reboot':
                os.symlink('reboot', target)

            res = subprocess.run([str(target), *args], capture_output=True, text=True)
            self.assertEqual(res.returncode, 0, res.stderr)
            self.assertEqual((sdam0 / 'nvmem').read_bytes(), decoy_data)
            return bytes(buf), (sdam1 / 'nvmem').read_bytes(), log.read_text().splitlines()

    def test_clears_bootloader_bits_and_preserves_bit0_and_neighbors(self):
        for initial, expected in ((0x04, 0x00), (0x05, 0x01)):
            with self.subTest(initial=hex(initial)):
                before, after, bb_args = self.run_wrapper('reboot', initial)
                want = bytearray(before)
                want[0x48] = expected
                self.assertEqual(after, bytes(want))
                self.assertEqual(bb_args, ['reboot', '-f'])

    def test_poweroff_symlink_clears_reason_and_invokes_busybox_poweroff(self):
        before, after, bb_args = self.run_wrapper('poweroff', 0x04)
        want = bytearray(before)
        want[0x48] = 0x00
        self.assertEqual(after, bytes(want))
        self.assertEqual(bb_args, ['poweroff', '-f'])

    def test_missing_board_config_leaves_entire_nvmem_untouched(self):
        before, after, bb_args = self.run_wrapper('reboot', 0x04, board_text=None)
        self.assertEqual(after, before)
        self.assertEqual(bb_args, ['reboot', '-f'])

    def test_wrapper_is_executable(self):
        self.assertTrue(bool(REBOOT.stat().st_mode & stat.S_IXUSR))


if __name__ == '__main__':
    unittest.main()
