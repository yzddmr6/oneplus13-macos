#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause-Patent
"""Compile the driver of the phone's S3910 touch controller."""
from pathlib import Path
import runpy
import subprocess
import sys

here = Path(__file__).resolve().parent
drivers = runpy.run_path('/project/tools/build-support/drivers.py')
include, common = drivers['INCLUDE'], drivers['DRIVERS']
shared = common / 'common/touch'
include.mkdir(parents=True, exist_ok=True)
subprocess.run([sys.executable, shared / 'board-header.py', drivers['BOARD']['TOML'], include / 'TouchBoard.h'], check=True)
drivers['compile_driver']('DodgeTouch', [here / 'S3910.cpp', shared / 'TouchScreen.cpp'], [include, shared, common / 'common/tlmm'],
                          ['U:TARGET_OS_OSX', 'TARGET_OS_OSX=1'], here / 'DodgeTouch.json')
