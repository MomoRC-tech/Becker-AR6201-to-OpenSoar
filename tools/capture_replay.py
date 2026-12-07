"""Serve a captured session on the bridge's TCP ports with the original timing.

    python tools/capture_replay.py <session folder> [--card T6] [--loop]

OpenSoar on a phone or PC connects to this computer as it would to the bridge:
TCP client, ports 10110 (Zander), 2000 (FLARM), 4352 (Becker) and 4353 (supply,
driver OpenVario). The radio port sends what the radio sent; frames the app
sends are decoded and printed, and go nowhere. Standard library only.
"""

import argparse
from pathlib import Path
import socket
import sys
import threading
import time

import aircraft_report as report


def events(folder: Path, card: str = "", max_gap: float = 0.0):
    """[(seconds from the start, stream, bytes)] in time order."""
    data = report.load(folder)
    out = []
    for stream in report.STREAMS:
        out += [(r["t"], stream, bytes.fromhex(r["hex"])) for r in data[stream]
                if "hex" in r and r.get("dir", "from") == "from"]
    out.sort(key=lambda e: e[0])
    if card:
        end = max((e[0] for e in out), default=0)
        spans = report.windows(data["markers"], card, end)
        out = [e for e in out if any(a <= e[0] <= b for a, b in spans)]
    timeline, at, previous = [], 0.0, None
    for t, stream, payload in out:
        if previous is not None:
            gap = (t - previous) / 1000
            at += min(gap, max_gap) if max_gap else gap
        previous = t
        timeline.append((at, stream, payload))
    return timeline


class Server:
    def __init__(self, bind: str, ports: dict):
        self.clients = {name: [] for name in ports}
        self.listeners = {}
        self.lock = threading.Lock()
        self.connected = threading.Event()
        try:
            for name, port in ports.items():
                listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
                listener.bind((bind, port))
                listener.listen()
                self.listeners[name] = listener
                threading.Thread(target=self.accept, args=(name, listener), daemon=True).start()
        except OSError:
            self.close()
            raise

    def port(self, name: str) -> int:
        return self.listeners[name].getsockname()[1]

    def accept(self, name: str, listener):
        while True:
            try:
                client, address = listener.accept()
            except OSError:
                return
            client.settimeout(1)
            with self.lock:
                self.clients[name].append(client)
            print(f"{name}: {address[0]} connected", flush=True)
            self.connected.set()
            threading.Thread(target=self.receive, args=(name, client), daemon=True).start()

    def receive(self, name: str, client):
        buf = b""
        while True:
            try:
                data = client.recv(4096)
            except socket.timeout:
                continue
            except OSError:
                break
            if not data:
                break
            if name != "radio":
                continue
            buf += data
            frames, _ = report.decode([({}, buf)])
            for frame in frames:
                print(f"radio: app sent {report.frame_text(frame)}  [{frame['raw'].hex(' ').upper()}]", flush=True)
            if frames:
                buf = buf[buf.rindex(frames[-1]["raw"]) + len(frames[-1]["raw"]):]
            buf = buf[-260:]
        self.drop(name, client)

    def drop(self, name: str, client):
        with self.lock:
            if client not in self.clients[name]:
                return
            self.clients[name].remove(client)
        client.close()
        print(f"{name}: app disconnected", flush=True)

    def send(self, name: str, data: bytes):
        with self.lock:
            clients = list(self.clients[name])
        for client in clients:
            try:
                client.sendall(data)
            except OSError:
                self.drop(name, client)

    def close(self):
        for listener in self.listeners.values():
            listener.close()
        for name, clients in self.clients.items():
            for client in list(clients):
                self.drop(name, client)


def play(server: Server, timeline, speed: float = 1.0):
    started, report_at = time.monotonic(), 30.0
    total = timeline[-1][0] / speed
    for at, stream, payload in timeline:
        while (left := started + at / speed - time.monotonic()) > 0:
            time.sleep(min(left, 0.5))
        server.send(stream, payload)
        if at / speed >= report_at:
            print(f"  {at / speed:.0f} of {total:.0f} s", flush=True)
            report_at += 30


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("folder", type=Path, help="session folder")
    parser.add_argument("--card", default="", help="replay one card only, e.g. T6")
    parser.add_argument("--speed", type=float, default=1.0, help="2 plays twice as fast")
    parser.add_argument("--max-gap", type=float, default=0.0, help="shorten silences to this many seconds")
    parser.add_argument("--loop", action="store_true", help="start again at the end")
    parser.add_argument("--now", action="store_true", help="do not wait for the first app")
    parser.add_argument("--bind", default="0.0.0.0")
    args = parser.parse_args(argv)
    if args.speed <= 0:
        parser.error("--speed must be positive")
    timeline = events(args.folder, args.card.upper(), args.max_gap)
    if not timeline:
        print("FAIL no captured data to replay", file=sys.stderr)
        return 1
    try:
        server = Server(args.bind, report.STREAMS)
    except OSError as error:
        print(f"FAIL cannot listen: {error}", file=sys.stderr)
        return 1
    seconds = timeline[-1][0] / args.speed
    print(f"{len(timeline)} chunks, {seconds:.0f} s. Ports: "
          + ", ".join(f"{name} {server.port(name)}" for name in report.STREAMS), flush=True)
    try:
        if not args.now:
            print("Waiting for the first app ...", flush=True)
            while not server.connected.wait(0.5):
                pass
            time.sleep(3)  # the other device entries connect
        while True:
            print(f"Replay starts, ends about {time.strftime('%H:%M:%S', time.localtime(time.time() + seconds))}", flush=True)
            play(server, timeline, args.speed)
            if not args.loop:
                break
        print("Replay finished.")
    except KeyboardInterrupt:
        return 130
    finally:
        server.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
