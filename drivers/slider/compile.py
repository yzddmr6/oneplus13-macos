#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause-Patent
"""Compile the driver of the phone's alert slider."""
from pathlib import Path
import runpy

here = Path(__file__).resolve().parent
drivers = runpy.run_path('/project/tools/build-support/drivers.py')
common = drivers['DRIVERS'] / 'common'
drivers['compile_driver']('DodgeSlider', [here / 'Slider.cpp'], [drivers['INCLUDE'], common / 'tlmm'], descriptor=here / 'DodgeSlider.json')
