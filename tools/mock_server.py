#!/usr/bin/env python3
"""Serve web/index.html with a fake PS5 Download Manager API, to work on the page without a PS5.

Downloads progress by themselves; the file manager works on an in-memory tree.
Usage: python tools/mock_server.py [port]   (default port 8130)
http://localhost:8130 is the page of a phone or PC, http://127.0.0.1:8130 the one on the TV.
The first asks for the PIN, which is 123456.
"""
import json
import re
import secrets
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

ROOT = Path(__file__).resolve().parent.parent
PAGE = ROOT / "web" / "index.html"
_VER = (ROOT / "src" / "version.h").read_text(encoding="utf-8")
VERSION = re.search(r'#define PSDM_VERSION "([^"]+)"', _VER).group(1)
BUILD = int(re.search(r"#define PSDM_BUILD\s+(\d+)", _VER).group(1))
START = time.time()
LOCK = threading.Lock()
PIN = "123456"
PAIRED = set()
WRONG = {"n": 0, "until": 0.0}
GB = 1024 ** 3

TREE = {
    "/data": {"dir": True},
    "/data/ps5dm": {"dir": True},
    "/data/games": {"dir": True},
    "/data/games/backup-saves.zip": {"dir": False, "size": 12 * GB},
    "/data/homebrew": {"dir": True},
    "/data/homebrew/store.pkg": {"dir": False, "size": 48 * 1024 ** 2},
    "/data/homebrew/store-update.pkg": {"dir": False, "size": 12 * 1024 ** 2},
    "/data/homebrew/Homebrew Store": {"dir": True},
    "/data/homebrew/Homebrew Store/sce_sys": {"dir": True},
    "/data/homebrew/extra-levels.pkg": {"dir": False, "size": 2 * GB},
    "/data/readme.txt": {"dir": False, "size": 2048},
    "/mnt/usb0": {"dir": True},
    "/mnt/usb0/backup": {"dir": True},
    "/mnt/usb0/games": {"dir": True},
    "/mnt/usb0/games/big-game.pkg": {"dir": False, "size": int(60.1 * GB)},
}
DOWNLOADS = [
    {"id": 1, "name": "my-homebrew.zip", "host": "files.example.org", "dir": "/data/games", "state": "running",
     "size": int(25.69 * GB), "done": int(3.1 * GB), "speed": 0, "avg": 0, "eta": -1, "conns": 8, "active": 4,
     "accepted": 4, "refused": 4, "ranges": True, "insecure": False, "cert_error": False, "error": ""},
    {"id": 2, "name": "OBS-Studio-30.2.3-Windows.zip", "host": "github.com", "dir": "/data", "state": "done",
     "size": 158525553, "done": 158525553, "speed": 0, "avg": 18_400_000, "eta": -1, "conns": 8, "active": 0,
     "accepted": 8, "refused": 0, "ranges": True, "insecure": False, "cert_error": False, "error": ""},
    {"id": 3, "name": "", "host": "example.org", "dir": "/data", "state": "failed", "size": -1, "done": 0, "speed": 0,
     "avg": 0, "eta": -1, "conns": 8, "active": 0, "accepted": 0, "refused": 0, "ranges": False, "insecure": False,
     "cert_error": False, "page_error": True, "error": "the link opens a web page, not a file"},
]
JOB = None


def pkg(path, name, kind, size, title_id="CUSA00000", icon=True, installed=False):
    return {"path": path, "name": name, "title_id": title_id, "content_id": "UP0000-%s_00-0000000000000000" % title_id, "version": "01.00",
            "kind": kind, "size": size, "icon": icon, "installed": installed, "installed_version": "01.000.000" if installed else ""}


FOUND = [pkg("/data/homebrew/store.pkg", "Homebrew Store", "game", 48 * 1024 ** 2),
         pkg("/data/homebrew/store-update.pkg", "Homebrew Store", "update", 12 * 1024 ** 2),
         pkg("/data/homebrew/extra-levels.pkg", "Space Racer", "dlc", 2 * GB, "PPSA09999", icon=False),
         pkg("/mnt/usb0/games/big-game.pkg", "Big Game", "game", int(60.1 * GB), "PPSA01234", icon=False, installed=True)]
