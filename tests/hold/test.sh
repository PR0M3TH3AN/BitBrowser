#!/bin/sh
# Host-only check of the way out of a crossing (wolvic 0123). Argument: the patched Wolvic source root.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/VrHoldTest.cpp" -o "$work/hold"
"$work/hold"
# That ExternalVR asks them: tests/vr-state.
# A press made on a panel stays out of the world until it is let go (HeldPress.h).
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/HeldPressTest.cpp" -o "$work/held"
"$work/held"
# Calls to the headset that fail: one is skipped, a second of them closes the world (XrGuard.h).
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/XrGuardTest.cpp" -o "$work/guard"
"$work/guard"
