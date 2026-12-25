#!/bin/sh
# Whose saved data is kept, and that a visitor's own clearing always wins:
# sh tests/keep/test.sh <chromium/src, patched>
set -e
here=$(cd "$(dirname "$0")" && pwd)
src=${1:?usage: test.sh <chromium/src>}
out=$(mktemp -d)
trap 'rm -r "$out"' EXIT
${CXX:-g++} -std=c++20 -Wall -Werror -I "$src" "$here/KeptSitesTest.cpp" -o "$out/keep"
"$out/keep"
python3 - "$src" <<'PY'
import re, sys
src = sys.argv[1]
c = re.sub(r"\s+", " ", open(src + "/wolvic/wolvic_browser_context.cc").read())
# The storage itself hears of it, not only the page.
assert "IsStoragePersistent(const GURL& origin) override { return bitbrowser::IsKeptSite(" in c
assert "storage_policy_ = base::MakeRefCounted<KeptSitesPolicy>();" in c
# "Protected" is the one word that would hold data back from a clearing, and "All User Data"
# asks for both kinds anyway.
assert "IsStorageProtected(const GURL& origin) override { return false; }" in c
assert "ORIGIN_TYPE_UNPROTECTED_WEB | content::BrowsingDataRemover::ORIGIN_TYPE_PROTECTED_WEB" in c
print("Clearing reaches the kept sites too.")
PY
