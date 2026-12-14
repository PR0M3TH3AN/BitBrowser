#!/usr/bin/env python3
"""The drop page's "Tests to run" section escapes every value from tests.json,
shows only https or /apk/ links, and links only builds that are there.

    python3 tests/collector/tests_section.py
"""
import importlib.util
import json
import os
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parents[2] / "tools" / "log-collector.py"
import sys
sys.argv = [sys.argv[0]]  # the collector reads its log name and port from argv
spec = importlib.util.spec_from_file_location("log_collector", HERE)
collector = importlib.util.module_from_spec(spec)
spec.loader.exec_module(collector)

EVIL = '<script>alert(1)</script>'

with tempfile.TemporaryDirectory() as folder:
    apk = os.path.join(folder, "bitbrowser-x.apk")
    open(apk, "w").close()
    with open(os.path.join(folder, "tests.json"), "w") as f:
        json.dump({
            "title": EVIL, "intro": EVIL, "after": EVIL,
            "tests": [{
                "name": EVIL, "what": EVIL, "steps": [EVIL],
                "apk": "bitbrowser-x.apk",
                "links": [
                    {"text": EVIL, "url": "https://example.test/?a=\"><script>"},
                    {"text": "bad", "url": "javascript:alert(1)"},
                    {"text": "plain http", "url": "http://example.test/"},
                ],
            }, {"name": "missing", "apk": "bitbrowser-not-here.apk"}],
        }, f)
    os.environ["BITBROWSER_APKS"] = folder
    out = collector.tests_section([apk])

problems = []
if "<script>" in out:
    problems.append("a <script> came through unescaped")
if "&lt;script&gt;alert(1)&lt;/script&gt;" not in out:
    problems.append("the escaped text is missing")
if "javascript:" in out or "http://example.test" in out:
    problems.append("a link other than https or /apk/ was shown")
if 'href="/apk/bitbrowser-x.apk"' not in out:
    problems.append("the build that is there isn't linked")
if "/apk/bitbrowser-not-here.apk" in out:
    problems.append("a build that isn't there is linked")
if "&quot;&gt;" not in out:
    problems.append("a quote in a URL wasn't escaped")

with tempfile.TemporaryDirectory() as empty:
    os.environ["BITBROWSER_APKS"] = empty
    if collector.tests_section([]) != "":
        problems.append("no tests.json should give no section")

if problems:
    raise SystemExit("FAIL " + "; ".join(problems))
print("PASS tests.json values escaped, only https or /apk/ links, only builds that are there")
