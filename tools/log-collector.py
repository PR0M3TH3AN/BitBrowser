#!/usr/bin/env python3
"""Receives a BitBrowser test build's log (BitBrowserDebugLog, built with
-PbitbrowserLogTo=http://<this computer>:8898) and appends it to a file.

    python3 tools/log-collector.py [OUT.log] [PORT]

Lines starting "E " are the browser's events (console, navigations, crashes);
"L " lines are its live system log. The log holds the addresses visited:
keep it on this computer.

It also serves a drop page at http://<this computer>:<PORT>/ for sending
screenshots, links and notes from the headset. They are saved in an "inbox"
folder next to the log, and each one is noted in the log. With
BITBROWSER_APKS set to a folder, /apk serves the newest bitbrowser-*.apk in
it (never one with "release" in its name), or the one named in newest.txt in
that folder if there is one. /newest.json describes that build (name, size,
sha256, build time) for BitBrowser Dev's own update check (wolvic 0039).
/builds lists every test build there, each at /apk/<its file name>, for
side-by-side trials. A tests.json in that folder
adds a "Tests to run" section to the main page: each test's build, steps and
links (https or /apk/ only), every value escaped (see tests_section).
Each "perfworld" line in the log (a world's frame rate, load, memory and
heat, wolvic 0047) is also kept in perf.jsonl next to the log, and /perf
shows them, newest first: one row per visit, with the world's host and path
(never its query), title and naddr.
"""
import os
import re
import sys
import time
import urllib.parse
import datetime
import hashlib
import html
import json
import threading
import zipfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

OUT = sys.argv[1] if len(sys.argv) > 1 else "bitbrowser-headset.log"
PORT = int(sys.argv[2]) if len(sys.argv) > 2 else 8898
MAX_BODY = 8 * 1024 * 1024
MAX_FILE = 256 * 1024 * 1024
INBOX = os.path.join(os.path.dirname(os.path.abspath(OUT)), "inbox")
PERF = os.path.join(os.path.dirname(os.path.abspath(OUT)), "perf.jsonl")
# The kit meter's summary of each visit (chromium 0027, wolvic 0055).
METER_VISITS = os.path.join(os.path.dirname(os.path.abspath(OUT)), "perfmeter.jsonl")
PERF_ROWS = 300

