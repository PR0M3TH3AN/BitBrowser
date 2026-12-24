#!/bin/sh
# Host-only check of the stars between two worlds: their clock and place. Argument: the patched Wolvic source root.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/StarFlightTest.cpp" -o "$work/stars"
"$work/stars"
