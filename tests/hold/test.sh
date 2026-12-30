#!/bin/sh
# Host-only check of the way out of a crossing (wolvic 0123). Argument: the patched Wolvic source root.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/VrHoldTest.cpp" -o "$work/hold"
"$work/hold"
# And ExternalVR asks it: as the visitor leaves, and each time it reads what the engine says (0284).
grep -q 'm.left.leave(m.HasSession(), State::Seconds());' "$1/app/src/main/cpp/ExternalVR.cpp"
grep -q 'if (const bool session = HasSession(); !left.counts(session, Seconds()) && session) {' "$1/app/src/main/cpp/ExternalVR.cpp"
# A press made on a panel stays out of the world until it is let go (HeldPress.h).
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/HeldPressTest.cpp" -o "$work/held"
"$work/held"
# Calls to the headset that fail: one is skipped, a second of them closes the world (XrGuard.h).
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/XrGuardTest.cpp" -o "$work/guard"
"$work/guard"
