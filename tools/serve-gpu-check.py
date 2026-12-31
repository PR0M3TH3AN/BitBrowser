#!/usr/bin/env python3
"""Serve just the GPU check on loopback. adb reverse works with secure localhost."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / 'tests' / 'gpu'
FILES = {'/': ('index.html', 'text/html'), '/check.js': ('check.js', 'text/javascript'),
         '/multiview.mjs': ('multiview.mjs', 'text/javascript'),
         '/stats.mjs': ('stats.mjs', 'text/javascript')}


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        target = FILES.get(self.path)
        if not target:
            self.send_error(404)
            return
        name, mime = target
        data = (ROOT / name).read_bytes()
        self.send_response(200)
        self.send_header('Content-Type', mime + '; charset=utf-8')
        self.send_header('Cache-Control', 'no-store')
        self.send_header('Content-Length', str(len(data)))
        self.end_headers()
        self.wfile.write(data)


if __name__ == '__main__':
    with ThreadingHTTPServer(('127.0.0.1', 8946), Handler) as server:
        print('GPU check available at http://127.0.0.1:8946/')
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
