#!/bin/sh
# Checks the build tools that arrive outside git and Gradle against docs/build-inputs.md.
#   sh tools/check-build-inputs.sh <android sdk folder> <wolvic folder>
# Reads only; needs no network. Any difference or missing folder makes it fail.
set -eu
[ $# -eq 2 ] || { echo "usage: $0 <android sdk folder> <wolvic folder>" >&2; exit 2; }
LC_ALL=C; export LC_ALL
failed=0

# One hash for a folder: each file's sha256 and path, and each link's target, sorted.
# package.xml is written by Google's installer and isn't in its archives.
folder_hash() (
  cd "$1"
  { find . -type f ! -name package.xml ! -name '*.pyc' -print0 | sort -z | xargs -0 sha256sum
    find . -type l -printf '%p -> %l\n' | sort; } | sha256sum | cut -c1-64
)

check() { # <folder> <expected hash>
  if [ ! -d "$1" ]; then echo "MISSING  $1"; failed=1; return; fi
  got=$(folder_hash "$1")
  if [ "$got" = "$2" ]; then echo "ok       $1"; else echo "DIFFERS  $1 ($got)"; failed=1; fi
}

check "$1/ndk/27.0.12077973"            05099b409efe909fdfe317930cb35e20e3480c0c1734355f9c4fb8122b22e2a8
check "$1/build-tools/35.0.0"           a8333085f00e20484f9dccb95bca5962c17b5b4ed53d0e1010b568822f54eeb6
check "$1/platforms/android-36"         9ae14fa9b77c6cd829204fcf9e70c06675691d7738921cb438db95a0f2ab2814
check "$1/cmake/3.22.1"                 62b120bf4f6a00d14fad5ad549bfb653c929788b53d787529d5922ff1ab591a1
check "$2/third_party/OVRPlatformSDK"   eeec9fc36ff01a06502c6daeb45af7a7e6a81f85cd3e570a771356ca843e7626

[ "$failed" = 0 ] || { echo "Stop: a build tool isn't the one docs/build-inputs.md describes." >&2; exit 1; }
echo "All five folders match docs/build-inputs.md."