PAGE = """<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<title>Send to laptop</title>
<style>
body{font:22px system-ui,sans-serif;background:#10141c;color:#e8ecf2;margin:0;padding:28px;max-width:900px}
h1{font-size:30px;margin:0 0 18px}
textarea{width:100%;height:180px;font:22px system-ui;padding:12px;box-sizing:border-box;border-radius:10px;border:0}
button,label.b{display:inline-block;font:24px system-ui;padding:18px 28px;margin:14px 12px 0 0;border:0;border-radius:12px;background:#f7931a;color:#111;cursor:pointer}
input[type=file]{display:none}
#prog{margin-top:18px;display:none}
#prog progress{width:100%;height:26px}
#prog div{font-size:20px;color:#c8d0dc;margin-top:6px}
#log{margin-top:22px;white-space:pre-wrap;color:#9fd29f}
p.h{color:#9aa4b2;font-size:18px}
section.t{margin-top:34px;border-top:2px solid #2a3140;padding-top:18px}
section.t h2{font-size:26px;margin:0 0 10px}
div.test{background:#181e2a;border-radius:12px;padding:16px 20px;margin:16px 0}
div.test h3{font-size:24px;margin:0 0 6px}
div.test ol{margin:8px 0 0 0;padding-left:1.3em}
div.test li{margin:6px 0}
section.t a.apk{display:inline-block;font:24px system-ui;padding:16px 26px;margin:8px 0 2px;border-radius:12px;background:#f7931a;color:#111;text-decoration:none}
section.t p.f{color:#9aa4b2;font-size:16px;margin:2px 0 6px;word-break:break-all}
section.t a{color:#f7931a}
</style></head><body>
<h1>Send to laptop</h1>
<textarea id="t" placeholder="A note, a link, what happened..."></textarea><br>
<button id="send">Send text</button>
<button id="pick">Send screenshots</button><input id="f" type="file" accept="image/*,video/*" multiple>
<button id="clip">Send a clip</button><input id="v" type="file" accept="video/*">
<div id="prog"><progress id="bar" max="1" value="0"></progress><div id="pt"></div></div>
<p class="h">Quest screenshots are in Oculus / Screenshots; clips (Meta button, Camera, Record video) in Oculus / VideoShots, newest first. Up to 256 MB, about three minutes. They're saved on the laptop only.</p>
<p><a href="/apk" style="color:#f7931a">Download the newest test build</a> &middot; <a href="/builds" style="color:#f7931a">All test builds</a> &middot; <a href="/perf" style="color:#f7931a">Frame rate per world</a></p>
<div id="log"></div>
<!--TESTS-->
<script>
const log = m => { document.getElementById('log').textContent = m + '\\n' + document.getElementById('log').textContent; };
document.getElementById('send').onclick = async () => {
  const t = document.getElementById('t');
  if (!t.value.trim()) return;
  const r = await fetch('/drop/text', {method: 'POST', body: t.value});
  log(r.ok ? 'Sent the text.' : 'Text not sent (' + r.status + ')');
  if (r.ok) t.value = '';
  // Close the keyboard, so the next press reaches the page (2026-12-09: after
  // sending text, Send screenshots did nothing in BitBrowser).
  t.blur();
};
document.getElementById('pick').onclick = () => {
  document.activeElement && document.activeElement.blur();
  document.getElementById('f').click();
};
document.getElementById('clip').onclick = () => {
  document.activeElement && document.activeElement.blur();
  document.getElementById('v').click();
};
// One file at a time, with its progress: a clip is 50-100 MB over Wi-Fi.
// XMLHttpRequest, not fetch: only it reports an upload's progress. The page
// stays usable meanwhile (the browser streams the file; nothing here waits).
const MB = n => (n / 1048576).toFixed(n < 10485760 ? 1 : 0);
const send = file => new Promise(done => {
  const prog = document.getElementById('prog'), bar = document.getElementById('bar'), pt = document.getElementById('pt');
  const x = new XMLHttpRequest();
  const t0 = performance.now();
  let shown = 0;
  prog.style.display = 'block';
  bar.value = 0;
  pt.textContent = 'Sending ' + file.name + ' (' + MB(file.size) + ' MB)...';
  x.upload.onprogress = e => {
    const now = performance.now();
    if (now - shown < 250 && e.loaded < e.total) return;
    shown = now;
    const s = (now - t0) / 1000, rate = e.loaded / Math.max(s, 0.001);
    const left = rate > 0 ? Math.round((e.total - e.loaded) / rate) : 0;
    bar.value = e.total ? e.loaded / e.total : 0;
    pt.textContent = file.name + ': ' + Math.floor(100 * e.loaded / (e.total || 1)) + '%, ' + MB(e.loaded) + ' of ' + MB(e.total) +
      ' MB, ' + MB(rate) + ' MB/s' + (e.loaded < e.total ? ', about ' + left + ' s left' : ', finishing...');
  };
  const end = m => { pt.textContent = m; log(m); done(); };
  x.onload = () => end(x.status === 200
    ? 'Sent ' + file.name + ' (' + MB(file.size) + ' MB in ' + Math.round((performance.now() - t0) / 1000) + ' s)'
    : file.name + ' not sent (' + x.status + (x.status === 413 ? ': over 256 MB' : '') + ')');
  x.onerror = () => end(file.name + ' not sent: the connection to the laptop broke. Try again.');
  x.ontimeout = () => end(file.name + ' not sent: the laptop stopped answering. Try again.');
  x.open('POST', '/drop/file?name=' + encodeURIComponent(file.name));
  x.send(file);
});
const sendAll = async e => {
  for (const file of e.target.files) await send(file);
  e.target.value = '';
};
document.getElementById('f').onchange = sendAll;
document.getElementById('v').onchange = sendAll;
</script></body></html>
"""


