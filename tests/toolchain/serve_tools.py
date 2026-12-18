#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Tekken 5 Native Recomp contributors
"""A local download server for the build tools, with the faults the launcher must survive (certification).
serve_tools.py <folder> [--port 8766] [--cut NAME:BYTES] [--corrupt NAME] [--no-range] [--log FILE]

Serves the files of <folder> by name with HTTP Range (206) like GitHub's and Microsoft's servers. Faults, each once:
  --cut NAME:BYTES   the first transfer of NAME stops after BYTES bytes (connection dropped)
  --corrupt NAME     the first complete transfer of NAME has one byte changed
  --no-range         ignore Range and always send the whole file (servers that cannot resume)
The launcher is pointed at it with launcher.ini toolchain_base = http://127.0.0.1:<port>/ ."""
import argparse
import http.server
import os
import pathlib
import re
import socketserver
import threading
import urllib.parse

o = None
done_cut, done_corrupt = set(), set()
lock = threading.Lock()


def log(text):
    if o.log:
        with lock, open(o.log, "a", encoding="utf-8") as f:
            f.write(text + "\n")


class H(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, fmt, *args):
        log(self.address_string() + " " + fmt % args)

    def do_GET(self):
        name = urllib.parse.unquote(self.path.lstrip("/").split("?")[0])
        p = pathlib.Path(o.folder) / name
        if "/" in name or "\\" in name or not p.is_file():
            self.send_response(404)
            self.send_header("Content-Length", "0")
            self.end_headers()
            return
        size = p.stat().st_size
        start = 0
        m = re.match(r"bytes=(\d+)-$", self.headers.get("Range", ""))
        if m and not o.no_range:
            start = int(m.group(1))
            if start >= size:
                self.send_response(416)
                self.send_header("Content-Range", f"bytes */{size}")
                self.send_header("Content-Length", "0")
                self.end_headers()
                return
            self.send_response(206)
            self.send_header("Content-Range", f"bytes {start}-{size - 1}/{size}")
        else:
            self.send_response(200)
        self.send_header("Content-Length", str(size - start))
        self.send_header("Accept-Ranges", "bytes")
        self.end_headers()
        cut = None
        with lock:
            for c in o.cut:
                n, b = c.rsplit(":", 1)
                if n == name and name not in done_cut:
                    done_cut.add(name)
                    cut = int(b)
            corrupt = name in o.corrupt and name not in done_corrupt and start == 0
            if corrupt:
                done_corrupt.add(name)
        log(f"GET {name} from {start} of {size}" + (f" (cut at {cut})" if cut is not None else "") + (" (corrupted)" if corrupt else ""))
        sent = start
        with open(p, "rb") as f:
            f.seek(start)
            while True:
                chunk = f.read(1 << 16)
                if not chunk:
                    break
                if corrupt and sent <= size // 2 < sent + len(chunk):
                    i = size // 2 - sent
                    chunk = chunk[:i] + bytes([chunk[i] ^ 0xFF]) + chunk[i + 1:]
                if cut is not None and sent + len(chunk) >= cut:
                    self.wfile.write(chunk[:max(0, cut - sent)])
                    self.wfile.flush()
                    self.close_connection = True
                    self.connection.shutdown(2)
                    return
                try:
                    self.wfile.write(chunk)
                except (ConnectionError, OSError):
                    return
                sent += len(chunk)


class S(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
    allow_reuse_address = True


def main():
    global o
    a = argparse.ArgumentParser()
    a.add_argument("folder")
    a.add_argument("--port", type=int, default=8766)
    a.add_argument("--cut", action="append", default=[])
    a.add_argument("--corrupt", action="append", default=[])
    a.add_argument("--no-range", action="store_true")
    a.add_argument("--log")
    o = a.parse_args()
    print(f"serving {o.folder} on http://127.0.0.1:{o.port}/", flush=True)
    S(("127.0.0.1", o.port), H).serve_forever()


if __name__ == "__main__":
    main()
