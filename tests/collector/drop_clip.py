#!/usr/bin/env python3
"""The drop page takes a headset clip (50-100 MB) whole, and keeps nothing of a send that
breaks off: no half file in the inbox, and the page told. Served on a loopback port only.

    python3 tests/collector/drop_clip.py
"""
import http.client
import importlib.util
import os
import socket
import sys
import tempfile
import threading
import time
from http.server import ThreadingHTTPServer
from pathlib import Path

sys.argv = [sys.argv[0], os.devnull]  # the collector reads its log name and port from argv
spec = importlib.util.spec_from_file_location(
    "log_collector", Path(__file__).resolve().parents[2] / "tools" / "log-collector.py")
collector = importlib.util.module_from_spec(spec)
spec.loader.exec_module(collector)
notes = []
collector.note = notes.append

CLIP = 90 * 1024 * 1024  # a long minute of Quest recording
problems = []
with tempfile.TemporaryDirectory() as folder:
    collector.INBOX = folder
    collector.Handler.timeout = 3
    server = ThreadingHTTPServer(("127.0.0.1", 0), collector.Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    port = server.server_address[1]

    # 1. A whole clip, sent in pieces as a browser does.
    piece = bytes(range(256)) * 4096  # 1 MB, not all zeros
    c = http.client.HTTPConnection("127.0.0.1", port, timeout=30)
    c.putrequest("POST", "/drop/file?name=com.oculus.vrshell-20261215-014500.mp4")
    c.putheader("Content-Length", str(CLIP))
    c.putheader("Content-Type", "video/mp4")
    c.endheaders()
    t0 = time.time()
    for _ in range(CLIP // len(piece)):
        c.send(piece)
    r = c.getresponse()
    r.read()
    took = time.time() - t0
    c.close()
    saved = [n for n in os.listdir(folder) if n.endswith("com.oculus.vrshell-20261215-014500.mp4")]
    if r.status != 200 or len(saved) != 1:
        problems.append(f"the clip: status {r.status}, saved {saved}")
    elif os.path.getsize(os.path.join(folder, saved[0])) != CLIP:
        problems.append("the clip was saved short: " + str(os.path.getsize(os.path.join(folder, saved[0]))))
    else:
        with open(os.path.join(folder, saved[0]), "rb") as f:
            if f.read(len(piece)) != piece:
                problems.append("the clip's bytes changed")
        os.remove(os.path.join(folder, saved[0]))

    # 2. A send that breaks off: 3 MB of a 10 MB clip, then the connection closes.
    s = socket.create_connection(("127.0.0.1", port), timeout=10)
    s.sendall(b"POST /drop/file?name=broken.mp4 HTTP/1.1\r\nHost: x\r\nContent-Length: 10485760\r\n\r\n")
    s.sendall(piece * 3)
    s.close()
    # 3. A send that stalls: 1 MB of 10, then nothing (Wi-Fi gone); the server gives up.
    s2 = socket.create_connection(("127.0.0.1", port), timeout=10)
    s2.sendall(b"POST /drop/file?name=stalled.mp4 HTTP/1.1\r\nHost: x\r\nContent-Length: 10485760\r\n\r\n")
    s2.sendall(piece)
    for _ in range(100):  # up to 10 s
        if sum("not saved" in n for n in notes) >= 2:
            break
        time.sleep(0.1)
    s2.close()
    left = os.listdir(folder)
    if left:
        problems.append("half files left in the inbox: " + str(left))
    if not any("broken.mp4 stopped after 3145728 of 10485760" in n for n in notes):
        problems.append("the broken send wasn't noted: " + str(notes))
    if not any("stalled.mp4 stopped after" in n for n in notes):
        problems.append("the stalled send wasn't noted: " + str(notes))

    # 4. The page has the clip button, video only, and shows progress.
    page = collector.PAGE
    for want in ('id="clip">Send a clip<', 'id="v" type="file" accept="video/*"', "upload.onprogress", "<progress"):
        if want not in page:
            problems.append("the page lacks " + want)
    server.shutdown()

if problems:
    print("FAIL:\n  " + "\n  ".join(problems))
    sys.exit(1)
print(f"ok: a {CLIP // 1048576} MB clip saved whole in {took:.1f} s on loopback; a broken and a stalled send left nothing")