# Game folders, as /api/pkg/games tells them
GAMES = {"/data/homebrew": [{"path": "/data/homebrew/Homebrew Store", "name": "Homebrew Store", "title_id": "LAPY20001",
                             "content_id": "", "version": "01.000.000", "kind": "game", "size": 0, "icon": True}]}
ICON = ROOT / "assets" / "launcher" / "icon0.png"
PKG_FREE = 42 * GB  # free on the console, for the installations
INSTALLS = [dict(pkg("/mnt/usb0/backup/old.pkg", "Old Homebrew", "game", 3 * GB), id=1, state="failed", time=int(START), got=0, total=0,
                 code=0x80b21104, error="space"),
            dict(pkg("/data/homebrew/store.pkg", "Homebrew Store", "game", 48 * 1024 ** 2), id=2, state="done", time=int(START), got=0,
                 total=0, code=0, error="")]
SCANNED = False
PHONE = 0
EXTRACTIONS = [
    {"id": 2, "time": int(START), "state": "done", "code": "", "error": "", "name": "my-homebrew.zip", "out": "/data/homebrew",
     "pkgs": ["/data/homebrew/store.pkg", "/data/homebrew/store-update.pkg"]},
    {"id": 1, "time": int(START) - 90000, "state": "failed", "code": "damaged", "error": "damaged: part2.rar", "name": "backup.part1.rar",
     "out": "/data/games", "pkgs": []},
]
SAVED = [{"id": 2, "url": "https://files.example.org/games/my-homebrew.zip?token=abc", "note": "Homebrew pack for the weekend", "added": int(START) - 86400, "downloaded": 0},
         {"id": 1, "url": "magnet:?xt=urn:btih:0123456789abcdef&dn=Some+Linux+ISO", "note": "", "added": int(START) - 172800, "downloaded": int(START) - 3600}]
SAVED_NEXT = 3
HISTORY = [{"id": 1, "state": "done", "name": "store.pkg", "path": "/data/homebrew/store.pkg", "size": 48 * 1024 ** 2, "time": int(START)}]
CATCH = None
SETTINGS = {"limit": 0, "favorites": ["/data/games"], "torbox": False}
# A newer release, as GitHub would answer; POST /api/update walks it through downloading and launching
UPDATE = {"current": VERSION, "latest": "1.3.0", "available": True, "state": "idle", "error": "",
          "loaded": 0, "total": -1}
UPDATE_AT = 0
TB_LIBRARY = [  # what is in the TorBox account; each listing moves it on
    {"id": i + 1, "kind": k, "name": n, "state": "cached", "size": int(size * GB), "progress": p, "seeds": 0, "peers": 0, "ready": p >= 1, "created": "2026-12-%02dT10:00:00Z" % (28 - i),
     "files": [{"id": j, "size": int(size * GB / len(fs)), "name": f} for j, f in enumerate(fs)]}
    for i, (k, n, size, p, fs) in enumerate([
        ("webdl", "Space.Runner.v1.02.PS5-DEMO.pkg", 21.4, 1, ["Space.Runner.v1.02.PS5-DEMO.pkg"]),
        ("torrent", "Forest Tale [PPSA00002] (EUR)", 38.2, 1, ["Forest Tale.part1.rar", "Forest Tale.part2.rar", "Forest Tale.part3.rar"]),
        ("webdl", "Night_Racer_v1.10.pkg", 12.7, 1, ["Night_Racer_v1.10.pkg", "Night_Racer_DLC.pkg"]),
        ("torrent", "Deep Blue Stories", 55.0, 0.02, []),
        ("webdl", "Pixel.Garden.zip", 1.3, 1, ["Pixel.Garden.zip"]),
        ("torrent", "The Very Long Title Of A Game About Trains v2.0", 9.9, 1, ["trains.7z"]),
        ("webdl", "store.pkg", 0.05, 1, ["store.pkg"]),
        ("webdl", "Space Runner DLC [PPSA00001].pkg", 0.5, 1, ["Space Runner DLC [PPSA00001].pkg"]),
        ("webdl", "Space.Runner.Update.v1.04.pkg", 3.5, 1, ["Space.Runner.Update.v1.04.pkg"]),
        ("torrent", "Some.Series.S01E02.1080p", 2.1, 1, ["Some.Series.S01E02.1080p.mkv", "Some.Series.S01E02.srt"]),
        ("torrent", "Some.Series.S01E03", 2.1, 0.02, [])])]
