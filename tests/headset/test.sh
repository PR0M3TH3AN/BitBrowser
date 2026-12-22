#!/bin/sh
# The headset's name for our own pages: sh tests/headset/test.sh <chromium/src, patched>
set -e
here=$(cd "$(dirname "$0")" && pwd)
src=${1:?usage: test.sh <chromium/src>}
out=$(mktemp -d)
trap 'rm -r "$out"' EXIT
${CXX:-g++} -std=c++20 -Wall -Werror -I "$src" "$here/HeadsetNameTest.cpp" -o "$out/headset"
"$out/headset"