# The kit's meter (NSWP @nswp/core startMeter) ends its run with a "Send meter
# report" button that opens http://<this computer>:<PORT>/meter#<report>. A
# top-level visit is allowed from an https page where a fetch is not; this page
# reads the report after the "#" (never sent in the request) and posts it here.
METER_MAX = 64 * 1024
METER_PAGE = """<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<title>Meter report</title>
<style>
body{font:22px system-ui,sans-serif;background:#10141c;color:#e8ecf2;margin:0;padding:28px;max-width:900px}
h1{font-size:30px;margin:0 0 18px}
#s{color:#9fd29f;margin-bottom:18px}
pre{white-space:pre-wrap;font:16px ui-monospace,monospace;color:#c8d0dc}
</style></head><body>
<h1>Meter report</h1>
<div id="s">Sending...</div>
<pre id="r"></pre>
<script>
(async () => {
  const s = document.getElementById('s');
  let text = '';
  try { text = decodeURIComponent(location.hash.slice(1)); } catch (e) { text = ''; }
  document.getElementById('r').textContent = text;
  if (!text.trim()) { s.textContent = 'No report in this address.'; return; }
  try {
    const r = await fetch('/drop/meter', {method: 'POST', body: text});
    s.textContent = r.ok ? 'Sent to the laptop. You can close this page.' : 'Not sent (' + r.status + ')';
    // A reload sends nothing twice.
    if (r.ok) history.replaceState(null, '', '/meter');
  } catch (e) { s.textContent = 'Not sent: ' + e; }
})();
</script></body></html>
"""


# One log per play session (the owner, 2026-12-15: one 231 MB file whose lines
# had no date ran the days together). Each session is a file under sessions/
# beside OUT, named by when it began (20261215-142254.log); OUT becomes a link
# to the newest, so whatever reads OUT reads the session going on now. A new
# session begins when BitBrowser starts ("debuglog started") or after
# SESSION_GAP seconds without a push.
SESSION_GAP = 10 * 60
_session_lock = threading.Lock()
_session = {"path": None, "last": 0.0}


def sessions_dir():
    return os.path.join(os.path.dirname(os.path.abspath(OUT)), "sessions")


def _link_to(path):
    """OUT now names `path` (a link, relative, swapped in one step)."""
    tmp = OUT + ".new"
    try:
        os.remove(tmp)
    except FileNotFoundError:
        pass
    os.symlink(os.path.relpath(path, os.path.dirname(os.path.abspath(OUT))), tmp)
    os.replace(tmp, OUT)


def _settle_layout():
    """Find the session going on, once. A plain OUT from before sessions is
    kept whole in sessions/, named by when it was last written, and the next
    push begins a new session."""
    if _session["path"] is not None:
        return
    os.makedirs(sessions_dir(), exist_ok=True)
    if os.path.islink(OUT):
        target = os.path.realpath(OUT)
        if os.path.exists(target):
            _session["path"] = target
            _session["last"] = os.path.getmtime(target)
            return
    if os.path.isfile(OUT):
        when = time.strftime("%Y%m%d-%H%M%S", time.localtime(os.path.getmtime(OUT)))
        kept = os.path.join(sessions_dir(), "until-" + when + ".log")
        os.replace(OUT, kept)
        _link_to(kept)
    _session["path"] = ""  # none going on: the next push begins one


def _begin_session(now):
    name = time.strftime("%Y%m%d-%H%M%S", time.localtime(now))
    path = os.path.join(sessions_dir(), name + ".log")
    k = 1
    while os.path.exists(path):
        k += 1
        path = os.path.join(sessions_dir(), f"{name}-{k}.log")
    open(path, "a").close()
    _link_to(path)
    _session["path"] = path


def session_name():
    return os.path.basename(_session["path"] or "")


_E_TIME = re.compile(r"^E (\d\d):(\d\d):(\d\d)")


def date_lines(body, now):
    """Every line of the browser's own events ("E 14:22:54.471 ...") gets the
    date it was written ("E 12-15 14:22:54.471 ..."), as the system log's lines
    and the drop page's own notes have. Times more than an hour ahead of now
    were written before midnight."""
    today = datetime.datetime.fromtimestamp(now)
    out = []
    for line in body.splitlines(keepends=True):
        m = _E_TIME.match(line)
        if m:
            h, mi, sec = int(m.group(1)), int(m.group(2)), int(m.group(3))
            day = today
            if h < 24 and mi < 60 and sec < 60:
                at = today.replace(hour=h, minute=mi, second=sec, microsecond=0)
                if (at - today).total_seconds() > 3600:
                    day = today - datetime.timedelta(days=1)
            line = "E " + day.strftime("%m-%d") + line[1:]
        out.append(line)
    return "".join(out)


