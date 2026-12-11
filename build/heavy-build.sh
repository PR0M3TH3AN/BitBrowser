#!/bin/sh
# BitBrowser's builds take the machine's one heavy-run lock (NSWP fleet rule 14,
# scripts/heavy.sh at 52e0629): one heavy run at a time across every project.
# A Chromium build runs for hours, so this waits as long as it takes (no -w).
#
#   sh ~/bitbrowser-build/heavy-build.sh <command...>
#
# Builds run at nice 19 with idle I/O; pass -j 5 (or fewer) to autoninja.
#
# It also runs the command in a memory-capped group of its own (bitblocks-capped,
# in ~/.local/bin; MemoryMax 8G, swap 1G, set by BITBLOCKS_MEMORY_MAX and
# BITBLOCKS_SWAP_MAX). On 2026-12-10 an engine link ran the 15 GB stand-in laptop
# out of memory, and the kernel's kill took the Claude app down with it. Capped,
# going over stops only the build.
CAP=""
if command -v bitblocks-capped >/dev/null 2>&1; then CAP="bitblocks-capped"; fi
if [ -n "$BITBLOCKS_HEAVY_HELD" ]; then exec $CAP ionice -c3 nice -n 19 "$@"; fi
LOCK="${BITBLOCKS_HEAVY_LOCK:-$HOME/.cache/bitblocks-heavy.lock}"
mkdir -p "$(dirname "$LOCK")"
export BITBLOCKS_HEAVY_HELD=1
if ! flock -n "$LOCK" true 2>/dev/null; then
  echo "heavy run: BitBrowser build waiting for another heavy run on this machine (lock $LOCK, $(date -Is))" >&2
fi
exec flock "$LOCK" $CAP ionice -c3 nice -n 19 "$@"
