#!/bin/sh
# Host-only check of where windows stand in the room (wolvic 0148). Argument: the patched Wolvic source root.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/RoomTest.cpp" -o "$work/room"
"$work/room"
