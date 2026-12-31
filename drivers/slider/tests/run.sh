#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause-Patent
# Host test of the slider's sensor.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
"${CXX:-c++}" -std=c++17 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    -I "$here" "$here/tests/ak09973.cpp" -o "$work/ak09973"
"$work/ak09973"
