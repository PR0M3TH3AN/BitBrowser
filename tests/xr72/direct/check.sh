#!/bin/sh
# Check stock inputs in a temporary directory. No engine build or source changes.
set -eu
here=$(CDPATH='' cd -- "$(dirname "$0")" && pwd)
engine=$(realpath "${1:?M159 XR Chromium src}")
shell=$(realpath "${2:?Wolvic with normal series through 0290, no eye trial}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for part in engine shell; do
  root=$engine
  dest=wolvic/browser/vr
  if [ "$part" = shell ]; then root=$shell; dest=app/src/main/cpp; fi
  patch=$here/$part.patch
  for path in $(sed -n 's/^--- a\///p' "$patch"); do
    mkdir -p "$work/$part/$(dirname "$path")"
    cp "$root/$path" "$work/$part/$path"
  done
  git -C "$work/$part" apply "$patch"
  cp "$here/DirectPair.h" "$work/$part/$dest/"
done
cp "$here/DirectEyes.h" "$work/shell/app/src/main/cpp/"
cd "$work"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -fsyntax-only "$here/protocol-test.cpp"
python3 "$here/wiring.py"
git -C "$shell" apply --check "$here/enable-private.patch"
if [ -n "${ANDROID_CXX:-}" ]; then
  # Set ANDROID_CXX to the full API 26+ arm64 clang++ wrapper path.
  for vr in engine/wolvic/browser/vr shell/app/src/main/cpp; do
    "$ANDROID_CXX" -std=c++17 -DCHROMIUM=1 -I"$vr" -fsyntax-only -x c++ - <<'CPP'
#include <cstddef>
#include "moz_external_vr.h"
using Shared = mozilla::gfx::VRExternalShmem;
static_assert(offsetof(Shared, geckoMutex) == 48);
static_assert(offsetof(Shared, direct) == 44688);
static_assert(sizeof(Shared) == 44728);
CPP
  done
  for option in '' '-DSTORE_BUILD' '-DBITBROWSER_PRIVATE_EYE_TRIANGLE=1' '-DBITBROWSER_PRIVATE_EYE_RECT=1'; do
    active=0
    if [ -z "$option" ]; then active=1; fi
    "$ANDROID_CXX" -std=c++17 -DOPENXR -DOCULUSVR -DCHROMIUM=1 -DBITBROWSER_PRIVATE_DIRECT=1 \
      -DEXPECT_ACTIVE="$active" $option -Ishell/app/src/main/cpp -Wall -Wextra -Werror -fsyntax-only -x c++ - <<'CPP'
#include "DirectEyes.h"
#include "moz_external_vr.h"
static_assert(BITBROWSER_DIRECT_EYES == EXPECT_ACTIVE);
#if BITBROWSER_DIRECT_EYES
void probe(mozilla::gfx::VRExternalShmem* p) {
  bitbrowser::DirectEyes eyes;
  if (eyes.Start(p, 1, 2, 3360, 1760)) eyes.Drawn(true);
  eyes.Finish(p, 1);
}
#endif
CPP
  done
  echo 'PASS Android headers, private import and incompatible build gates'
fi