# BitBrowser's own first line, once dated (not the system log's copy of it).
_STARTED = re.compile(r"^E \d\d-\d\d \d\d:\d\d:\d\d\.\d+ debuglog started", re.M)


def write_log(body, now=None):
    """A pushed batch, dated, into the session it belongs to."""
    now = time.time() if now is None else now
    body = date_lines(body, now)
    with _session_lock:
        _settle_layout()
        if not _session["path"] or now - _session["last"] > SESSION_GAP:
            _begin_session(now)
        # BitBrowser started: what came before goes to the session that was
        # going on; the start begins the next one.
        m = _STARTED.search(body)
        if m and os.path.getsize(_session["path"]) > 0:
            with open(_session["path"], "a", encoding="utf-8") as f:
                f.write(body[:m.start()])
            _begin_session(now)
            body = body[m.start():]
        with open(_session["path"], "a", encoding="utf-8") as f:
            f.write(body)
        _session["last"] = now


def note(line):
    with _session_lock:
        _settle_layout()
        path = _session["path"] or OUT
        with open(path, "a", encoding="utf-8") as f:
            f.write("E " + time.strftime("%m-%d %H:%M:%S") + " drop: " + line + "\n")


def safe_name(name):
    name = re.sub(r"[^A-Za-z0-9._-]", "_", os.path.basename(name or ""))[-80:].lstrip(".")
    return name or "file"


def _https(url):
    # Only https links, or this page's own /apk/ links, are shown as links.
    return isinstance(url, str) and (url.startswith("https://") or url.startswith("/apk/"))


def tests_section(apks):
    """The "Tests to run" section, from tests.json in BITBROWSER_APKS:
    {"title", "intro", "tests": [{"name", "apk", "what", "steps": [str],
    "links": [{"text", "url"}]}], "after"}. Every value is escaped; a build is
    linked only if it is one of the test builds here."""
    folder = os.environ.get("BITBROWSER_APKS", "")
    try:
        with open(os.path.join(folder, "tests.json")) as f:
            t = json.load(f)
    except (OSError, ValueError):
        return ""
    e = lambda v: html.escape(str(v)) if v is not None else ""
    names = {os.path.basename(a) for a in apks}
    out = ['<section class="t"><h2>' + e(t.get("title", "Tests to run")) + "</h2>"]
    if t.get("intro"):
        out.append('<p class="h">' + e(t["intro"]) + "</p>")
    for test in t.get("tests", []):
        out.append('<div class="test"><h3>' + e(test.get("name")) + "</h3>")
        if test.get("what"):
            out.append("<p>" + e(test["what"]) + "</p>")
        apk = test.get("apk")
        if apk in names:
            out.append('<a class="apk" href="/apk/' + e(urllib.parse.quote(apk)) + '">Install this build</a>'
                       + '<p class="f">' + e(apk) + "</p>"
                       + '<p class="f">If nothing happens, open your browser&#39;s Downloads and press Keep'
                       + ' (or Download anyway), then open the file to install it.</p>')
        elif apk:
            out.append('<p class="h">Build ' + e(apk) + " isn't here yet.</p>")
        steps = test.get("steps", [])
        if steps:
            out.append("<ol>" + "".join("<li>" + e(x) + "</li>" for x in steps) + "</ol>")
        for link in test.get("links", []):
            if _https(link.get("url")):
                out.append('<p><a href="' + e(link["url"]) + '">' + e(link.get("text", link["url"])) + "</a></p>")
        out.append("</div>")
    if t.get("after"):
        out.append('<p class="h">' + e(t["after"]) + "</p>")
    out.append("</section>")
    return "".join(out)


_SHA = {}


def apk_built_ms(path):
    """The build's own time, from assets/bitbrowser-build.json inside the APK (wolvic 0049), or
    None for an older build or anything that isn't one."""
    try:
        with zipfile.ZipFile(path) as z:
            with z.open("assets/bitbrowser-build.json") as f:
                info = json.loads(f.read(4096))
        built = info.get("built_ms")
        return built if isinstance(built, int) and not isinstance(built, bool) and built > 0 else None
    except (OSError, KeyError, ValueError, zipfile.BadZipFile):
        return None


