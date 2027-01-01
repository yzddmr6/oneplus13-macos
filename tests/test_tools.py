#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause-Patent
"""tools/build and tools/install: what they ask of the shared code (a checkout of it in $SHARED) for the connected phone."""
import contextlib
import io
import json
import os
from pathlib import Path
import re
import runpy
import subprocess
import sys
import tempfile
import tomllib
import unittest
from unittest.mock import patch

REPO = Path(__file__).resolve().parents[1]
SHARED = Path(os.environ['SHARED']).resolve()
FASTBOOT = '''#!/usr/bin/env python3
import json, sys
devices = json.load(open(__file__ + '.json'))
if sys.argv[1:] == ['devices']:
    print(''.join(f'{serial}\\tfastboot\\n' for serial in devices), end='')
else:
    print(''.join(f'(bootloader) partition-size:{n}: {s:#x}\\n' for n, s in devices[sys.argv[2]].items()), file=sys.stderr)
'''
# getvar all of a 1 TB phone, stock and with 375 GiB kept for Android, and of a 512 GB OnePlus Pad 2 Pro.
STOCK = {'super': 0x3932D8000, 'userdata': 0xE9AD237000}
INSTALLED = {'super': 0x3932D8000, 'userdata': 375 << 30, 'macos_esp': 1 << 30, 'macos_nvram': 8 << 20, 'macos': 0x8BAC7FB000}
TABLET = {'super': 13304619008, 'userdata': 493921239040}


