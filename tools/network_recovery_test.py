#!/usr/bin/env python3
"""Network-mode recovery check: the bench PC plays the phone app.

The PC listens on the bridge's four app ports like OpenSoar's "TCP port"
device (a new connection replaces the old one on the same port). The bridge
in network mode dials the phone it saved last, so with --bridge the tool
first connects once to the bridge's Zander port to become that phone (S219).

It prints one line per event (connect, close, all expected ports fresh or
stale) with seconds since start, and a summary at the end. Use it with a
live source, for example the Uno replay on Zander and the supply sensor.

    python tools/network_recovery_test.py --bridge wifi-bridgetom.local --seconds 120
    python tools/network_recovery_test.py --bridge <address> --restart-at 30 --seconds 120
    python tools/network_recovery_test.py --bridge <address> --pause-at 30 --pause-for 120 --seconds 240

--restart-at asks the bridge to restart from its web page at that time.
--pause-at closes the listeners and every connection (the app was closed)
and opens them again after --pause-for seconds. A hard power cut is done by
hand; note the time printed by the tool when power returns.
"""

import argparse
import json
import socket
import sys
import threading
import time
import urllib.request

PORTS = {"Zander": 10110, "FLARM": 2000, "Becker": 4352, "Supply": 4353}
FRESH_S = 3.0  # data younger than this counts as fresh
T0 = time.monotonic()


def now() -> float:
    return time.monotonic() - T0


def log(message: str) -> None:
    print(f"[{now():7.1f} s] {message}", flush=True)


class Port:
    def __init__(self, name: str, number: int, bind: str):
        self.name, self.number, self.bind = name, number, bind
        self.lock = threading.Lock()
        self.listener = None
        self.conn = None
        self.last_data = None
        self.bytes = 0
        self.connects = 0
        self.closed_by_bridge = 0

    def open(self) -> None:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        s.bind((self.bind, self.number))
        s.listen(4)
        self.listener = s
        threading.Thread(target=self.accept_loop, args=(s,), daemon=True).start()

    def close(self) -> None:
        with self.lock:
            listener, conn = self.listener, self.conn
            self.listener = self.conn = None
        for s in (listener, conn):
            if s is not None:
                try:
                    s.close()
                except OSError:
                    pass

    def accept_loop(self, listener: socket.socket) -> None:
        while True:
            try:
                conn, peer = listener.accept()
            except OSError:
                return  # listener closed
            with self.lock:
                old, self.conn = self.conn, conn
                self.connects += 1
            if old is not None:
                old.close()  # OpenSoar takes the newest connection
            log(f"{self.name}: connected from {peer[0]}" + (" (replaced the old one)" if old else ""))
            threading.Thread(target=self.read_loop, args=(conn,), daemon=True).start()

    def read_loop(self, conn: socket.socket) -> None:
        while True:
            try:
                chunk = conn.recv(4096)
            except OSError:
                chunk = b""
            with self.lock:
                current = conn is self.conn
                if chunk and current:
                    self.bytes += len(chunk)
                    self.last_data = time.monotonic()
                if not chunk and current:
                    self.conn = None
                    self.closed_by_bridge += 1
            if not chunk:
                if current:
                    log(f"{self.name}: closed by the bridge")
                return

    def state(self):
        with self.lock:
            age = None if self.last_data is None else time.monotonic() - self.last_data
            return self.conn is not None, age

    def fresh(self) -> bool:
        connected, age = self.state()
        return connected and age is not None and age < FRESH_S


def post(url: str) -> None:
    req = urllib.request.Request(url, data=b"", method="POST")
    with urllib.request.urlopen(req, timeout=5) as reply:
        json.load(reply)


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bridge", help="bridge address; connect once to its Zander port so it dials this PC")
    ap.add_argument("--bind", default="0.0.0.0", help="local address to listen on (default all)")
    ap.add_argument("--seconds", type=float, default=120, help="test length (default 120)")
    ap.add_argument("--expect", default="Zander,Supply", help="ports that must have fresh data (default Zander,Supply)")
    ap.add_argument("--restart-at", type=float, help="seconds after start: restart the bridge from its web page")
    ap.add_argument("--pause-at", type=float, help="seconds after start: close the listeners like a closed app")
    ap.add_argument("--pause-for", type=float, default=10, help="seconds the listeners stay closed (default 10)")
    args = ap.parse_args(argv)
    expect = [name.strip() for name in args.expect.split(",") if name.strip()]
    if any(name not in PORTS for name in expect):
        ap.error(f"--expect takes names from {', '.join(PORTS)}")
    if args.restart_at is not None and not args.bridge:
        ap.error("--restart-at requires --bridge")

    ports = {name: Port(name, number, args.bind) for name, number in PORTS.items()}
    for port in ports.values():
        port.open()
    log(f"listening on {', '.join(f'{p.name} {p.number}' for p in ports.values())}")
    if args.bridge:
        try:
            with socket.create_connection((args.bridge, PORTS["Zander"]), timeout=5):
                pass
            log("connected once to the bridge's Zander port, so it dials this PC")
        except OSError as error:
            log(f"could not reach the bridge's Zander port: {error}")

    events, fresh_since, last_fresh = [], None, None
    restart_done = pause_done = resume_done = False
    end = T0 + args.seconds
    while time.monotonic() < end:
        t = now()
        if args.restart_at is not None and not restart_done and t >= args.restart_at:
            restart_done = True
            try:
                post(f"http://{args.bridge}/api/restart")
                log("restart requested on the bridge web page")
            except OSError as error:
                log(f"restart request failed: {error}")
            events.append(("restart", t))
        if args.pause_at is not None and not pause_done and t >= args.pause_at:
            pause_done = True
            for port in ports.values():
                port.close()
            log(f"listeners closed for {args.pause_for:g} s (app closed)")
            events.append(("pause", t))
        if pause_done and not resume_done and t >= args.pause_at + args.pause_for:
            resume_done = True
            for port in ports.values():
                port.open()
            log("listeners open again (app started)")
            events.append(("resume", t))
        stale = [name for name in expect if not ports[name].fresh()]
        fresh = not stale
        if fresh and last_fresh is not True:
            log(f"fresh data on {', '.join(expect)}; connected: "
                f"{', '.join(n for n, p in ports.items() if p.state()[0]) or 'none'}")
            fresh_since = t
            events.append(("fresh", t))
        elif not fresh and last_fresh is True:
            log(f"data stale on {', '.join(stale)}")
            events.append(("stale", t))
        last_fresh = fresh
        time.sleep(0.2)

    print("summary:")
    for name, port in ports.items():
        connected, age = port.state()
        print(f"  {name}: {port.connects} connects, {port.closed_by_bridge} closed by the bridge, "
              f"{port.bytes} bytes, {'connected' if connected else 'not connected'}, "
              f"last data {'never' if age is None else f'{age:.1f} s ago'}")
    for kind in ("restart", "resume"):
        starts = [t for k, t in events if k == kind]
        if starts:
            later = [t for k, t in events if k == "fresh" and t > starts[0]]
            print(f"  fresh data {later[0] - starts[0]:.1f} s after the {kind}" if later
                  else f"  no fresh data after the {kind}")
    ok = last_fresh is True
    print(f"{'PASS' if ok else 'FAIL'} fresh data on {', '.join(expect)} at the end")
    for port in ports.values():
        port.close()
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