def perf_worlds(body):
    """The worlds' summaries in a pushed batch: only the browser's own events ("E "), never the
    system log's copy of them."""
    worlds = []
    for line in body.splitlines():
        if not line.startswith("E "):
            continue
        at = line.find(" perfworld {")
        if at < 0:
            continue
        try:
            world = json.loads(line[at + len(" perfworld "):])
        except ValueError:
            continue
        if isinstance(world, dict):
            worlds.append(world)
    return worlds


def meter_visits(body):
    """The kit meter's visit summaries in a pushed batch ("perfmeter",
    nswp-meter-visit/1): only the browser's own events ("E ")."""
    visits = []
    for line in body.splitlines():
        if not line.startswith("E "):
            continue
        at = line.find(" perfmeter {")
        if at < 0:
            continue
        try:
            visit = json.loads(line[at + len(" perfmeter "):])
        except ValueError:
            continue
        if isinstance(visit, dict) and visit.get("format") == "nswp-meter-visit/1":
            visits.append(visit)
    return visits


def _place(url):
    """Where a world is, without its query or fragment (which can carry anything)."""
    if not isinstance(url, str):
        return ""
    parts = urllib.parse.urlsplit(url)
    if parts.scheme not in ("http", "https"):
        return parts.scheme + ":" if parts.scheme else ""
    return (parts.hostname or "") + parts.path


def _num(world, key, unit="", digits=0):
    v = world.get(key)
    if isinstance(v, bool) or not isinstance(v, (int, float)):
        return ""
    return f"{v:.{digits}f}{unit}"


PERF_COLUMNS = (
    ("When", lambda w: datetime.datetime.fromtimestamp(w["end"] / 1000).strftime("%m-%d %H:%M")
        if isinstance(w.get("end"), (int, float)) and not isinstance(w.get("end"), bool) else ""),
    ("World", lambda w: str(w.get("title") or "") + (" (still open)" if w.get("open") is True else "")),
    ("Where", lambda w: _place(w.get("url"))),
    ("naddr", lambda w: (str(w.get("naddr"))[:16] + "…") if w.get("naddr") else ""),
    ("Secs", lambda w: _num(w, "seconds")),
    ("FPS", lambda w: _num(w, "fps", digits=1)),
    ("1% low", lambda w: _num(w, "fps_low1", digits=1)),
    ("Missed", lambda w: _num(w, "missed")),
    ("Page FPS", lambda w: _num(w, "page_fps", digits=1)),
    ("CPU", lambda w: _num(w, "cpu", "%")),
    ("GPU", lambda w: _num(w, "gpu", "%")),
    ("App CPU", lambda w: _num(w, "app_cpu_ms", " ms", 1)),
    ("App GPU", lambda w: _num(w, "app_gpu_ms", " ms", 1)),
    ("Our memory", lambda w: _num(w, "pss_peak_mb", " MB")),
    ("Free memory", lambda w: _num(w, "avail_min_mb", " MB")),
    ("Thermal", lambda w: _num(w, "thermal")),
    ("Battery", lambda w: _num(w, "battery_temp_c", " °C", 1)),
    ("Our cost", lambda w: _num(w, "cost_max_us", " µs")),
)


