#!/bin/sh
# Pass one or both source roots, after applying the normal BitBrowser series.
set -eu
here=$(CDPATH='' cd -- "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
test -n "${WVRROOT:-}${SHELLROOT:-}" || {
  echo "Set WVRROOT to Chromium src and/or SHELLROOT to the Wolvic root" >&2
  exit 2
}
# Copy only files touched by each patch. Keep the caller's checkout intact.
trial() {
  root=$1
  shift
  for patch do
    for src in $(sed -n 's/^--- a\///p' "$here/$patch"); do
      mkdir -p "$(dirname "$src")"
      cp "$root/$src" "$src"
    done
    git apply "$here/$patch"
  done
}
if test -n "${WVRROOT:-}"; then
  WVRROOT=$(realpath "$WVRROOT")
  (
    cd "$work"
    trial "$WVRROOT" early-fence.patch
    python3 "$here/extract.py"
    g++ -std=c++20 -Wall -Wextra -Werror -Wno-unused-parameter -I. -I"$WVRROOT" "$here/test.cpp" -o fence
    ./fence
  )
fi
if test -n "${SHELLROOT:-}"; then
  SHELLROOT=$(realpath "$SHELLROOT")
  (
    cd "$work"
    trial "$SHELLROOT" eye-triangle.patch world-refresh.patch
    python3 "$here/wiring.py" .
    g++ -std=c++17 -Wall -Wextra -Werror -Iapp/src/openxr/cpp "$here/refresh-test.cpp" -o refresh
    ./refresh
    cp "$here/eye/test.cpp" .
    sh "$here/eye/test.sh"
  )
fi
