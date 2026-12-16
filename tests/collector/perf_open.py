#!/usr/bin/env python3
"""A visit still going on is written every minute marked "open" (wolvic 0062); /perf keeps each
visit's newest record only, and says when it's still open. No network.

    python3 tests/collector/perf_open.py
"""
import importlib.util
import os
import sys
import tempfile
from pathlib import Path

problems = []
with tempfile.TemporaryDirectory() as folder:
    sys.argv = [sys.argv[0], os.path.join(folder, "headset.log")]
    spec = importlib.util.spec_from_file_location(
        "log_collector", Path(__file__).resolve().parents[2] / "tools" / "log-collector.py")
    collector = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(collector)

    field = "https://combat.example/"
    worlds = [
        {"url": "https://a.example/", "title": "A", "start": 1, "end": 2},
        {"open": True, "url": field, "title": "Field", "start": 10, "end": 70, "fps": 9},
        {"open": True, "url": field, "title": "Field", "start": 10, "end": 130, "fps": 7},
        {"url": "https://b.example/", "title": "B", "start": 20, "end": 30},
        {"open": True, "url": "https://killed.example/", "title": "Killed", "start": 40, "end": 100},
        {"url": "https://old.example/", "title": "No start"},
        {"url": "https://old.example/", "title": "No start"},
    ]
    kept = collector.latest_visits(worlds)
    titles = [(w["title"], w.get("end")) for w in kept]
    if titles != [("A", 2), ("Field", 130), ("B", 30), ("Killed", 100), ("No start", None), ("No start", None)]:
        problems.append(f"newest per visit: {titles}")

    worlds.append({"url": field, "title": "Field", "start": 10, "end": 190, "fps": 6})
    kept = collector.latest_visits(worlds)
    fields = [w for w in kept if w.get("url") == field]
    if len(fields) != 1 or fields[0].get("open") or fields[0]["end"] != 190:
        problems.append(f"the final summary didn't supersede: {fields}")

    page = collector.perf_page(kept)
    if "Killed (still open)" not in page or "Field (still open)" in page:
        problems.append("the page doesn't say which visits are still open")

print("ok: each visit's newest record; open ones marked" if not problems else "\n".join(problems))
sys.exit(1 if problems else 0)
