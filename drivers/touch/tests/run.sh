#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause-Patent
# Host tests of the touch driver: tests/run.sh <checkout of the shared repository>
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
shared=$(cd "$1" && pwd)/drivers/common/touch
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
python3 "$shared/board-header.py" "$here/../../board/board.toml" "$work/TouchBoard.h"
"${CXX:-c++}" -std=c++17 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    -I "$here" -I "$work" -I "$shared" "$here/tests/touchcom.cpp" -o "$work/touchcom"
"$work/touchcom"
