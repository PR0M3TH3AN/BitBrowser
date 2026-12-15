#!/usr/bin/env python3
"""A world's frame-rate summary ("perfworld", wolvic 0047) reaches perf.jsonl and the /perf page:
only the browser's own events count, every value is escaped, and a world's query never shows.
Served on a loopback port only.

    python3 tests/collector/perf_page.py
"""
import importlib.util
import json
import os
import sys
import tempfile
import threading
import urllib.request
from http.server import ThreadingHTTPServer
from pathlib import Path

problems = []
with tempfile.TemporaryDirectory() as folder:
    log = os.path.join(folder, "headset.log")
    sys.argv = [sys.argv[0], log]  # the collector reads its log name from argv
    spec = importlib.util.spec_from_file_location(
        "log_collector", Path(__file__).resolve().parents[2] / "tools" / "log-collector.py")
    collector = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(collector)
    collector.note = lambda *a: None

    gallery = {"url": "https://worlds.example/gallery?key=secret#frag", "title": "The <b>Gallery</b>",
               "naddr": "naddr1qqxnzdesxqmnxvpexqunzvpc", "end": 1765779600000, "seconds": 100,
               "fps": 71.9, "fps_low1": 24.1, "missed": 12, "page_fps": 36.0, "gpu": 80, "cpu": None,
               "pss_peak_mb": 900, "battery_temp_c": 36.5, "cost_max_us": 14}
    body = "\n".join([
        "E 12:00:00.000 perf fps=72 missed=0",
        "E 12:00:01.000 perfworld " + json.dumps(gallery),
        # The system log's copy of the same event is not a second visit.
        "L 12-15 12:00:01.000 I BitBrowserDebugLog: 12:00:01.000 perfworld " + json.dumps(gallery),
        "E 12:00:02.000 perfworld {not json",
        "E 12:00:03.000 perfworld [1, 2]",
        "E 12:00:04.000 perfworld " + json.dumps({"url": "javascript:alert(1)", "title": 5, "fps": "x",
                                                    "end": True}),
    ]) + "\n"
    worlds = collector.perf_worlds(body)
    if len(worlds) != 2:
        problems.append(f"expected 2 worlds, got {len(worlds)}")

    server = ThreadingHTTPServer(("127.0.0.1", 0), collector.Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    base = f"http://127.0.0.1:{server.server_address[1]}"

    with urllib.request.urlopen(base + "/perf") as r:
        if "No worlds yet" not in r.read().decode():
            problems.append("an empty /perf should say there are no worlds yet")

    req = urllib.request.Request(base + "/push", data=body.encode(), method="POST")
    with urllib.request.urlopen(req) as r:
        if r.status != 200:
            problems.append("push failed")
    with open(collector.PERF, encoding="utf-8") as f:
        kept = [json.loads(line) for line in f]
    if len(kept) != 2 or kept[0]["title"] != "The <b>Gallery</b>":
        problems.append("perf.jsonl should hold the two worlds: " + repr(kept))

    with urllib.request.urlopen(base + "/perf") as r:
        if not r.headers["Content-Type"].startswith("text/html"):
            problems.append("wrong type")
        page = r.read().decode()
    for want in ("The &lt;b&gt;Gallery&lt;/b&gt;", "worlds.example/gallery", "71.9", "24.1", "36.0",
                 "80%", "900 MB", "36.5 °C", "naddr1qqxnzdesxq…", "javascript:"):
        if want not in page:
            problems.append("missing from /perf: " + want)
    for never in ("<b>Gallery", "secret", "#frag", "alert(1)"):
        if never in page:
            problems.append("on /perf but must not be: " + never)
    if page.index("javascript:") > page.index("Gallery"):
        problems.append("newest first: the last pushed world should be the first row")
    with urllib.request.urlopen(base + "/") as r:
        if 'href="/perf"' not in r.read().decode():
            problems.append("the drop page should link to /perf")
    server.shutdown()

if problems:
    print("FAIL")
    for p in problems:
        print(" -", p)
    sys.exit(1)
print("ok: perfworld rows reach perf.jsonl and /perf, escaped, without queries")
