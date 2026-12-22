#!/bin/sh
# Overlapped frames: sh tests/overlap/test.sh <chromium/src, patched> <wolvic, patched>
# Needs a JDK for jni.h. VRB=<vrb> if its submodule is elsewhere.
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
# 3. The shell's half of today's way, with its own file.
cpp="$shell/app/src/main/cpp"
vrb=${VRB:-$cpp/vrb}
jni=${JAVA_HOME:-$(dirname "$(dirname "$(readlink -f "$(command -v javac)")")")}/include
flags2="-std=c++17 -O1 -w -D__ANDROID__ -DANDROID -DCHROMIUM=1 -DOPENXR -I $here/shellstubs -I $jni -I $jni/linux -I $cpp -I $vrb/include"
${CXX:-g++} $flags2 -include "$here/shellseen.h" -c "$cpp/ExternalVR.cpp" -o "$out/shell.o"
${CXX:-g++} $flags2 ${SHELL_DEFS--DOVERLAP_KNOWN} -include cstring "$here/ShellTest.cpp" "$out/shell.o" "$cpp/Controller.cpp" \
  "$vrb/src/Quaternion.cpp" -o "$out/shelltest"
"$out/shelltest" > "$out/shell.txt"
diff "$here/shell-today.txt" "$out/shell.txt" > "$out/diff.txt" || { head -20 "$out/diff.txt"; echo "FAIL switched off, the shell's hand-off has changed"; exit 1; }
echo "ok   switched off, the shell's hand-off is today's ($(wc -l < "$out/shell.txt") lines)"
# 4. The engine's half with real threads, under a thread checker.
${CXX:-g++} -std=c++20 -O1 -g -fsanitize=thread $flags -I "$shell/app/src/main/cpp" "$here/ThreadsTest.cpp" \
  "$src/wolvic/browser/vr/wvr_api.cc" "$src/wolvic/browser/vr/wvr_overlap_waiter.cc" -o "$out/threads"
# The checker can't run with a randomised memory layout on newer Linux; this affects only this program.
setarch "$(uname -m)" -R "$out/threads"
