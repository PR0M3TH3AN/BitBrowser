#!/bin/sh
# Host-only check of a window's place on the arm (wolvic 0268), and of one out of sight (0269), of the hands beside it (0270), of its keys (0273), of the wrist of the hand that types (0276), and of a world that hangs behind it (0278). Needs a JDK. Argument: the patched Wolvic source root.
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
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/TurnTest.cpp" -o "$work/turn"
"$work/turn"
c++ -std=c++17 -Wall -Wextra -Werror -I"$1/app/src/main/cpp" "$here/HangsTest.cpp" -o "$work/hangs"
"$work/hangs"
"${JAVA_HOME:+$JAVA_HOME/bin/}javac" -d "$work" "$1/app/src/common/shared/com/igalia/wolvic/input/ArmKeys.java" "$here/KeysTest.java"
"${JAVA_HOME:+$JAVA_HOME/bin/}java" -cp "$work" KeysTest "$1/app/src/main/res/xml" "$work/places.tsv"
python3 "$here/wiring.py" "$1"