def perf_page(worlds):
    """The /perf page: every value escaped."""
    head = "".join(f"<th>{html.escape(name)}</th>" for name, _ in PERF_COLUMNS)
    rows = []
    for world in reversed(worlds[-PERF_ROWS:]):
        cells = []
        for _, value in PERF_COLUMNS:
            try:
                text = value(world)
            except (KeyError, TypeError, ValueError, OverflowError, OSError):
                text = ""
            cells.append(f"<td>{html.escape(text)}</td>")
        rows.append("<tr>" + "".join(cells) + "</tr>")
    body = "".join(rows) or f'<tr><td colspan="{len(PERF_COLUMNS)}">No worlds yet. Turn on "Debug log to a laptop" in BitBrowser\'s Developer options and visit one.</td></tr>'
    return ("<!DOCTYPE html><html><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width\">"
            "<title>Frame rate per world</title><style>"
            "body{font:18px system-ui,sans-serif;background:#10141c;color:#e8ecf2;margin:0;padding:24px}"
            "h1{font-size:28px;margin:0 0 6px}p{color:#9aa4b2;margin:0 0 16px}"
            "table{border-collapse:collapse}th,td{padding:6px 10px;border-bottom:1px solid #2a3140;text-align:left;white-space:nowrap}"
            "th{color:#f7931a;position:sticky;top:0;background:#10141c}a{color:#f7931a}"
            "</style></head><body><h1>Frame rate per world</h1>"
            "<p>One row per visit, newest first. The headset's real frame rate, the page's own WebXR rate, "
            "and its load, memory and heat. <a href=\"/\">Back</a></p>"
            f"<table><tr>{head}</tr>{body}</table></body></html>")


def latest_visits(worlds):
    """Each visit's newest record only, in the order of those records. A visit
    still going on is written every minute marked "open" (wolvic 0062), and
    its later records (the same start and address) supersede it."""
    latest = {}
    for i, world in enumerate(worlds):
        start = world.get("start")
        key = (start, world.get("url")) if isinstance(start, (int, float)) else ("#", i)
        latest.pop(key, None)
        latest[key] = world
    return list(latest.values())


def read_perf():
    worlds = []
    try:
        with open(PERF, encoding="utf-8") as f:
            for line in f:
                try:
                    world = json.loads(line)
                except ValueError:
                    continue
                if isinstance(world, dict):
                    worlds.append(world)
    except OSError:
        pass
    return worlds


