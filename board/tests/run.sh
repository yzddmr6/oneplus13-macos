#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause-Patent
# Host tests of the shared code with this board's data, charging and orientation: tests/run.sh <checkout of the shared repository>
set -eu
here=$(cd "$(dirname "$0")" && pwd)
drivers=$(cd "$1" && pwd)/drivers
power=$drivers/soc/power sensors=$drivers/soc/sensors
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
python3 "$power/compile.py" --header "$here/../board.toml" "$work/ErhaiPowerBoard.h"
"${CXX:-c++}" -std=c++17 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    -I "$work" -I "$power" -I "$power/wired" -I "$power/tests/wired" "$here/charge.cpp" -o "$work/charge"
"$work/charge"

python3 "$sensors/board-header.py" "$here/../board.toml" "$work/ErhaiSensorsBoard.h"
"${CC:-cc}" -std=c17 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    -I "$work" -I "$sensors/Sm8750Sensors" -I "$drivers/common/include" "$here/orientation.c" \
    "$sensors/Sm8750Sensors/SensorsPolicy.c" "$sensors/Sm8750Sensors/SensorsOrient.c" "$sensors/Sm8750Sensors/SensorsFixed.c" \
    -o "$work/orientation"
"$work/orientation"
