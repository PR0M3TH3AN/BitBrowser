#!/usr/bin/env python3
"""BitBrowser's openness rules, checked on every PR (docs/agents.md).

Looks at code BitBrowser adds: lines added by patches/**/*.patch, and tools/.
Fails on: a secret; signer or payment code in the browser; "Meta" or "Quest"
in the app's name. Docs are not checked: they may name what the rules forbid.

Usage: python3 tools/openness-check.py [repo root]
"""
import pathlib
import re
import sys

RULES = [
    ("a secret", re.compile(
        r"nsec1[02-9ac-hj-np-z]{20,}|sk-ant-[A-Za-z0-9_-]{10,}|AKIA[0-9A-Z]{16}"
        r"|-----BEGIN [A-Z ]*PRIVATE KEY-----|ghp_[A-Za-z0-9]{30,}")),
    ("signer or payment code (the owner's rule: none in the browser)", re.compile(
        r"(?i)\b(signEvent|signSchnorr|schnorr\.sign|getPrivateKey|nsecToHex"
        r"|bolt11|lnurl|webln|lightning:|sendPayment|payInvoice)\b"
        r"|window\.nostr\s*=")),
    ("\"Meta\" or \"Quest\" in the app's name", re.compile(
        r"(?i)name=\"(app_name|app_label)\"[^>]*>[^<]*\b(meta|quest)\b")),
]


def added_lines(path: pathlib.Path):
    is_patch = path.suffix == ".patch"
    for n, line in enumerate(path.read_text(errors="replace").splitlines(), 1):
        if is_patch:
            if not line.startswith("+") or line.startswith("+++"):
                continue
            line = line[1:]
        yield n, line


def main() -> int:
    root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else ".")
    files = sorted(root.glob("patches/**/*.patch")) + sorted(
        p for p in root.glob("tools/**/*") if p.is_file() and p.name != "openness-check.py")
    found = 0
    for path in files:
        for n, line in added_lines(path):
            for what, rule in RULES:
                if rule.search(line):
                    found += 1
                    print(f"{path.relative_to(root)}:{n}: {what}: {line.strip()[:120]}")
    if found:
        print(f"\n{found} line(s) break BitBrowser's openness rules (docs/agents.md).")
        return 1
    print(f"Openness rules: {len(files)} files checked, nothing found.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
