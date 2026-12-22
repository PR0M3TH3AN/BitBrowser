#!/bin/sh
# Hands at the head's moment: sh tests/hands/test.sh <wolvic, patched>  (VRB=<vrb> if its submodule is elsewhere)
set -e
here=$(cd "$(dirname "$0")" && pwd)
cpp="${1:?usage: test.sh <wolvic>}/app/src/main/cpp"
vrb=${VRB:-$cpp/vrb}
out=$(mktemp -d)
trap 'rm -r "$out"' EXIT
${CXX:-g++} -std=c++17 -Wall -I "$cpp" -I "$vrb/include" "$here/HandsTest.cpp" "$cpp/OneEuroFilter.cpp" \
  "$vrb/src/Quaternion.cpp" -o "$out/hands"
"$out/hands"
# Every hand and controller position goes through the rule; none is asked for a time of its own.
input="${1}/app/src/openxr/cpp/OpenXRInputSource.cpp"
[ "$(grep -c 'mMoment.locate(' "$input")" = 2 ] && ! grep -q 'xrLocateSpace(.*predictedDisplayTime' "$input" ||
  { echo "FAIL a position is asked for outside the rule"; exit 1; }
echo "ok   every hand and controller position goes through the rule"
