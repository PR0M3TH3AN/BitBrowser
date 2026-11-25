#!/bin/sh
# BitBrowser's builds take the machine's one heavy-run lock (NSWP fleet rule 14,
# scripts/heavy.sh at 52e0629): one heavy run at a time across every project.
# A Chromium build runs for hours, so this waits as long as it takes (no -w).
#
#   sh ~/bitbrowser-build/heavy-build.sh <command...>
#
# Builds run at nice 19 with idle I/O; pass -j 5 (or fewer) to autoninja.
if [ -n "$BITBLOCKS_HEAVY_HELD" ]; then exec ionice -c3 nice -n 19 "$@"; fi
LOCK="${BITBLOCKS_HEAVY_LOCK:-$HOME/.cache/bitblocks-heavy.lock}"
mkdir -p "$(dirname "$LOCK")"
export BITBLOCKS_HEAVY_HELD=1
if ! flock -n "$LOCK" true 2>/dev/null; then
  echo "heavy run: BitBrowser build waiting for another heavy run on this machine (lock $LOCK, $(date -Is))" >&2
fi
exec flock "$LOCK" ionice -c3 nice -n 19 "$@"
