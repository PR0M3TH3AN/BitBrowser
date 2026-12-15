#!/usr/bin/env python3
"""The drop page's /newest.json describes the build /apk serves: its name, size, sha256 and build
time, for BitBrowser Dev's own update check (wolvic 0039). Served on a loopback port only.

    python3 tests/collector/newest_json.py
"""
import hashlib
import importlib.util
import json
import os
import sys
import tempfile
import threading
import urllib.request
from http.server import ThreadingHTTPServer
from pathlib import Path

sys.argv = [sys.argv[0], os.devnull]  # the collector reads its log name and port from argv
spec = importlib.util.spec_from_file_location(
    "log_collector", Path(__file__).resolve().parents[2] / "tools" / "log-collector.py")
collector = importlib.util.module_from_spec(spec)
spec.loader.exec_module(collector)
collector.note = lambda *a: None

problems = []
with tempfile.TemporaryDirectory() as folder:
    os.environ["BITBROWSER_APKS"] = folder
    for name, data in (("bitbrowser-a.apk", b"aaa"), ("bitbrowser-b.apk", b"bbbb"), ("bitbrowser-release-c.apk", b"c")):
        with open(os.path.join(folder, name), "wb") as f:
            f.write(data)
    os.utime(os.path.join(folder, "bitbrowser-a.apk"), (1000, 1000))
    server = ThreadingHTTPServer(("127.0.0.1", 0), collector.Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    base = f"http://127.0.0.1:{server.server_address[1]}"

    def ask():
        with urllib.request.urlopen(base + "/newest.json") as r:
            if r.headers["Content-Type"] != "application/json" or r.headers["Cache-Control"] != "no-store":
                problems.append("wrong headers: " + str(dict(r.headers)))
            return json.loads(r.read())

    got = ask()
    if got != {"version": 1, "name": "bitbrowser-b.apk", "url": "/apk/bitbrowser-b.apk", "size": 4,
               "sha256": hashlib.sha256(b"bbbb").hexdigest(), "built": got.get("built")}:
        problems.append(f"newest: {got}")
    if not got.get("built", "").startswith("20") or "T" not in got["built"]:
        problems.append("built isn't an ISO time: " + str(got.get("built")))

    with open(os.path.join(folder, "newest.txt"), "w") as f:
        f.write("bitbrowser-a.apk")
    got = ask()
    if got["name"] != "bitbrowser-a.apk" or got["sha256"] != hashlib.sha256(b"aaa").hexdigest():
        problems.append(f"pinned by newest.txt: {got}")

    # A changed file under the same name gets a fresh sha256, not the remembered one.
    with open(os.path.join(folder, "bitbrowser-a.apk"), "wb") as f:
        f.write(b"aaaaa")
    got = ask()
    if got["sha256"] != hashlib.sha256(b"aaaaa").hexdigest() or got["size"] != 5:
        problems.append(f"a changed file: {got}")

    # wolvic 0049: a build that carries its own build time gives it as built_ms; a broken one doesn't.
    import io
    import zipfile
    def apk(name, info):
        buf = io.BytesIO()
        with zipfile.ZipFile(buf, "w") as z:
            z.writestr("AndroidManifest.xml", b"x")
            if info is not None:
                z.writestr("assets/bitbrowser-build.json", info)
        with open(os.path.join(folder, name), "wb") as f:
            f.write(buf.getvalue())
        with open(os.path.join(folder, "newest.txt"), "w") as f:
            f.write(name)
    apk("bitbrowser-d.apk", '{"version": 1, "built_ms": 1765800000000}')
    got = ask()
    if got.get("built_ms") != 1765800000000 or "built" not in got:
        problems.append(f"built_ms from the APK: {got}")
    for name, info in (("bitbrowser-e.apk", None), ("bitbrowser-f.apk", "not json"),
                       ("bitbrowser-g.apk", '{"built_ms": "soon"}'), ("bitbrowser-h.apk", '{"built_ms": true}')):
        apk(name, info)
        got = ask()
        if "built_ms" in got or got["name"] != name:
            problems.append(f"no build time in {name}: {got}")
    server.shutdown()

if problems:
    raise SystemExit("FAIL " + "; ".join(problems))
print("PASS /newest.json: the build /apk serves, its sha256 fresh when the file changes, pinned by newest.txt, built_ms from inside the APK")
