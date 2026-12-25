#!/usr/bin/env python3
"""BitBrowser's release rules that a computer can check (docs/release-safety.md).

  release-check.py
      The table in docs/releases.md is sound, what the feed and the test page offer isn't known to
      crash, "First time" there is the newest build that has been seen starting, and the landing page is the one made from its source.
  release-check.py offer BUILD --way-back BUILD [--first-try] [--since COMMIT] [--together WHY]
      May BUILD be offered? --first-try: it is offered to be tried, and the offer says that nobody
      has started it. Its number must then be above those of the builds on origin/main's page.
      --since: the commit of the build before it; engine and app changes together fail, unless
      --together says why they can't be apart.
  release-check.py memory WOLVIC CHROMIUM
      The two source trees lay out the memory they share alike (moz_external_vr.h), and the engine's
      VRManager.java says the same numbers.

It can't tell whether a build starts. Only a headset can.
"""
import argparse
import difflib
import json
import pathlib
import re
import subprocess
import sys

COLUMNS = ["build", "code", "of", "tests", "starts", "state", "who"]
STATES = {"confirmed", "untried", "crashed"}


def table(text):
    rows = {}
    for line in text.splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if not line.startswith("| 20"):
            continue
        if len(cells) != len(COLUMNS):
            raise ValueError(f"a line needs {len(COLUMNS)} cells: {line}")
        row = dict(zip(COLUMNS, cells))
        if row["build"] in rows:
            raise ValueError(f"{row['build']} is there twice")
        rows[row["build"]] = row
    if not rows:
        raise ValueError("no builds in the table")
    return rows


def sound(rows):
    for name, r in rows.items():
        if not r["code"].isdigit():
            yield f"{name}: the version code isn't a number"
        if r["state"] not in STATES:
            yield f"{name}: the state is one of {', '.join(sorted(STATES))}"
        if not re.fullmatch(r"some|\d+", r["starts"]):
            yield f"{name}: Quest starts is a number or 'some'"
        elif r["state"] == "confirmed" and r["starts"] in ("0", "1"):
            yield f"{name}: confirmed needs two starts"
        if r["state"] != "untried" and not r["who"]:
            yield f"{name}: who saw it, and when?"
        if r["of"] != "own" and r["of"] not in rows:
            yield f"{name}: the build it is made from isn't in the table"


def site(rows, feed, page):
    name = re.sub(r"^bitbrowser-dev-|\.apk$", "", feed["name"])
    if name not in rows:
        yield f"the feed offers {name}, which isn't in the table"
    elif rows[name]["state"] == "crashed":
        yield f"the feed offers {name}, which crashes at startup"
    if feed["url"] not in page:
        yield "the test page (site/test/index.html) and the feed don't offer the same file"


def first_time(rows, page):
    """Somebody new gets the newest build that has been seen starting, never one to be tried."""
    part = re.search(r'id="first".*?</section>', page, re.S)
    names = set(re.findall(r"/bitbrowser-dev-(20[0-9a-z-]+)\.apk", part[0])) if part else set()
    if len(names) != 1:
        yield 'the test page\'s "First time" list doesn\'t offer one build'
        return
    name = names.pop()
    if rows.get(name, {}).get("state") != "confirmed":
        yield f'"First time" offers {name}, which hasn\'t been seen starting'
        return
    for other, r in rows.items():
        # A way back has a high number and old code, so only a build of its own is newer.
        if r["state"] == "confirmed" and r["of"] == "own" and int(r["code"]) > int(rows[name]["code"]):
            yield f'"First time" offers {name}, but {other} is newer and has been seen starting too'


def source(page, text):
    """site/build.py draws the floor grid into index.html.in; the rest must be the page as it is."""
    before, grid, after = text.partition("@GRID@")
    drawn = page[len(before):len(page) - len(after)]
    if not grid or not page.startswith(before) or not page.endswith(after) or not re.fullmatch(r"[ML0-9 .-]+", drawn):
        yield "site/index.html isn't what site/build.py makes of index.html.in: change the source, then build"


def above(rows, build, back, live):
    """Whoever has a build from the page can install the new one over it. `live`: the page as it is now."""
    for name in sorted(set(re.findall(r"bitbrowser-dev-(20[0-9a-z-]+)\.apk", live)) - {build, back}):
        if name in rows and build in rows and int(rows[build]["code"]) <= int(rows[name]["code"]):
            yield f"{build} can't be installed over {name}, which the page offers now: its version code isn't higher"