NIGHT = {"night": False, "waiting": 0, "installed": 0, "failed": 0}
COVER_ASKED = {}  # a cover is ready the second time it is asked for
TORBOX = []  # magnet links waiting for TorBox: adding, waiting (progress grows), then choose
TORRENTS = []
TOR_ENGINE = {"running": True, "accepted": True, "down": 0, "up": 0, "port": 51413, "open": "open", "dht": 142, "up_limit": 2097152, "ratio": 100, "awake": False, "map_port": True, "error": ""}
NEXT_ID = 4
LOG = [f"[12:00:00.000] main | PS5 Download Manager {VERSION} (mock)"]


def tick():
    for d in DOWNLOADS:
        if d["state"] == "running":
            d["speed"] = 30 * 1024 * 1024 if d["active"] >= 4 else 9 * 1024 * 1024
            d["done"] = min(d["size"], d["done"] + d["speed"] // 2) if d["size"] > 0 else d["done"]
            d["avg"] = d["speed"] * 0.9
            d["eta"] = int((d["size"] - d["done"]) / d["speed"]) if d["size"] > 0 else -1
            if d["size"] > 0 and d["done"] >= d["size"]:
                d["state"] = "done"
        if d["state"] == "queued" and not any(x["state"] == "running" for x in DOWNLOADS):
            d["state"] = "running"
            d["size"] = d["size"] if d["size"] > 0 else 2 * GB
            d["name"] = d["name"] or "file.bin"
    for i in INSTALLS:
        if i["state"] == "installing":
            i["got"] = min(i["total"], i["got"] + i["total"] // 10)
            if i["got"] == i["total"]:
                i["state"] = "done"
    if not any(i["state"] == "installing" for i in INSTALLS):
        for i in reversed(INSTALLS):
            if i["state"] == "waiting":
                i["state"], i["total"] = "installing", i["size"]
                break
    if CATCH and CATCH["state"] == "opening":
        CATCH.update(state="watching", left=120)
    elif CATCH and CATCH["state"] == "watching":
        CATCH["left"] -= 1
        if CATCH["left"] < 112:
            CATCH.update(state="choose", files=[{"size": 2 * GB, "name": "game.part1.rar", "host": "cdn.example.org"},
                                                {"size": 700 * 1024, "name": "installer.zip", "host": "ads.example.com"}])
    for j in TORBOX:
        if j["state"] == "adding":
            j.update(state="waiting", size=3 * GB)
        elif j["state"] == "waiting":
            j["progress"] = min(1.0, j["progress"] + 0.08)
            j["speed"] = 80 * 1024 * 1024
            if j["progress"] >= 1:
                j.update(state="choose", speed=0, files=[{"id": 0, "size": 2 * GB, "name": "game.part1.rar"},
                                                         {"id": 1, "size": GB, "name": "game.part2.rar"},
                                                         {"id": 2, "size": 1200, "name": "readme.txt"}])
    global JOB
    for t in TORRENTS:
        if t["state"] == "downloading" and t["sub"] != "paused":
            lim = SETTINGS["limit"] or (28 * 1024 * 1024)
            spd = min(lim, 24 * 1024 * 1024)
            t["down"] = spd
            t["up"] = min(TOR_ENGINE["up_limit"] or 2 * 1024 * 1024, 1500000)
            t["done"] = min(t["size"], t["done"] + int(spd * 0.45))
            if t["done"] >= t["size"]:
                t["state"], t["down"], t["finished"] = "finished", 0, int(time.time())
    TOR_ENGINE["down"] = sum(t["down"] for t in TORRENTS if t["state"] == "downloading" and t["sub"] != "paused")
    TOR_ENGINE["up"] = sum(t["up"] for t in TORRENTS if t["state"] in ("downloading", "seeding") and t["sub"] != "paused")
    if JOB and JOB["state"] == "running":
        # An extraction goes slower, as on the console, so its section on the page can be looked at
        step = JOB["total"] // 40 if JOB["op"] == "extract" else JOB["total"] // 6
        JOB["done"] = min(JOB["total"], JOB["done"] + max(1, step))
        if JOB["op"] == "extract":
            JOB["current"] = "Image0/sce_module/libc.prx"
        if JOB["done"] >= JOB["total"]:
            JOB["state"] = "done"
            finish_job(JOB)


def finish_job(job):
    for src in job["paths"]:
        name = src.rsplit("/", 1)[1]
        moved = {k: v for k, v in TREE.items() if k == src or k.startswith(src + "/")}
        if job["op"] in ("copy", "move"):
            for k, v in moved.items():
                TREE[job["to"] + "/" + name + k[len(src):]] = dict(v)
        if job["op"] in ("move", "delete"):
            for k in moved:
                TREE.pop(k, None)


def roots():
    return [{"path": p, "free": 410 * GB if p == "/data" else 900 * GB, "total": 825 * GB if p == "/data" else 1000 * GB}
            for p in ("/data", "/mnt/usb0")]


def listing(path):
    path = path.rstrip("/") or "/"
    if path not in TREE or not TREE[path]["dir"]:
        return None
    entries = []
    for k, v in TREE.items():
        if k != path and k.rsplit("/", 1)[0] == path:
            entries.append({"name": k.rsplit("/", 1)[1], "dir": v["dir"], "size": v.get("size", 0), "mtime": int(START)})
    entries.sort(key=lambda e: (not e["dir"], e["name"].lower()))
    return {"path": path, "root": path in ("/data", "/mnt/usb0"), "entries": entries}


def update_state():
    if UPDATE_AT:
        t = time.time() - UPDATE_AT
        total = 1381768
        UPDATE.update(state="downloading" if t < 4 else "manual", loaded=min(total, int(total * t / 4)), total=total,
                      error="" if t < 4 else "no loader answers on port 9021 (Connection refused)")
    return UPDATE


class H(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def send(self, code, body, ctype="application/json", extra=None):
        data = body if isinstance(body, bytes) else (json.dumps(body) if not isinstance(body, str) else body).encode()
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        for k, v in (extra or {}).items():
            self.send_header(k, v)
        self.end_headers()
        self.wfile.write(data)

    def body(self):
        n = int(self.headers.get("Content-Length") or 0)
        try:
            return json.loads(self.rfile.read(n) or b"{}")
        except ValueError:
            return {}

    def on_tv(self):
        return (self.headers.get("Host") or "").startswith("127.0.0.1")

    def refused(self):
        """Answers 401 and returns True when the API is asked by a device that is not paired."""
        cookies = (self.headers.get("Cookie") or "").split("; ")
        if not self.path.startswith("/api/") or self.on_tv() or any("qdrop_pair=" + t in cookies for t in PAIRED):
            return False
        self.send(401, {"ok": False, "error": "not paired"})
        return True

    def pair(self, pin):
        wait = WRONG["until"] - time.time()
        if wait <= 0 and pin == PIN:
            token = secrets.token_hex(32)
            PAIRED.add(token)
            WRONG["n"] = 0
            return self.send(200, {"ok": True}, extra={"Set-Cookie": f"qdrop_pair={token}; Path=/; HttpOnly; SameSite=Strict"})
        if wait <= 0:
            WRONG["n"] += 1
            if WRONG["n"] >= 5:
                WRONG.update(n=0, until=time.time() + 60)
                wait = 60
        return self.send(403, {"ok": False, "error": "wrong PIN", "wait": max(0, int(wait))})

    def do_GET(self):
        global PHONE
        if self.refused():
            return None
        u = urlparse(self.path)
        q = parse_qs(u.query)
        with LOCK:
            tick()
            if u.path in ("/", "/index.html"):
                return self.send(200, PAGE.read_bytes(), "text/html; charset=utf-8")
            if u.path == "/start":
                return self.send(200, (ROOT / "web" / "start.html").read_bytes(), "text/html; charset=utf-8")
            if u.path == "/ping":
                return self.send(200, "ps5dm-ok", "text/plain", {"Access-Control-Allow-Origin": "*"})
            if u.path == "/ping.gif":
                return self.send(200, bytes.fromhex("47494638396101000100800000000000ffffff21f90401000000002c00000000010001000002024401003b"), "image/gif")
            if u.path == "/api/state":
                if any(x in (self.headers.get("User-Agent") or "") for x in ("iPhone", "Android", "Mobile")):
                    PHONE = time.time()
                return self.send(200, {"version": VERSION, "build": BUILD, "firmware": "9.60", "lang": "pt", "uptime": int(time.time() - START),
                                       "roots_loaded": 121, "phone": time.time() - PHONE < 6, "address": f"http://192.168.100.14:{self.server.server_port}", "paired": len(PAIRED), "pin": PIN if self.on_tv() else "", "downloads": DOWNLOADS, "settings": SETTINGS, "catch": CATCH, "torbox": TORBOX, "auto": NIGHT, "torrents": TORRENTS, "torrent": TOR_ENGINE, "update": update_state(), "job": JOB and {k: v for k, v in JOB.items() if k != "paths"}})
            if u.path == "/api/log":
                text = "\n".join(LOG) + "\n"
                return self.send(200, text, "text/plain", {"X-Log-Offset": str(len(text))})
            if u.path == "/api/history":
                return self.send(200, {"history": HISTORY})
            if u.path == "/api/torbox/library":
                for x in TB_LIBRARY:
                    x["progress"] = min(1, x["progress"] + 0.3)
                    x["ready"] = x["progress"] >= 1
                return self.send(200, {"ok": True, "items": TB_LIBRARY})
            if u.path == "/api/saved":
                return self.send(200, {"saved": SAVED})
            if u.path == "/api/extractions":
                return self.send(200, {"extractions": EXTRACTIONS})
            if u.path == "/api/pkg/games":
                return self.send(200, {"games": GAMES.get(q.get("dir", [""])[0], [])})
            if u.path == "/api/torbox/cover" and q.get("saved"):
                return self.send(404, "no picture", "text/plain")
            if u.path == "/api/torbox/cover":
                key = q.get("key", [""])[0]
                COVER_ASKED[key] = COVER_ASKED.get(key, 0) + 1
                if key.endswith("-art") and not key.startswith("webdl-1-"):
                    return self.send(404, "no picture", "text/plain")
                if key.startswith("webdl-") and COVER_ASKED[key] > 1:
                    return self.send(200, ICON.read_bytes(), "image/png")
                return self.send(202, "wait", "text/plain") if COVER_ASKED[key] < 2 else self.send(404, "no picture", "text/plain")
            if u.path == "/api/pkg/installed":
                return self.send(200, {"games": [{"title_id": "PPSA00001", "name": "Space Runner", "version": "01.02", "region": "EU", "platform": "PS5", "icon": 1},
                                                 {"title_id": "PPSA00002", "name": "Another name", "version": "01.00", "region": "EU", "platform": "PS5", "icon": 0}]})
            if u.path == "/api/pkg/icon" and q.get("art"):
                return self.send(404, "no picture", "text/plain")
            if u.path == "/api/pkg/icon":
                path = q.get("path", [""])[0]
                if any(f["path"] == path and f["icon"] for f in FOUND) or any(g["path"] == path for gs in GAMES.values() for g in gs):
                    return self.send(200, ICON.read_bytes(), "image/png")
                return self.send(404, "no picture", "text/plain")
            if u.path == "/api/pkg":
                return self.send(200, {"installs": INSTALLS, "free": PKG_FREE, "margin": 512 * 1024 ** 2, "scanning": False, "scanned": SCANNED, "found": FOUND if SCANNED else []})
            if u.path == "/api/fs/roots":
                return self.send(200, {"roots": roots()})
            if u.path.startswith("/api/fs/file/"):
                return self.send(200, "Read me first.\nHello.", "text/plain; charset=utf-8")
            if u.path == "/api/fs/list":
                data = listing(q.get("path", [""])[0])
                return self.send(200, data) if data else self.send(409, {"ok": False, "error": "folder outside the allowed drives"})
        self.send(404, "not found", "text/plain")

    def do_DELETE(self):
        if self.refused():
            return None
        if self.path == "/api/pair":
            PAIRED.clear()
            return self.send(200, {"ok": True})
        with LOCK:
            did = int(self.path.rsplit("/", 1)[1])
            items = {"history": HISTORY, "saved": SAVED, "extractions": EXTRACTIONS, "pkg": INSTALLS, "torbox": TORBOX}.get(self.path.split("/")[2], DOWNLOADS)
            items[:] = [d for d in items if d["id"] != did]
        self.send(200, {"ok": True})

    def do_POST(self):
        global NEXT_ID, JOB, SCANNED, CATCH, SAVED_NEXT, UPDATE_AT
        u = urlparse(self.path)
        b = self.body()
        if u.path == "/api/pair":
            return self.pair(str(b.get("pin", "")))
        if self.refused():
            return None
        with LOCK:
            parts = u.path.split("/")
            if parts[:3] == ["", "api", "saved"]:
                if len(parts) == 5 and parts[4] == "done":
                    for x in SAVED:
                        if x["id"] == int(parts[3]):
                            x["downloaded"] = int(time.time())
                    return self.send(200, {"ok": True})
                url = str(b.get("url", "")).strip()
                if not url.startswith(("http://", "https://", "magnet:")):
                    return self.send(400, {"ok": False, "error": "only http, https and magnet links can be saved"})
                if len(parts) == 4:
                    for x in SAVED:
                        if x["id"] == int(parts[3]):
                            x.update(url=url, note=b.get("note", ""))
                    return self.send(200, {"ok": True})
                SAVED.insert(0, {"id": SAVED_NEXT, "url": url, "note": b.get("note", ""), "added": int(time.time()), "downloaded": 0})
                SAVED_NEXT += 1
                return self.send(200, {"ok": True, "id": SAVED_NEXT - 1})
            if u.path == "/api/downloads":
                if not str(b.get("url", "")).startswith(("http://", "https://")):
                    return self.send(400, {"ok": False, "error": "the link must start with http:// or https://"})
                DOWNLOADS.append({"id": NEXT_ID, "name": "", "host": urlparse(b["url"]).hostname or "?", "dir": b.get("dir", "/data"),
                                  "state": "queued", "size": -1, "done": 0, "speed": 0, "avg": 0, "eta": -1,
                                  "conns": b.get("connections", 8), "active": 0, "accepted": 0, "refused": 0, "ranges": True,
                                  "insecure": bool(b.get("insecure")), "cert_error": False, "error": ""})
                if "/f/" in b["url"]:
                    DOWNLOADS[-1].update(state="failed", page_error=True, error="the link opens a web page, not a file")
                    CATCH = {"state": "opening", "download": NEXT_ID, "left": 0, "error": "", "host": DOWNLOADS[-1]["host"], "files": []}
                NEXT_ID += 1
                return self.send(200, {"ok": True, "id": NEXT_ID - 1})
            if len(parts) == 5 and parts[2] == "downloads":
                d = next((x for x in DOWNLOADS if x["id"] == int(parts[3])), None)
                if not d:
                    return self.send(409, {"ok": False, "error": "no such download"})
                act = parts[4]
                if act == "pause":
                    d["state"], d["speed"], d["active"] = "paused", 0, 0
                elif act in ("resume", "retry", "url"):
                    d["state"], d["error"], d["cert_error"], d["active"] = "queued", "", False, 4
                return self.send(200, {"ok": True})
            if u.path == "/api/fs/mkdir":
                p = b.get("path", "")
                if p in TREE:
                    return self.send(409, {"ok": False, "error": "a file or folder with that name exists"})
                TREE[p] = {"dir": True}
                return self.send(200, {"ok": True})
            if u.path == "/api/fs/rename":
                src = b["path"]
                dst = src.rsplit("/", 1)[0] + "/" + b["name"]
                for k in [k for k in TREE if k == src or k.startswith(src + "/")]:
                    TREE[dst + k[len(src):]] = TREE.pop(k)
                return self.send(200, {"ok": True})
            if u.path in ("/api/fs/paste", "/api/fs/delete"):
                op = b.get("op", "delete")
                paths = b.get("from") or b.get("paths") or []
                JOB = {"op": op, "state": "running", "count": len(paths), "total": 6 * GB if op != "delete" else 12, "done": 0,
                       "current": paths[0].rsplit("/", 1)[1] if paths else "", "to": b.get("to", ""), "error": "", "paths": paths}
                return self.send(200, {"ok": True})
            if u.path == "/api/fs/extract":
                JOB = {"op": "extract", "state": "running", "count": 1, "total": 6 * GB, "done": 0, "current": b["path"].rsplit("/", 1)[1],
                       "to": b.get("to", ""), "path": b["path"], "code": "", "error": "", "paths": []}
                return self.send(200, {"ok": True})
            if u.path == "/api/pkg/scan":
                SCANNED = True
                return self.send(200, {"ok": True})
            if u.path == "/api/pkg/check":
                known = next((f for f in FOUND if f["path"] == b["path"]), None)
                if not known:
                    return self.send(409, {"ok": False, "error": "this file is not a package the PS5 can install"})
                return self.send(200, dict(known, free=PKG_FREE, margin=512 * 1024 ** 2))
            if u.path == "/api/pkg/install":
                known = next((f for f in FOUND if f["path"] == b["path"]), None)
                if not known:
                    return self.send(409, {"ok": False, "error": "this file is not a package the PS5 can install"})
                if known["size"] + 512 * 1024 ** 2 > PKG_FREE:
                    return self.send(409, {"ok": False, "error": "not enough space on the PS5: needs %.2f GB, %.2f GB free" % (known["size"] / GB, PKG_FREE / GB)})
                INSTALLS.insert(0, dict(known, id=max([i["id"] for i in INSTALLS] or [0]) + 1, state="waiting", time=int(time.time()), got=0,
                                        total=0, code=0, error=""))
                return self.send(200, {"ok": True})
            if u.path == "/api/catch":
                CATCH = {"state": "opening", "download": b["download"], "left": 0, "error": "", "host": "example.org", "files": []}
                return self.send(200, {"ok": True})
            if u.path == "/api/catch/cancel":
                CATCH = None
                return self.send(200, {"ok": True})
            if u.path == "/api/catch/pick":
                CATCH.update(state="added", files=[])
                return self.send(200, {"ok": True})
            if u.path == "/api/torbox/key":
                key = b.get("key", "")
                if key and len(key) < 8:
                    return self.send(400, {"ok": False, "error": "TorBox did not accept this key"})
                SETTINGS["torbox"] = bool(key)
                return self.send(200, {"ok": True})
            if u.path == "/api/torbox":
                if not SETTINGS["torbox"]:
                    return self.send(400, {"ok": False, "error": "a magnet link needs a TorBox key: save yours in the TorBox box"})
                link = b.get("link") or b.get("magnet", "")
                name = parse_qs(urlparse(link).query).get("dn", [""])[0] or link.rsplit("/", 1)[-1]
                TORBOX.append({"id": NEXT_ID, "name": name, "state": "adding", "progress": 0, "size": 0, "speed": 0, "error": "", "files": []})
                NEXT_ID += 1
                return self.send(200, {"ok": True})
            if u.path == "/api/torbox/keep":
                name = parse_qs(urlparse(b["link"]).query).get("dn", [""])[0] or b["link"].rsplit("/", 1)[-1]
                TB_LIBRARY.insert(0, {"id": NEXT_ID, "kind": "torrent" if b["link"].startswith("magnet:") else "webdl", "name": name, "state": "downloading", "size": 3 * GB,
                                      "progress": 0.1, "seeds": 0, "peers": 0, "ready": False, "files": [{"id": 1, "size": 3 * GB, "name": name}]})
                NEXT_ID += 1
                return self.send(200, {"ok": True})
            if u.path == "/api/torbox/library/download":
                it = next((x for x in TB_LIBRARY if x["id"] == b.get("id")), None)
                if not it:
                    return self.send(400, {"ok": False, "error": "it is no longer in the TorBox account"})
                picked = [f for f in it["files"] if f["id"] in b.get("files", [y["id"] for y in it["files"]])]
                for f in picked:
                    DOWNLOADS.append({"id": NEXT_ID, "name": f["name"], "host": "api.torbox.app", "dir": b.get("dir", "/data"), "state": "running", "size": f["size"],
                                      "done": f["size"] // 3, "speed": 30 << 20, "avg": 30 << 20, "eta": 600, "conns": 8, "active": 8, "accepted": 8, "refused": 0,
                                      "ranges": True, "insecure": False, "cert_error": False, "error": "", "cover": f"{it['kind']}-{it['id']}-{f['id']}"})
                    NEXT_ID += 1
                return self.send(200, {"ok": True, "added": len(picked)})
            if u.path == "/api/torbox/library/delete":
                TB_LIBRARY[:] = [x for x in TB_LIBRARY if x["id"] != b.get("id")]
                return self.send(200, {"ok": True})
            if u.path == "/api/torbox/pick":
                j = next((x for x in TORBOX if x["id"] == b.get("id")), None)
                for f in (j["files"] if j else []):
                    if f["id"] in b.get("files", []):
                        DOWNLOADS.append({"id": NEXT_ID, "name": f["name"], "host": "api.torbox.app", "dir": b.get("dir", "/data"),
                                          "state": "queued", "size": f["size"], "done": 0, "speed": 0, "avg": 0, "eta": -1, "conns": 4,
                                          "active": 0, "accepted": 0, "refused": 0, "ranges": True, "insecure": True, "cert_error": False, "error": ""})
                        NEXT_ID += 1
                TORBOX[:] = [x for x in TORBOX if x is not j]
                return self.send(200, {"ok": True})
            if u.path == "/api/torrents":
                link = b.get("link") or b.get("magnet") or ""
                name = parse_qs(urlparse(link).query).get("dn", [""])[0] or (link.rsplit("/", 1)[-1] if "/" in link else "Mock.PS5.Game-PPSA00001.pkg")
                TORRENTS.append({"id": NEXT_ID, "name": name or "Mock.Torrent.pkg", "dir": b.get("dir", "/data/homebrew"), "state": "downloading", "sub": "",
                                 "size": 4 * GB, "done": 0, "down": 18 * 1024 * 1024, "up": 512 * 1024, "sent": 0, "ratio": 0.0,
                                 "seeds": 24, "peers": 61, "files": 1, "single": True, "path": b.get("dir", "/data/homebrew") + "/" + (name or "Mock.Torrent.pkg"),
                                 "pkg": "", "arc": "", "why": "", "failed": False, "error": "", "finished": 0, "goal": -2})
                NEXT_ID += 1
                return self.send(200, {"ok": True, "id": NEXT_ID - 1})
            if u.path == "/api/torrents/settings":
                for k in ("up_limit", "ratio", "awake", "map_port", "accepted"):
                    if k in b:
                        TOR_ENGINE[k] = b[k]
                return self.send(200, {"ok": True})
            if len(parts) == 5 and parts[2] == "torrents":
                t = next((x for x in TORRENTS if x["id"] == int(parts[3])), None)
                if not t:
                    return self.send(404, {"ok": False, "error": "no such torrent"})
                act = parts[4]
                if act == "pause":
                    t["sub"], t["down"], t["up"] = "paused", 0, 0
                elif act == "resume":
                    t["sub"], t["state"] = "", "downloading"
                elif act == "seed":
                    t["state"] = "seeding" if b.get("on") else "finished"
                return self.send(200, {"ok": True})
            if u.path == "/api/night":
                NIGHT.update(night=b.get("on", False), waiting=2 if b.get("on") else 0, installed=1)
                return self.send(200, {"ok": True})
            if u.path == "/api/settings":
                SETTINGS["limit"] = b["limit"]
                return self.send(200, {"ok": True})
            if u.path == "/api/update":
                if any(d["state"] in ("running", "queued") for d in DOWNLOADS) or JOB:
                    return self.send(400, {"ok": False, "error": "busy"})
                UPDATE_AT = time.time()
                return self.send(200, {"ok": True})
            if u.path == "/api/favorites":
                SETTINGS["favorites"] = [f for f in SETTINGS["favorites"] if f != b["path"]] + ([b["path"]] if b.get("on") else [])
                return self.send(200, {"ok": True})
            if u.path == "/api/fs/job/cancel":
                if JOB:
                    JOB["state"] = "cancelled"
                return self.send(200, {"ok": True})
            if u.path == "/api/exit":
                return self.send(200, {"ok": True})
        self.send(404, "not found", "text/plain")


def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8130
    print(f"mock PS5 Download Manager on http://127.0.0.1:{port}/")
    ThreadingHTTPServer(("127.0.0.1", port), H).serve_forever()


if __name__ == "__main__":
    main()