class Handler(BaseHTTPRequestHandler):
    def reply(self, code, body=b"", kind="text/plain"):
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def test_apks(self):
        # The test builds in BITBROWSER_APKS (debug builds only: never one
        # named "release"), newest first.
        folder = os.environ.get("BITBROWSER_APKS", "")
        if not folder or not os.path.isdir(folder):
            return []
        apks = [os.path.join(folder, n) for n in os.listdir(folder)
                if n.startswith("bitbrowser-") and n.endswith(".apk") and "release" not in n]
        return sorted(apks, key=os.path.getmtime, reverse=True)

    def newest_apk(self):
        # The one named in newest.txt beside them, if it's one of them;
        # otherwise the newest. So builds for a trial can sit there without
        # becoming /apk.
        apks = self.test_apks()
        folder = os.environ.get("BITBROWSER_APKS", "")
        try:
            with open(os.path.join(folder, "newest.txt")) as f:
                chosen = f.read().strip()
            for apk in apks:
                if os.path.basename(apk) == chosen:
                    return apk
        except OSError:
            pass
        return apks[0] if apks else None

    def builds_page(self):
        rows = []
        newest = self.newest_apk()
        for apk in self.test_apks():
            name = os.path.basename(apk)
            mb = os.path.getsize(apk) / 1e6
            when = time.strftime("%Y-%m-%d %H:%M", time.localtime(os.path.getmtime(apk)))
            mark = " (the newest, at /apk)" if apk == newest else ""
            rows.append('<li><a href="/apk/' + html.escape(urllib.parse.quote(name)) + '">'
                        + html.escape(name) + "</a> " + f"{mb:.0f} MB, {when}" + mark + "</li>")
        body = ('<!DOCTYPE html><meta name="viewport" content="width=device-width">'
                '<title>Test builds</title><body style="font:20px system-ui;background:#0b0d12;'
                'color:#e6e9ef;padding:1em"><h1>Test builds</h1><ul>' + "".join(rows)
                + '</ul><p><a href="/" style="color:#f7931a">Back</a></p>')
        self.reply(200, body.encode(), "text/html; charset=utf-8")

    def send_apk(self, head, apk):
        if not apk:
            return self.reply(404)
        # Every ask, so a stalled download shows which browser asked and how (2026-12-14).
        note(("HEAD " if head else "GET ") + os.path.basename(apk) + " from " + self.client_address[0]
             + " range=" + (self.headers.get("Range") or "-") + " ua=" + (self.headers.get("User-Agent") or "-")[:160])
        size = os.path.getsize(apk)
        start, end = 0, size - 1
        # Download managers resume in pieces: answer a single "bytes=a-b" range.
        wanted = re.fullmatch(r"bytes=(\d*)-(\d*)", self.headers.get("Range", "").strip())
        partial = False
        if wanted and (wanted.group(1) or wanted.group(2)):
            if wanted.group(1):
                start = int(wanted.group(1))
                if wanted.group(2):
                    end = min(int(wanted.group(2)), size - 1)
            else:
                start = max(0, size - int(wanted.group(2)))
            if start > end:
                self.send_response(416)
                self.send_header("Content-Range", f"bytes */{size}")
                self.send_header("Content-Length", "0")
                self.end_headers()
                return
            partial = True
        if not head and start == 0:
            note("sending " + os.path.basename(apk) + " to " + self.client_address[0])
        self.send_response(206 if partial else 200)
        self.send_header("Content-Type", "application/vnd.android.package-archive")
        self.send_header("Content-Disposition", 'attachment; filename="' + os.path.basename(apk) + '"')
        self.send_header("Accept-Ranges", "bytes")
        self.send_header("ETag", '"' + str(int(os.path.getmtime(apk))) + "-" + str(size) + '"')
        self.send_header("Last-Modified", self.date_time_string(int(os.path.getmtime(apk))))
        if partial:
            self.send_header("Content-Range", f"bytes {start}-{end}/{size}")
        self.send_header("Content-Length", str(end - start + 1))
        self.end_headers()
        if head:
            return
        try:
            with open(apk, "rb") as f:
                f.seek(start)
                left = end - start + 1
                while left > 0:
                    chunk = f.read(min(left, 1 << 20))
                    if not chunk:
                        break
                    self.wfile.write(chunk)
                    left -= len(chunk)
            if end == size - 1:
                note("sent " + os.path.basename(apk) + " to " + self.client_address[0]
                     + (f" (from byte {start})" if start else ""))
        except (BrokenPipeError, ConnectionResetError):
            note("download stopped by " + self.client_address[0] + f" (asked from byte {start})")

    def apk_route(self, head):
        """/apk sends the visitor on to /apk/<file name>.apk, the newest; /apk/<file name>.apk
        serves any test build by its exact name. True if this was an APK address."""
        if self.path != "/apk" and not self.path.startswith("/apk/"):
            return False
        apk = self.newest_apk()
        if not apk:
            self.reply(404)
        elif self.path == "/apk":
            # Browsers name a download after the address's last part: end it in the file's name.
            self.send_response(302)
            self.send_header("Location", "/apk/" + urllib.parse.quote(os.path.basename(apk)))
            self.send_header("Content-Length", "0")
            self.end_headers()
        else:
            wanted = urllib.parse.unquote(self.path[len("/apk/"):])
            named = [a for a in self.test_apks() if os.path.basename(a) == wanted]
            if named:
                self.send_apk(head, named[0])
            else:
                self.reply(404)
        return True

    def newest_json(self):
        """/newest.json: the build /apk serves, for BitBrowser Dev's own update check (wolvic 0039).
        Its sha256 is kept by (name, size, mtime), since hashing 177 MB per ask is slow."""
        apk = self.newest_apk()
        if not apk:
            return self.reply(404)
        st = os.stat(apk)
        key = (os.path.basename(apk), st.st_size, int(st.st_mtime))
        if _SHA.get("key") != key:
            h = hashlib.sha256()
            with open(apk, "rb") as f:
                for chunk in iter(lambda: f.read(1 << 20), b""):
                    h.update(chunk)
            _SHA.update(key=key, sha=h.hexdigest(), built_ms=apk_built_ms(apk))
        # "built_ms": the build's own time, from inside it (wolvic 0049), which a newer app
        # compares with its own. "built": the file's time here, for builds before 0049.
        built = datetime.datetime.fromtimestamp(st.st_mtime).astimezone().isoformat(timespec="seconds")
        answer = {"version": 1, "name": key[0], "url": "/apk/" + urllib.parse.quote(key[0]),
                  "size": st.st_size, "sha256": _SHA["sha"], "built": built}
        if _SHA.get("built_ms"):
            answer["built_ms"] = _SHA["built_ms"]
        body = json.dumps(answer).encode()
        note("newest.json asked by " + self.client_address[0] + " ua=" + (self.headers.get("User-Agent") or "-")[:120])
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_HEAD(self):
        if not self.apk_route(True):
            self.reply(404)

    def do_GET(self):
        if self.apk_route(False):
            return
        if self.path == "/builds":
            return self.builds_page()
        if self.path == "/newest.json":
            return self.newest_json()
        if self.path == "/perf":
            return self.reply(200, perf_page(latest_visits(read_perf())).encode(), "text/html; charset=utf-8")
        if self.path == "/meter":
            note("meter page opened from " + self.client_address[0])
            return self.reply(200, METER_PAGE.encode(), "text/html; charset=utf-8")
        if self.path not in ("/", "/drop"):
            return self.reply(404)
        note("page opened from " + self.client_address[0])
        page = PAGE.replace("<!--TESTS-->", tests_section(self.test_apks()))
        self.reply(200, page.encode(), "text/html; charset=utf-8")

    def drop(self, n):
        url = urllib.parse.urlsplit(self.path)
        if n <= 0 or n > MAX_FILE:
            return self.reply(413)
        os.makedirs(INBOX, exist_ok=True)
        stamp = time.strftime("%Y%m%d-%H%M%S")
        if url.path == "/drop/meter" and n > METER_MAX:
            return self.reply(413)
        if url.path == "/drop/text":
            name = stamp + "-note.txt"
        elif url.path == "/drop/meter":
            name = stamp + "-meter.txt"
        else:
            given = urllib.parse.parse_qs(url.query).get("name", [""])[0]
            name = stamp + "-" + safe_name(given)
        path = os.path.join(INBOX, name)
        k = 1
        while os.path.exists(path):
            k += 1
            path = os.path.join(INBOX, f"{k}-{name}")
        name = os.path.basename(path)
        left = n
        try:
            with open(path, "wb") as f:
                while left > 0:
                    chunk = self.rfile.read(min(left, 1 << 20))
                    if not chunk:
                        break
                    f.write(chunk)
                    left -= len(chunk)
        except OSError:
            pass  # a timeout or a reset: counted as short below
        if left > 0:
            # A broken send (Wi-Fi dropped, the page closed): nothing half-written
            # stays in the inbox, and the page is told.
            try:
                os.remove(path)
            except OSError:
                pass
            note("not saved: " + name + " stopped after " + str(n - left) + " of " + str(n) + " bytes")
            self.close_connection = True
            try:
                return self.reply(400)
            except OSError:
                return None  # the page is gone already
        note("saved inbox/" + name + " (" + str(n) + " bytes)")
        print("drop: inbox/" + name, flush=True)
        self.reply(200)

    def do_POST(self):
        n = int(self.headers.get("Content-Length") or 0)
        if self.path.startswith("/drop/"):
            return self.drop(n)
        if self.path != "/push" or n <= 0 or n > MAX_BODY:
            self.send_response(400)
            self.end_headers()
            return
        body = self.rfile.read(n).decode("utf-8", "replace")
        write_log(body)
        worlds = perf_worlds(body)
        if worlds:
            with open(PERF, "a", encoding="utf-8") as f:
                for world in worlds:
                    # Which session's log has this world's lines.
                    world["session"] = session_name()
                    f.write(json.dumps(world, ensure_ascii=False) + "\n")
        visits = meter_visits(body)
        if visits:
            with open(METER_VISITS, "a", encoding="utf-8") as f:
                for visit in visits:
                    visit["session"] = session_name()
                    f.write(json.dumps(visit, ensure_ascii=False) + "\n")
        self.send_response(200)
        self.send_header("Content-Length", "0")
        self.end_headers()

    # A send that stops (Wi-Fi gone) frees its thread after this many seconds
    # without a byte, rather than holding it for ever.
    timeout = 60

    def log_message(self, *args):
        pass


# Only when run: a test can import this file without starting a server.
if __name__ == "__main__":
    print(f"BitBrowser log collector: port {PORT}, writing {OUT}, drop page at /, inbox {INBOX}", flush=True)
    ThreadingHTTPServer(("0.0.0.0", PORT), Handler).serve_forever()
