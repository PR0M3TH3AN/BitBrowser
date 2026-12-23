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
# How long positions lie unused and how old they get, on a clock. "all" prints every way tried.
${CXX:-g++} -std=c++20 -O2 -Wall -I "$shell/app/src/main/cpp" -I "$src/wolvic/browser/vr" "$here/AgeTest.cpp" -o "$out/age"
"$out/age"
# 3. The shell's half of today's way, with its own file.
cpp="$shell/app/src/main/cpp"
vrb=${VRB:-$cpp/vrb}
# The headset's graphics headers: a computer may have none of its own.
gles=${NDK_INCLUDE:-$(ls -d "${ANDROID_HOME:-$HOME/Android/Sdk}"/ndk/*/toolchains/llvm/prebuilt/*/sysroot/usr/include 2>/dev/null | tail -1)}
[ -f "$gles/GLES3/gl3.h" ] || { echo "FAIL no Android NDK: set ANDROID_HOME or NDK_INCLUDE"; exit 1; }
mkdir -p "$out/ndk/vrb" "$out/xr"
for d in EGL GLES2 GLES3 KHR jni.h; do ln -s "$gles/$d" "$out/ndk/$d"; done
ln -s "$(cd "$vrb" && pwd)/include" "$out/ndk/vrb/include"
jni=${JAVA_HOME:-$(dirname "$(dirname "$(readlink -f "$(command -v javac)")")")}/include
flags2="-std=c++17 -O1 -w -D__ANDROID__ -DANDROID -DCHROMIUM=1 -DOPENXR -I $here/shellstubs -I $jni -I $jni/linux -I $cpp -I $vrb/include -idirafter $out/ndk"
${CXX:-g++} $flags2 -include "$here/shellseen.h" -c "$cpp/ExternalVR.cpp" -o "$out/shell.o"
${CXX:-g++} $flags2 ${SHELL_DEFS--DOVERLAP_KNOWN} -include cstring "$here/ShellTest.cpp" "$out/shell.o" "$cpp/Controller.cpp" \
  "$vrb/src/Quaternion.cpp" -o "$out/shelltest"
"$out/shelltest" > "$out/shell.txt" 2> "$out/writes.txt"
diff "$here/shell-today.txt" "$out/shell.txt" > "$out/diff.txt" || { head -20 "$out/diff.txt"; echo "FAIL switched off, the shell's hand-off has changed"; exit 1; }
echo "ok   switched off, the shell's hand-off is today's ($(wc -l < "$out/shell.txt") lines)"
cat "$out/writes.txt"
"$out/shelltest" stamps | grep -v '^the app hears\|^wait' > "$out/stamps.txt" || true
grep -q '^ok' "$out/stamps.txt" || { cat "$out/stamps.txt"; echo "FAIL the shell's stamps"; exit 1; }
cat "$out/stamps.txt"
for side in "$src/wolvic/browser/vr" "$cpp"; do
  ${CXX:-g++} -std=c++17 -w -D__ANDROID__ -DCHROMIUM=1 -I "$side" "$here/LayoutTest.cpp" -o "$out/layout"
  "$out/layout" > "$out/layout-$(echo "$side" | cksum | cut -d' ' -f1).txt"
done
[ "$(cat "$out"/layout-*.txt | sort | uniq -u | wc -l)" = 0 ] || { echo "FAIL the engine and the shell lay the shared memory out differently"; exit 1; }
echo "ok   both sides lay the shared memory out the same"
# If they ever don't, the engine says so and touches nothing (chromium 0055).
${CXX:-g++} -std=c++20 -O1 $flags "$here/MemoryTest.cpp" "$src/wolvic/browser/vr/wvr_api.cc" -o "$out/memory"
"$out/memory"
# 4. The shell's OpenXR files against a stand-in headset (HeadsetTest.cpp).
xr="$shell/app/src/openxr/cpp"
openxr=${OPENXR_INCLUDE:-$(find "${GRADLE_USER_HOME:-$HOME/.gradle}/caches" -path '*openxr_loader*/include/openxr/openxr.h' 2>/dev/null | head -1 | sed 's,/openxr/openxr.h$,,')}
[ -f "$openxr/openxr/openxr.h" ] || { echo "FAIL no OpenXR headers: build the app once, or set OPENXR_INCLUDE"; exit 1; }
flags3="-std=c++17 -O1 -w -ffunction-sections -D__ANDROID__ -DANDROID -DCHROMIUM -DOCULUSVR -DOPENXR -DXR_USE_PLATFORM_ANDROID"
flags3="$flags3 -DXR_USE_GRAPHICS_API_OPENGL_ES -include onlaptop.h -I $here/shellstubs -I $xr -I $cpp -I $vrb/include -I $openxr"
flags3="$flags3 -idirafter $out/ndk"
{ ls "$xr"/*.cpp "$cpp/DeviceUtils.cpp" "$cpp/ElbowModel.cpp" "$cpp/OneEuroFilter.cpp"
  ls "$vrb"/src/*.cpp | grep -v 'Android\|SharedEGL\|EGLError\|FileReaderBasic'; } > "$out/files"
while read -r file; do
  ${CXX:-g++} -fpermissive $flags3 -c "$file" -o "$out/xr/$(basename "$file").o"
done < "$out/files"
# Parts never reached here (panels, the skybox) stay unlinked; reaching one stops the test.
${CXX:-g++} $flags3 ${SHELL_DEFS--DOVERLAP_KNOWN} "$here/HeadsetTest.cpp" "$out"/xr/*.o -Wl,--gc-sections \
  -Wl,--unresolved-symbols=ignore-all -no-pie -ldl -lpthread -o "$out/headset"
"$out/headset" today > "$out/headset.txt" || { tail -3 "$out/headset.txt"; echo "FAIL the stand-in headset stopped the shell"; exit 1; }
diff "$here/headset-today.txt" "$out/headset.txt" > "$out/diff.txt" || { head -20 "$out/diff.txt"; echo "FAIL switched off, what the headset is asked has changed"; exit 1; }
echo "ok   switched off, the headset is asked what it is today ($(wc -l < "$out/headset.txt") lines)"
"$out/headset" on
"$out/headset" turn
# 5. The engine's half with real threads, under a thread checker.
${CXX:-g++} -std=c++20 -O1 -g -fsanitize=thread $flags -I "$shell/app/src/main/cpp" "$here/ThreadsTest.cpp" \
  "$src/wolvic/browser/vr/wvr_api.cc" "$src/wolvic/browser/vr/wvr_overlap_waiter.cc" -o "$out/threads"
# The checker can't run with a randomised memory layout on newer Linux; this affects only this program.
setarch "$(uname -m)" -R "$out/threads"
