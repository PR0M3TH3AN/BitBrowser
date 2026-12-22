#!/bin/sh
# The frame hand-off's step times: sh tests/steps/test.sh <chromium/src, patched>
set -e
here=$(cd "$(dirname "$0")" && pwd)
src=${1:?usage: test.sh <chromium/src>}
out=$(mktemp -d)
trap 'rm -r "$out"' EXIT
${CXX:-g++} -std=c++20 -Wall -Werror -pthread -I "$here" -I "$src" \
  "$here/StepsTest.cpp" "$src/wolvic/browser/vr/wvr_frame_steps.cc" -o "$out/steps"
"$out/steps"
