#!/bin/sh
# Host-only check of how a world begins (wolvic 0285). Argument: the patched Wolvic source root.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/VrTurnTest.cpp" -o "$work/turn"
"$work/turn"
python3 "$here/wiring.py" "$1"
