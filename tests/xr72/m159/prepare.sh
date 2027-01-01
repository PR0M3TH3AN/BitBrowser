#!/bin/sh
# Validate both patch stacks against unmodified Chromium inputs. No downloads.
set -eu
if [ "$#" -ne 5 ]; then
  echo "Usage: $0 src158 m158.patch src159 angle159 output.patch" >&2
  exit 2
fi
xr=$(CDPATH='' cd -- "$(dirname "$0")/.." && pwd)
old=$(realpath "$1")
patch=$(realpath "$2")
next=$(realpath "$3")
angle=$(realpath "$4")
output=$5
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

check_hash() {
  actual=$(sha256sum < "$1" | cut -d' ' -f1)
  if [ "$actual" != "$2" ]; then
    echo "Unexpected patch digest for $1: $actual" >&2
    exit 1
  fi
}
check_hash "$patch" ad6c490263eba308ff70205d578a07f6ea4498e557056883a9d8b2355a22687a
copy_inputs() {
  while read -r flags path; do
    case "$flags" in
      =*) mkdir -p "$2/$(dirname "$path")"
          cp "$1/$path" "$2/$path" ;;
    esac
  done < "$xr/m158/files.txt"
}
copy_inputs "$old" "$work/browser"
git -C "$work/browser" apply --whitespace=nowarn "$patch"
for target in 159 159-xr; do
  python3 "$xr/m158/port.py" --target "$target" "$old" "$work/browser" "$next" "$work/$target.patch"
  copy_inputs "$next" "$work/$target"
  git -C "$work/$target" apply --whitespace=nowarn "$work/$target.patch"
done
git -C "$work/159" apply "$xr/early-fence.patch" "$xr/foveation-followup.patch"
diff -rq "$work/159" "$work/159-xr"
check_hash "$work/159-xr.patch" 413eff5b4e3825199fe7efc64d08ea2ac8194759c1d57f5019bdb276d8f6a94d
git -C "$next" apply --check --whitespace=nowarn "$work/159-xr.patch"
git -C "$angle" apply --check "$xr/m158/angle.patch"
(set -C; cat "$work/159-xr.patch" > "$output")
sha256sum "$output"
