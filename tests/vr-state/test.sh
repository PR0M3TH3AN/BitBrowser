#!/bin/sh
# The app's own ExternalVR.cpp against a made-up engine (wolvic 0284, 0285). Argument: the patched Wolvic source root.
# Needs its vrb submodule (or VRB=<path of one>) and a JDK in JAVA_HOME.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
src="$1/app/src/main/cpp"
vrb=${VRB:-$src/vrb}
if [ ! -f "$vrb/include/vrb/Matrix.h" ] || [ ! -f "${JAVA_HOME:-}/include/jni.h" ]; then
  echo "VR state: NOT RUN, vrb or the JDK's jni.h is missing" >&2
  exit 2
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
later=
if grep -q 'OnEnterWebXR(const std::function' "$src/VRBrowser.h"; then later=-DANSWERS_LATER; fi
run() {
  c++ -std=c++17 -w -fpermissive -include "$here/stand-ins/before.h" -D__ANDROID__ -DCHROMIUM -DOPENXR -DOCULUSVR $later \
    -I"$here/stand-ins" -I"$src" -I"$vrb/include" -I"$JAVA_HOME/include" -I"$JAVA_HOME/include/linux" \
    "$here/$1.cpp" "$src/ExternalVR.cpp" -Wl,--unresolved-symbols=ignore-all -pthread -o "$work/$1"
  timeout 60 "$work/$1"
}
if grep -q VrLeft "$src/VrHold.h"; then run LeaveTest; fi
if [ -n "$later" ]; then run EntryTest; fi
