#!/bin/sh
# Overlapped frames: sh tests/overlap/test.sh <chromium/src, patched> <wolvic, patched>
# 1. With the switch off, the engine says exactly what it said before (today.txt).
# 2. With it on, no order of events shows a picture with another's position, or stops for good.
set -e
here=$(cd "$(dirname "$0")" && pwd)
src=${1:?usage: test.sh <chromium/src> <wolvic>}
shell=${2:?usage: test.sh <chromium/src> <wolvic>}
out=$(mktemp -d)
trap 'rm -r "$out"' EXIT
flags="-Wall -Wno-deprecated-declarations -Wno-unknown-pragmas -D__ANDROID__ -I $here/stubs -I $src"
# Only the engine's own file has its locks and waits replaced by ones that write them down.
${CXX:-g++} -std=c++20 -O1 $flags -include "$here/seen.h" -c "$src/wolvic/browser/vr/wvr_api.cc" -o "$out/api.o"
${CXX:-g++} -std=c++20 -O1 $flags "$here/HandoffTest.cpp" "$out/api.o" -o "$out/handoff"
"$out/handoff" > "$out/now.txt"
diff "$here/today.txt" "$out/now.txt" > "$out/diff.txt" || { head -20 "$out/diff.txt"; echo "FAIL switched off, the hand-off has changed"; exit 1; }
echo "ok   switched off, the hand-off is today's ($(wc -l < "$out/now.txt") lines)"
${CXX:-g++} -std=c++17 -O1 -Wall -Wextra -Werror -I "$shell/app/src/main/cpp" -I "$src/wolvic/browser/vr" \
  "$here/OverlapTest.cpp" -o "$out/overlap"
"$out/overlap"
