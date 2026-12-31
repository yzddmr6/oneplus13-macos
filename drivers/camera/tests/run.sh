#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause-Patent
# Host test of the phone's camera data: tests/run.sh <checkout of the shared repository>
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
shared=$(cd "$1" && pwd)/drivers/soc/camera
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
python3 "$shared/board-header.py" "$here/../../board/board.toml" "$work/ErhaiCameraBoard.h"
"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -pthread \
    -I "$here" -I "$work" -I "$shared" -I "$shared/tests" -I "$shared/../../common/include" "$here/tests/imx615.cpp" -o "$work/imx615"
"$work/imx615"
