#!/bin/sh
# Softer edges: what we make of a driver's answers. ANGLE's and the engine's own headers, no GPU.
# Usage: tests/foveation/test.sh <third_party/angle> <chromium/src>
set -eu
here=$(cd "$(dirname "$0")" && pwd)
out=$(mktemp -d)
trap 'rm -r "$out"' EXIT
c++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  -I"$1/include" -I"$1/src" -I"$1/src/common" -I"$2" "$here/FoveationTest.cpp" -o "$out/test"
"$out/test"
