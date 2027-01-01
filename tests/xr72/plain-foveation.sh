#!/bin/sh
# Exercise actual ANGLE GLES setup and readback first with the normal
# BitBrowser series and then with only the private patch, in a scratch tree.
set -eu
here=$(CDPATH='' cd -- "$(dirname "$0")" && pwd)
angle=$(realpath "${1:?ANGLE root with the normal BitBrowser series}")
src=$(realpath "${2:?Chromium root with BitBrowser through 0071}")
headers=$(realpath "${ANGLE_HEADERS:-$angle}")
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
cd "$out"
gl=src/libANGLE/renderer/gl
mkdir -p "$gl"
cp "$angle/$gl"/FoveationGL.h "$angle/$gl"/TextureGL.cpp "$angle/$gl"/TextureGL.h "$gl/"
sed '/^static rx::FoveationAnswer Pass/,$d' "$here/../foveation/FoveationTest.cpp" > driver.h
for plain in 0 1; do
  if [ "$plain" = 1 ]; then git apply "$here/plain-foveation.patch"; fi
  {
    if [ "$plain" = 1 ]; then
      sed -n '/^GLuint TextureGL::getFoveationNotes() const/,/^}/p' "$gl/TextureGL.cpp"
    else
      sed -n 's/^    GLuint getFoveationNotes() const override /GLuint TextureGL::getFoveationNotes() const /p' "$gl/TextureGL.h"
    fi
    sed -n '/^angle::Result TextureGL::syncFoveation(/,/^}/p' "$gl/TextureGL.cpp"
    sed -n '/^GLuint Texture::getFoveatedFeatureBits()/,/^}/p' "$angle/src/libANGLE/Texture.cpp"
  } > methods.h
  c++ -std=c++20 -Wall -Wextra -Werror -DPLAIN="$plain" -I. -Isrc -I"$headers/include" \
    -I"$headers/src" -I"$headers/src/common" -I"$src" "$here/plain-foveation.cpp" -o check
  ./check
done