def offer(rows, build, back, first_try):
    for name in (build, back):
        if name not in rows:
            yield f"{name} isn't in the table"
            return
    b, w = rows[build], rows[back]
    if b["tests"] != "pass":
        yield f"{build}: its tests haven't passed"
    if b["state"] == "crashed":
        yield f"{build} crashes at startup"
    if b["state"] == "untried" and not first_try:
        yield f"{build} hasn't been started twice on a headset"
    if w["tests"] != "pass":
        yield f"{back}: the way back's tests haven't passed"
    if int(w["code"]) <= int(b["code"]):
        yield f"{back} can't be installed over {build}: its version code isn't higher"
    if w["state"] != "confirmed" and rows.get(w["of"], {}).get("state") != "confirmed":
        yield f"{back} isn't a build that is known to start, nor made from one"


def mixed(names):
    kinds = {k for n in names for k in ("chromium", "wolvic") if n.startswith(f"patches/{k}/")}
    return len(kinds) == 2


def layout(text):
    """moz_external_vr.h without what doesn't change the layout: comments, pragmas, the engine's guards."""
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)
    out, guards = [], []
    for line in (re.sub(r"\s+", " ", l).strip() for l in text.splitlines()):
        if line.startswith("#if"):
            guards.append(line in ("#if CHROMIUM", "#ifdef CHROMIUM", "#if defined(CHROMIUM)"))
            if guards[-1]:
                continue
        elif line.startswith("#endif") and guards and guards.pop():
            continue
        if line and not line.startswith("#pragma"):
            out.append(line.replace(" && defined(CHROMIUM)", ""))
    return out


def memory(app, engine, manager):
    ours, theirs = layout(app), layout(engine)
    for line in difflib.unified_diff(ours, theirs, "the app", "the engine", lineterm="", n=0):
        yield line
    for name, pattern in (("MEMORY_VERSION", r"kVRExternalVersion = (\d+);"),
                          ("MEMORY_SIZE", r"sizeof\(VRExternalShmem\) == (\d+)")):
        java, header = re.search(name + r" = (\d+);", manager), re.search(pattern, engine)
        if not java or not header or java[1] != header[1]:
            yield f"VRManager.java's {name} isn't the number in moz_external_vr.h"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command")
    o = commands.add_parser("offer")
    o.add_argument("build")
    o.add_argument("--way-back", required=True)
    o.add_argument("--first-try", action="store_true")
    o.add_argument("--since")
    o.add_argument("--together")
    m = commands.add_parser("memory")
    m.add_argument("wolvic", type=pathlib.Path)
    m.add_argument("chromium", type=pathlib.Path)
    args = parser.parse_args()
    if args.command == "memory":
        try:
            found = list(memory((args.wolvic / "app/src/main/cpp/moz_external_vr.h").read_text(),
                                (args.chromium / "wolvic/browser/vr/moz_external_vr.h").read_text(),
                                (args.chromium / "wolvic/java/org/chromium/wolvic/VRManager.java").read_text()))
        except OSError as e:
            found = [str(e)]
        print("\n".join(found) or "The app and the engine lay out their shared memory alike.")
        return 1 if found else 0
    root = pathlib.Path(__file__).resolve().parent.parent
    try:
        rows = table((root / "docs/releases.md").read_text())
        found = list(sound(rows))
        if not found and args.command == "offer":
            found += offer(rows, args.build, args.way_back, args.first_try)
            if args.first_try:
                live = subprocess.run(["git", "-C", root, "show", "origin/main:site/test/index.html"],
                                      check=True, capture_output=True, text=True).stdout
                found += above(rows, args.build, args.way_back, live)
            if args.since:
                names = subprocess.run(["git", "-C", root, "diff", "--name-only", args.since, "HEAD"],
                                       check=True, capture_output=True, text=True).stdout.splitlines()
                if mixed(names) and not args.together:
                    found.append(f"engine and app both changed since {args.since}: one of them at a time")
        elif not found:
            page = (root / "site/test/index.html").read_text()
            found += site(rows, json.loads((root / "site/updates/dev.json").read_text()), page)
            found += first_time(rows, page)
            found += source((root / "site/index.html").read_text(), (root / "site/index.html.in").read_text())
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as e:
        found = [str(e)]
    for one in found:
        print(one)
    if found:
        return 1
    print(f"Release rules: {len(rows)} builds in the table, nothing found.")
    if args.command == "offer":
        print("Say in the first two sentences of the offer whether this build has ever been started.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
