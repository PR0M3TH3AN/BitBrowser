#!/bin/sh
# Host-only check of the order the windows are drawn in (wolvic 0260). Argument: the patched Wolvic source root.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/OrderTest.cpp" -o "$work/order"
"$work/order"
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/RoomTest.cpp" -o "$work/room"
"$work/room"
