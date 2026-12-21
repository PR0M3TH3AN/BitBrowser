#!/bin/sh
# Host-only check of the door timer (wolvic 0118). Argument: the patched Wolvic source root.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/DoorTimerTest.cpp" -o "$work/door"
"$work/door"
