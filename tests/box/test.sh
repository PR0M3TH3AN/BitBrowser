#!/bin/sh
# Host-only check of what the view shows and counts while a box is open over a world (wolvic 0146). Argument: the patched Wolvic source root.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/BoxTest.cpp" -o "$work/box"
"$work/box"
c++ -std=c++17 -Wall -Wextra -Werror -I"$here/gl" -I"$1/app/src/openxr/cpp" "$here/GlanceTest.cpp" -o "$work/glance"
"$work/glance"
