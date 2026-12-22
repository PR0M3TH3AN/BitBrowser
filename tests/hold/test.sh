#!/bin/sh
# Host-only check of the way out of a crossing (wolvic 0123). Argument: the patched Wolvic source root.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/VrHoldTest.cpp" -o "$work/hold"
"$work/hold"
