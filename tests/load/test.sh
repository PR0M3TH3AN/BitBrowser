#!/bin/sh
# Whose speed test is running: sh tests/load/test.sh <chromium/src, patched>
set -e
here=$(cd "$(dirname "$0")" && pwd)
src=${1:?usage: test.sh <chromium/src>}
out=$(mktemp -d)
trap 'rm -r "$out"' EXIT
${CXX:-g++} -std=c++20 -Wall -Werror -I "$src" "$here/LoadOwnerTest.cpp" -o "$out/load"
"$out/load"
