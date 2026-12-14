"""Verify the local test server never serves unrelated files."""
from pathlib import Path
from threading import Thread
import runpy
from urllib.error import HTTPError
from urllib.request import urlopen

server = runpy.run_path(str(Path(__file__).resolve().parents[2] / 'tools' / 'serve-gpu-check.py'))
with server['ThreadingHTTPServer'](('127.0.0.1', 0), server['Handler']) as service:
    thread = Thread(target=service.serve_forever, daemon=True)
    thread.start()
    try:
        root = 'http://127.0.0.1:' + str(service.server_port)
        for path, (name, mime) in server['FILES'].items():
            with urlopen(root + path, timeout=4) as response:
                assert response.headers.get_content_type() == mime
                assert response.read() == Path(__file__).with_name(name).read_bytes()
        for path in ['/../README.md', '/smoke.mjs', '/tools/xr-stats.py', '/index.html?text']:
            try:
                urlopen(root + path, timeout=4)
            except HTTPError as error:
                assert error.code == 404
            else:
                raise AssertionError('unexpected resource')
    finally:
        service.shutdown()
        thread.join()
print('PASS local server exposes only the three diagnostics assets')
