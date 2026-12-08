#!/usr/bin/env python3
"""Receives a BitBrowser test build's log (BitBrowserDebugLog, built with
-PbitbrowserLogTo=http://<this computer>:8898) and appends it to a file.

    python3 tools/log-collector.py [OUT.log] [PORT]

Lines starting "E " are the browser's events (console, navigations, crashes);
"L " lines are its live system log. The log holds the addresses visited:
keep it on this computer.
"""
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

OUT = sys.argv[1] if len(sys.argv) > 1 else "bitbrowser-headset.log"
PORT = int(sys.argv[2]) if len(sys.argv) > 2 else 8898
MAX_BODY = 8 * 1024 * 1024


class Handler(BaseHTTPRequestHandler):
    def do_POST(self):
        n = int(self.headers.get("Content-Length") or 0)
        if self.path != "/push" or n <= 0 or n > MAX_BODY:
            self.send_response(400)
            self.end_headers()
            return
        body = self.rfile.read(n).decode("utf-8", "replace")
        with open(OUT, "a", encoding="utf-8") as f:
            f.write(body)
        self.send_response(200)
        self.send_header("Content-Length", "0")
        self.end_headers()

    def log_message(self, *args):
        pass


print(f"BitBrowser log collector: port {PORT}, writing {OUT}", flush=True)
ThreadingHTTPServer(("0.0.0.0", PORT), Handler).serve_forever()
