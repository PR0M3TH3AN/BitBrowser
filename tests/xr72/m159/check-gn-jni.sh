#!/bin/sh
# Check the M159 build adapter in a scratch copy of the ported files.
set -eu
here=$(CDPATH='' cd -- "$(dirname "$0")" && pwd)
src=$(realpath "${1:?path to M159 after the integrated port, before gn-jni.patch}")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/build/config/android"
cp "$src/build/config/android/rules.gni" "$tmp/build/config/android/"
cp -R "$src/wolvic" "$tmp/"
git -C "$tmp" apply --whitespace=error "$here/gn-jni.patch"
python3 - "$tmp" <<'PY'
from pathlib import Path
import re, sys
tmp = Path(sys.argv[1])
gn = (tmp / 'wolvic/BUILD.gn').read_text()
assert 'disable_variants' not in gn and 'enable_definition_macros' not in gn
assert 'generate_blink = false' in gn and 'attribution_internals_resources.pak' not in gn
assert 'generate_final_jni(_jni_srcjar_target)' in (tmp / 'build/config/android/rules.gni').read_text()
classes = {p.stem for p in (tmp / 'wolvic/java').rglob('*.java') if '@NativeMethods' in p.read_text()}
assert len(classes) == 14, classes
for path in (tmp / 'wolvic').rglob('*.cc'):
    source = path.read_text()
    for name in re.findall(r'^DEFINE_JNI\((\w+)\)', source, re.M):
        assert f'#include "wolvic/jni_headers/{name}_jni.h"' in source, path
        classes.remove(name)
assert not classes, classes
print('M159 GN patch and 14 JNI definitions checked')
PY
git -C "$tmp" apply --check "$here"/../../../patches/chromium/007[23]-*.patch
