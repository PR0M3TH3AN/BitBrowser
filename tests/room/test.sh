#!/bin/sh
# Host-only check of where windows stand in the room (wolvic 0148). Argument: the patched Wolvic source root.
# VRB, ANDROID_HOME or NDK_INCLUDE, and OPENXR_INCLUDE as in tests/overlap/test.sh, whose stand-ins it shares.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cpp="$1/app/src/main/cpp"
c++ -std=c++17 -Wall -Wextra -Werror -I"$cpp" "$here/RoomTest.cpp" -o "$work/room"
"$work/room"
# What a flat layer tells the headset, with the app's own file.
xr="$1/app/src/openxr/cpp"
vrb=${VRB:-$cpp/vrb}
gles=${NDK_INCLUDE:-$(ls -d "${ANDROID_HOME:-$HOME/Android/Sdk}"/ndk/*/toolchains/llvm/prebuilt/*/sysroot/usr/include 2>/dev/null | tail -1)}
[ -f "$gles/GLES3/gl3.h" ] || { echo "FAIL no Android NDK: set ANDROID_HOME or NDK_INCLUDE"; exit 1; }
openxr=${OPENXR_INCLUDE:-$(find "${GRADLE_USER_HOME:-$HOME/.gradle}/caches" -path '*openxr_loader*/include/openxr/openxr.h' 2>/dev/null | head -1 | sed 's,/openxr/openxr.h$,,')}
[ -f "$openxr/openxr/openxr.h" ] || { echo "FAIL no OpenXR headers: build the app once, or set OPENXR_INCLUDE"; exit 1; }
mkdir -p "$work/ndk/vrb"
for d in EGL GLES2 GLES3 KHR jni.h; do ln -s "$gles/$d" "$work/ndk/$d"; done
ln -s "$(cd "$vrb" && pwd)/include" "$work/ndk/vrb/include"
stubs="$here/../overlap/shellstubs"
# Parts never reached here stay unlinked; reaching one stops the test.
c++ -std=c++17 -O1 -w -fpermissive -ffunction-sections -D__ANDROID__ -DANDROID -DCHROMIUM -DOCULUSVR -DOPENXR \
  -DXR_USE_PLATFORM_ANDROID -DXR_USE_GRAPHICS_API_OPENGL_ES -include onlaptop.h -I"$stubs" -I"$xr" -I"$cpp" \
  -I"$vrb/include" -I"$openxr" -idirafter "$work/ndk" "$here/LayerTest.cpp" "$xr/OpenXRLayers.cpp" \
  "$xr/OpenXRSwapChain.cpp" "$xr/OpenXRExtensions.cpp" "$cpp/VRLayer.cpp" $(ls "$vrb"/src/*.cpp | grep -v 'Android\|SharedEGL\|EGLError\|FileReaderBasic') \
  -Wl,--gc-sections -Wl,--unresolved-symbols=ignore-all -no-pie -ldl -lpthread -o "$work/layer"
"$work/layer"
c++ -std=c++17 -O1 -w -fpermissive -ffunction-sections -D__ANDROID__ -DANDROID -include onlaptop.h -I"$stubs" -I"$cpp" \
  -I"$vrb/include" -idirafter "$work/ndk" "$here/ApartTest.cpp" $(ls "$vrb"/src/*.cpp | grep -v 'Android\|SharedEGL\|EGLError\|FileReaderBasic') \
  -Wl,--gc-sections -Wl,--unresolved-symbols=ignore-all -no-pie -ldl -lpthread -o "$work/apart"
"$work/apart"
