#!/bin/sh
# Softer edges: what we make of a driver's answers. ANGLE's and the engine's own headers, no GPU.
# Usage: tests/foveation/test.sh <third_party/angle> <chromium/src>
set -eu
here=$(cd "$(dirname "$0")" && pwd)
# The XR drawing buffer's probe uses this exact gate on its first image.
c++ -std=c++20 -Wall -Wextra -Werror -fsyntax-only -I"$2" "$here/ProbeTest.cpp"
out=$(mktemp -d)
trap 'rm -r "$out"' EXIT
c++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  -I"$1/include" -I"$1/src" -I"$1/src/common" -I"$2" "$here/FoveationTest.cpp" -o "$out/test"
"$out/test"
# The questions the real ANGLE lets through.
sed -n '/^bool ValidateGetTexParameterBase(const Context/,/^}/p' "$1/src/libANGLE/validationES.cpp" |
  sed -n 's/^ *case \(GL_TEXTURE_FOVEATED_[A-Z_]*\):$/"\1",/p' > "$out/allowed.inc"
c++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  -I"$out" -I"$here/stub" -I"$1/include" -I"$1/src" -I"$1/src/common" -I"$2" \
  "$here/AnswerTest.cpp" "$2/gpu/command_buffer/service/bitbrowser_foveation.cc" -o "$out/answer"
"$out/answer"
# Actual opt-in bounds, session end and restoration of the visitor's choice.
c++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  -I"$here/stub" -I"$2" "$here/SessionTest.cpp" \
  "$2/third_party/blink/renderer/platform/exported/bitbrowser_world_frame.cc" -o "$out/session"
"$out/session"
