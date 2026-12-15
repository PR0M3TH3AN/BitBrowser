#!/usr/bin/env python3
"""The drop page keeps one log per play session under sessions/, with headset.log a link to the
newest; every browser line carries its date; perf.jsonl names each world's session. Files in a
temporary folder; the push goes through a loopback port.

    python3 tests/collector/sessions.py
"""
import datetime
import importlib.util
import json
import os
import sys
import tempfile
import threading
import time
import urllib.request
from http.server import ThreadingHTTPServer
from pathlib import Path

problems = []
with tempfile.TemporaryDirectory() as folder:
    out = os.path.join(folder, "headset.log")
    with open(out, "w") as f:
        f.write("E 14:22:54.471 debuglog started, pid 1\nE 14:22:55.000 an old line\n")
    os.utime(out, (1797000000, 1797000000))
    sys.argv = [sys.argv[0], out]
    spec = importlib.util.spec_from_file_location(
        "log_collector", Path(__file__).resolve().parents[2] / "tools" / "log-collector.py")
    c = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(c)
    sessions = os.path.join(folder, "sessions")
    t = datetime.datetime(2026, 12, 15, 14, 0, 0).timestamp()

    # 1. The old single file is kept whole; the first push begins a session.
    c.write_log("E 14:00:00.100 debuglog started, pid 2\nE 14:00:01.000 page one\n", now=t)
    kept = [n for n in os.listdir(sessions) if n.startswith("until-")]
    if len(kept) != 1 or "an old line" not in open(os.path.join(sessions, kept[0])).read():
        problems.append("the old log wasn't kept whole: " + str(os.listdir(sessions)))
    first = c.session_name()
    if first != "20261215-140000.log" or not os.path.islink(out) or os.path.basename(os.path.realpath(out)) != first:
        problems.append(f"first session {first}, link {os.path.realpath(out)}")
    text = open(out).read()
    if "E 12-15 14:00:01.000 page one" not in text:
        problems.append("a line wasn't dated: " + repr(text))

    # 2. Pushes a minute apart stay in it.
    c.write_log("E 14:01:00.000 page two\n", now=t + 60)
    if c.session_name() != first:
        problems.append("a push a minute later began a new session")

    # 3. BitBrowser restarts: the lines before go to the old session, the start begins a new one.
    c.write_log("E 14:02:00.000 last of pid 2\nE 14:02:05.000 debuglog started, pid 3\nE 14:02:06.000 page three\n",
                now=t + 130)
    second = c.session_name()
    old_text = open(os.path.join(sessions, first)).read()
    new_text = open(os.path.join(sessions, second)).read()
    if second == first or "last of pid 2" not in old_text or not new_text.startswith("E 12-15 14:02:05.000 debuglog started"):
        problems.append(f"restart split wrong: {first} / {second}: {new_text[:60]!r}")
    # The system log's copy of the start line begins nothing.
    c.write_log("L 12-15 14:02:07.000 1 1 I x: debuglog started, pid 3\n", now=t + 140)
    if c.session_name() != second:
        problems.append("the system log's copy of the start began a session")

    # 4. Ten minutes and more of silence: a new session.
    c.write_log("E 14:20:00.000 back after a pause\n", now=t + 1200)
    third = c.session_name()
    if third == second or third != "20261215-142000.log":
        problems.append("silence didn't begin a session: " + third)

    # 5. Lines from before midnight, received after it, keep their own day.
    late = datetime.datetime(2026, 12, 16, 0, 0, 30).timestamp()
    if c.date_lines("E 23:59:58.000 x\nE 00:00:10.000 y\nL 12-15 23:59:58.000 z\n", late) != \
            "E 12-15 23:59:58.000 x\nE 12-16 00:00:10.000 y\nL 12-15 23:59:58.000 z\n":
        problems.append("midnight dating wrong")

    # 6. Through the server: a world's summary names its session in perf.jsonl.
    c.PERF = os.path.join(folder, "perf.jsonl")
    c.note = lambda *a: None
    server = ThreadingHTTPServer(("127.0.0.1", 0), c.Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    world = json.dumps({"title": "W", "url": "https://w.example/", "fps": 72})
    body = ("E " + time.strftime("%H:%M:%S") + ".000 perfworld " + world + "\n").encode()
    urllib.request.urlopen(urllib.request.Request(
        f"http://127.0.0.1:{server.server_address[1]}/push", data=body, method="POST")).read()
    # The kit meter's visit line lands in perfmeter.jsonl, with its session; a line of another
    # format, or the system log's copy, doesn't.
    c.METER_VISITS = os.path.join(folder, "perfmeter.jsonl")
    visit = json.dumps({"format": "nswp-meter-visit/1", "label": "W", "runs": [{"fps": 72}]})
    stamp = time.strftime("%H:%M:%S")
    body = ("E " + stamp + ".100 perfmeter " + visit + "\n"
            + "E " + stamp + ".200 perfmeter " + json.dumps({"format": "other/1"}) + "\n"
            + "L 12-15 " + stamp + ".300 1 1 I x: perfmeter " + visit + "\n").encode()
    urllib.request.urlopen(urllib.request.Request(
        f"http://127.0.0.1:{server.server_address[1]}/push", data=body, method="POST")).read()
    meter = [json.loads(x) for x in open(c.METER_VISITS).read().splitlines()]
    if len(meter) != 1 or meter[0].get("label") != "W" or meter[0].get("session") != c.session_name():
        problems.append("perfmeter.jsonl: " + str(meter))
    server.shutdown()
    rec = json.loads(open(c.PERF).read().splitlines()[0])
    if rec.get("session") != c.session_name() or rec.get("fps") != 72:
        problems.append("perf record: " + str(rec))
    if "perfworld" not in open(out).read():
        problems.append("the pushed line isn't in the session headset.log points at")

if problems:
    print("FAIL:\n  " + "\n  ".join(problems))
    sys.exit(1)
print("ok: the old log kept; sessions split on a start and on 10 minutes' silence; lines dated; perf and perfmeter name their session")
