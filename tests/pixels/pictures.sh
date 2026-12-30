#!/bin/sh
set -eu
here=$(cd "$(dirname "$0")" && pwd)
src=${1:?usage: pictures.sh PATCHED_CHROMIUM_SRC}
out=$(mktemp -d)
trap 'rm -r "$out"' EXIT
${CXX:-g++} -std=c++20 -Wall -Wextra -Werror -I "$src" "$here/PictureTest.cpp" "$src/gpu/command_buffer/common/bitbrowser_picture.cc" -o "$out/pictures"
"$out/pictures"
d=$src/gpu/command_buffer/service/gles2_cmd_decoder_passthrough_doers.cc
test "$(grep -c 'bitbrowser_sample_.Draw(' "$d")" = 7
test "$(grep -c 'bitbrowser_sample_.Flush(' "$d")" = 2
test "$(grep -c 'bitbrowser_sample_.DiscardDepth(' "$d")" = 2
grep -q 'GL_TEXTURE_WORLD_PICTURE_BITBROWSER, 2' "$src/third_party/blink/renderer/platform/graphics/gpu/xr_webgl_drawing_buffer.cc"
grep -q 'count("splitPictures"' "$src/wolvic/renderer/bitbrowser_nswp_bridge.cc"
echo "PASS XR picture sample and decoder hooks"