class Tools(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        (self.root / 'fastboot').write_text(FASTBOOT)
        (self.root / 'fastboot').chmod(0o755)
        for name, value in (('PATH', f'{self.root}:{os.environ["PATH"]}'), ('BOARD_DIR', '')):
            environment = patch.dict(os.environ, {name: value})
            environment.start()
            self.addCleanup(environment.stop)
        self.connect(PHONE=STOCK)

    def connect(self, **devices):
        (self.root / 'fastboot.json').write_text(json.dumps(devices))

    def build(self, *args):
        """The commands tools/build runs, each as its program and arguments."""
        script = runpy.run_path(str(REPO / 'tools/build'))
        commands = []
        script['main'].__globals__['run'] = lambda *command, **_: commands.append([str(c) for c in command[1:]])
        argv = ['build', '--core', str(SHARED), '--inputs', str(self.root / 'in'), '--output', str(self.root / 'out'), *map(str, args)]
        with patch.object(sys, 'argv', argv), contextlib.redirect_stdout(io.StringIO()):
            script['main']()
        return commands

    def test_the_environment_has_what_the_installer_runs_in_it(self):
        build_script = (REPO / 'boot/ram-linux/build').read_text()
        self.assertIn("ib['populate_rootfs'](", build_script)
        sources_text = re.search(r"^SOURCES = \((.*?)\)$", (SHARED / 'tools/installer-build').read_text(), re.S | re.M)[1]
        sources = set(re.findall(r"'([^']+)'", sources_text))
        runs = {name for file in ('boot/installer/device', 'tools/installer/boot_slot.py')
                for name in re.findall(r'/opt/erhai/src/([\w./-]+)', (SHARED / file).read_text())}
        self.assertTrue(runs)
        missing = [r for r in runs if r not in sources and not any(r.startswith(s + '/') for s in sources)]
        self.assertEqual(missing, [])

    def size(self, *args):
        command = self.build('--bundle', '--prebuilt', 'auto', *args)[-1]
        self.assertEqual(command[command.index('--layout') + 1], 'android-macos')
        return [int(command[command.index(name) + 1]) for name in ('--disk-sectors', '--android-gib')]

    def test_the_connected_phone_gives_the_size(self):
        self.connect(PHONE=STOCK, TABLET=TABLET)
        self.assertEqual(self.size(), [249145344, 373])
        self.assertEqual(self.size('--android-gib', 200), [249145344, 200])
        self.connect(PHONE=INSTALLED)
        self.assertEqual(self.size(), [249145344, 375])

    def test_without_one_phone_the_size_is_given(self):
        for devices in ({}, {'TABLET': TABLET}, {'ONE': STOCK, 'TWO': INSTALLED}):
            self.connect(**devices)
            with self.subTest(devices=list(devices)), self.assertRaisesRegex(SystemExit, 'give --disk-sectors'):
                self.size()
        # A 256 GB phone.
        self.assertEqual(self.size('--disk-sectors', 62307328), [62307328, 88])

    def test_the_release_s_files_replace_what_is_compiled(self):
        recipe = self.root / 'recipe.toml'
        commands = self.build('--bundle', '--prebuilt', 'auto', '--update-only', '--recipe', recipe)
        self.assertEqual([c[0] for c in commands], [str(SHARED / 'tools/build')])
        text = ' '.join(commands[0])
        for expected in (f'--board-dir {REPO / "board"}', '--prebuilt auto', '--update-only', f'--recipe {recipe}'):
            self.assertIn(expected, text)
        self.assertNotIn('--installer-image', text)
        environment, bundle = self.build('--bundle', '--development')
        self.assertEqual(environment[0], str(REPO / 'boot/ram-linux/build'))
        self.assertIn(f'--installer-image {self.root / "out/ram-linux/ram-linux.img"} --development', ' '.join(bundle))

    def test_a_release_needs_no_phone(self):
        self.connect()
        env1, dist1, env2, dist2 = self.build('--dist', self.root / 'dist')
        expected_dist = f'prebuilt --installer-image {self.root / "out/ram-linux/ram-linux.img"} --dist {self.root / "dist"}'
        self.assertEqual(env1[0], str(REPO / 'boot/ram-linux/build'))
        self.assertNotIn('--prebuilt-sums', env1)
        self.assertEqual(dist1[0], str(SHARED / 'tools/build'))
        self.assertIn(expected_dist, ' '.join(dist1))
        self.assertEqual(env2[0], str(REPO / 'boot/ram-linux/build'))
        self.assertIn(f'--prebuilt-sums {self.root / "dist/PREBUILT-SHA256SUMS"}', ' '.join(env2))
        self.assertEqual(dist2[0], str(SHARED / 'tools/build'))
        self.assertIn(expected_dist, ' '.join(dist2))

    def test_installer_builds_standalone(self):
        self.connect()
        sums = self.root / 'PREBUILT-SHA256SUMS'
        [environment] = self.build('--installer', '--prebuilt-sums', sums, '--release-base', 'https://example.test/dl', '--jobs', '4')
        self.assertEqual(environment[0], str(REPO / 'boot/ram-linux/build'))
        text = ' '.join(environment)
        for expected in (f'--prebuilt-sums {sums}', '--release-base https://example.test/dl', '--jobs 4'):
            self.assertIn(expected, text)

    def test_options_of_another_kind_are_refused(self):
        for argv in (['--prebuilt', 'auto'], ['--desktop', '--update-only'], ['--dist', 'x', '--android-gib', '20'],
                     ['--bundle', '--boot-arg', 'a=1'], ['--bundle', '--desktop']):
            with self.subTest(argv=argv), contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as refused:
                self.build(*argv)
            self.assertEqual(refused.exception.code, 2)

    def install(self, *args):
        return subprocess.run([sys.executable, REPO / 'tools/install', *args], capture_output=True, text=True)

    def test_the_installer_is_that_of_the_bundle(self):
        self.build('--bundle', '--prebuilt', 'auto')
        bundle = self.root / 'out/bundle-android-macos'
        done = self.install('update', '--bundle', bundle, '--help')
        self.assertIn('restore-android', done.stdout, done.stderr)
        self.assertIn('no install.json there', self.install('--bundle', bundle).stderr)
        self.assertIn('--bundle names the directory', self.install('update').stderr)
        self.assertIn('is not where tools/build made it', self.install('--bundle', self.root / 'elsewhere/bundle').stderr)

    def test_each_accepted_release_names_the_same_partitions(self):
        releases = tomllib.loads((REPO / 'pins/stock-firmware.lock.toml').read_text())['release']
        for release in releases:
            self.assertEqual(set(release['partition']), {'modem', 'bluetooth', 'dsp', 'tz', 'hyp', 'aop'})
            for image in release['partition'].values():
                self.assertTrue(re.fullmatch('[0-9a-f]{64}', image['sha256']) and image['bytes'] % 4096 == 0)


if __name__ == '__main__':
    unittest.main()
