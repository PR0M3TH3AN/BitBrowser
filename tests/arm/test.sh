#!/bin/sh
# Host-only check of a window's place on the arm (wolvic 0268), and of one out of sight (0269), and of the hands beside it (0270). Argument: the patched Wolvic source root.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
python3 "$here/cases.py" "$here/arm-from-the-wrist.json" > "$work/cases.inc"
c++ -std=c++17 -Wall -Wextra -Werror -I"$work" -I"$1/app/src/main/cpp" "$here/ArmTest.cpp" -o "$work/arm"
"$work/arm"
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/RestTest.cpp" -o "$work/rest"
"$work/rest"
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/ShareTest.cpp" -o "$work/share"
"$work/share"
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/FollowTest.cpp" -o "$work/follow"
"$work/follow"
python3 "$here/wiring.py" "$1"
