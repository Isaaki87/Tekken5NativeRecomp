#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""A stand-in for the GitHub Releases API, for the updater's certification: mock_github.py <port> <config.json>

The config is read again on every request, so a test can change it between runs:
  {"releases": [{"tag": "v0.0.1-test.2", "dir": "<folder with the release assets>", "prerelease": true}],
   "cut_once": <bytes>,     close the connection of the first package download after that many bytes
   "corrupt": true,         serve the package with one byte changed
   "fail_api": true}        answer the release list with HTTP 503
Package downloads honour Range, as GitHub's do. Every request is logged to <config>.log."""
import http.server
import json
import pathlib
import sys
import threading

PORT, CONFIG = int(sys.argv[1]), pathlib.Path(sys.argv[2])
REPO = "/repos/Isaaki87/Tekken5NativeRecomp"
state = {"cut_done": set()}
lock = threading.Lock()


def config():
    return json.loads(CONFIG.read_text(encoding="utf-8"))


class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, fmt, *args):
        with lock, open(str(CONFIG) + ".log", "a", encoding="utf-8") as f:
            f.write(f"{self.command} {self.path} range={self.headers.get('Range')} -> {fmt % args}\n")

    def send(self, code, body, ctype="application/json"):
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        c = config()
        base = f"http://127.0.0.1:{PORT}"
        if self.path.startswith(REPO + "/releases"):
            if c.get("fail_api"):
                return self.send(503, b'{"message":"unavailable"}')
            out = []
            for r in c["releases"]:
                d = pathlib.Path(r["dir"])
                assets = [{"name": p.name, "size": p.stat().st_size, "browser_download_url": f"{base}/download/{r['tag']}/{p.name}"}
                          for p in sorted(d.iterdir()) if p.is_file()]
                out.append({"tag_name": r["tag"], "name": r["tag"], "draft": False, "prerelease": r.get("prerelease", False),
                            "body": f"Release {r['tag']}", "html_url": f"{base}/releases/{r['tag']}", "assets": assets})
            return self.send(200, json.dumps(out).encode())
        if self.path.startswith("/download/"):
            _, _, tag, name = self.path.split("/", 3)
            r = next((r for r in c["releases"] if r["tag"] == tag), None)
            p = pathlib.Path(r["dir"]) / name if r else None
            if not p or not p.is_file():
                return self.send(404, b"{}")
            data = bytearray(p.read_bytes())
            is_package = name.endswith(".zip")
            if is_package and c.get("corrupt"):
                data[len(data) // 2] ^= 0xFF
            start = 0
            rng = self.headers.get("Range")
            if rng and rng.startswith("bytes="):
                start = int(rng[6:].split("-")[0])
            self.send_response(206 if start else 200)
            self.send_header("Content-Type", "application/octet-stream")
            self.send_header("Content-Length", str(len(data) - start))
            if start:
                self.send_header("Content-Range", f"bytes {start}-{len(data) - 1}/{len(data)}")
            self.end_headers()
            body = bytes(data[start:])
            cut = c.get("cut_once")
            key = (tag, name)
            if is_package and cut and key not in state["cut_done"] and start == 0:
                state["cut_done"].add(key)
                self.wfile.write(body[:cut])
                self.wfile.flush()
                self.close_connection = True
                self.connection.shutdown(2)
                return
            self.wfile.write(body)
            return
        self.send(404, b"{}")


http.server.ThreadingHTTPServer(("127.0.0.1", PORT), Handler).serve_forever()
