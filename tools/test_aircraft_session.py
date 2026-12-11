"""The session tool against a fake bridge on this computer, then report and replay.

    python -m unittest discover -s tools -p "test_aircraft*.py"

No bridge, radio or network is used. The fake radio port is a loop, like the
bench DE-9 links, and a "power cut" is simulated by the scripted operator.
"""

from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import socket
import tempfile
import threading
import time
import unittest
from unittest.mock import patch
from urllib.parse import parse_qs, urlparse

import aircraft_report as report
import aircraft_session as session
import capture_replay as replay


def line(body):
    check = 0
    for c in body.encode():
        check ^= c
    return f"${body}*{check:02X}\r\n".encode()


FEEDS = {"zander": line("GPRMC,120000,A,,,,,,,,,"), "flarm": line("PFLAU,0,1,2,1,0,,0,,"), "supply": line("POV,V,12.40")}


class FakeBridge:
    def __init__(self):
        self.lock = threading.Lock()
        self.off = threading.Event()
        self.stop = threading.Event()
        self.clients = {name: [] for name in report.STREAMS}
        self.sent = {name: 0 for name in report.STREAMS}
        self.refused = 0
        self.boot()
        self.listeners = {}
        for name in report.STREAMS:
            listener = socket.create_server(("127.0.0.1", 0))
            self.listeners[name] = listener
            threading.Thread(target=self.accept, args=(name, listener), daemon=True).start()
        bridge = self

        class Handler(BaseHTTPRequestHandler):
            def log_message(self, *args):
                pass

            def do_GET(self):
                url = urlparse(self.path)
                query = {k: v[0] for k, v in parse_qs(url.query).items()}
                if bridge.off.is_set():
                    self.close_connection = True
                    return
                body = bridge.answer(url.path, query)
                data = body.encode() if isinstance(body, str) else json.dumps(body).encode()
                self.send_response(200)
                self.send_header("Content-Length", str(len(data)))
                self.end_headers()
                self.wfile.write(data)

        self.http = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        threading.Thread(target=self.http.serve_forever, daemon=True).start()
        threading.Thread(target=self.feed, daemon=True).start()
        self.ports = {name: x.getsockname()[1] for name, x in self.listeners.items()}

    def boot(self, starts=1):
        with self.lock:
            self.started = time.monotonic()
            self.chunks, self.bytes_from, self.bytes_to = [], dict.fromkeys(report.STREAMS, 0), 0
            self.starts = getattr(self, "starts", 0) + 1

    def millis(self):
        return int((time.monotonic() - self.started) * 1000) + 100

    def power_off(self):
        self.off.set()
        with self.lock:
            for clients in self.clients.values():
                for client in clients:
                    client.close()
                clients.clear()

    def power_on(self):
        self.boot()
        self.off.clear()

    def answer(self, path, query):
        with self.lock:
            if path == "/api/status":
                return {"firmware": "Wi-Fi bridge fake", "uptime_s": self.millis() // 1000,
                        "wifi": {"mode": "hotspot", "stations": [-40]},
                        "ports": [{"tcp_port": report.STREAMS[n], "baud": 19200, "uart_errors": 0, "short_writes": 0,
                                   "bytes_from_device": self.bytes_from[n], "tcp_clients": len(self.clients[n])}
                                  for n in ("zander", "flarm", "radio")]}
            if path == "/api/monitor":
                since = int(query["since"])
                return {"seq": len(self.chunks), "lost": False, "now": self.millis(),
                        "chunks": self.chunks[since:] if query["port"] == "2" else []}
            if path == "/api/log":
                lines = [{"q": 1, "b": self.starts, "t": 50, "c": 0, "l": "I", "s": "system",
                          "m": "Start, firmware fake, reset: power on"},
                         {"q": 2, "b": self.starts, "t": 60, "c": 0, "l": "D", "s": "system",
                          "m": "Memory free 150 kB, lowest 111 kB; heap 1/2/3 kB; hotspot, 1 phone(s)"}]
                return {"boot": self.starts, "seq": 2, "now": self.millis(), "lost": False,
                        "lines": [x for x in lines if x["q"] > int(query["since"])]}
            if path == "/api/settings":
                return {"items": []}
            return "".join(f"{n}\t0\t50\tI\tsystem\tStart, firmware fake, reset: power on\n"
                           for n in range(1, self.starts + 1))

    def accept(self, name, listener):
        while not self.stop.is_set():
            try:
                client, _ = listener.accept()
            except OSError:
                return
            with self.lock:
                if self.off.is_set() or (name == "radio" and self.clients[name]):
                    self.refused += name == "radio"
                    client.close()
                    continue
                self.clients[name].append(client)
            threading.Thread(target=self.receive, args=(name, client), daemon=True).start()

    def receive(self, name, client):
        while True:
            try:
                data = client.recv(4096)
            except OSError:
                break
            if not data:
                break
            if name == "radio":  # DE-9 loop: what goes to the radio comes back
                with self.lock:
                    now = self.millis()
                    for direction, at in ((1, now), (0, now + 10)):
                        self.chunks.append({"t": at, "d": direction, "x": data.hex()})
                    self.bytes_from["radio"] += len(data)
                    try:
                        client.sendall(data)
                    except OSError:
                        pass
        with self.lock:
            if client in self.clients[name]:
                self.clients[name].remove(client)
        client.close()

    def feed(self):
        while not self.stop.wait(0.2):
            if self.off.is_set():
                continue
            with self.lock:
                for name, data in FEEDS.items():
                    if name != "supply":
                        self.bytes_from[name] += len(data)
                    for client in self.clients[name]:
                        try:
                            client.sendall(data)
                        except OSError:
                            pass

    def close(self):
        self.stop.set()
        self.http.shutdown()
        self.http.server_close()
        self.power_off()
        for listener in self.listeners.values():
            listener.close()


class Operator:
    """Answers the prompts; switches the fake bridge on the power prompts."""

    def __init__(self, bridge):
        self.bridge, self.prompt, self.text = bridge, "", []

    def show(self, text):
        self.prompt = text
        self.text.append(text)

    def read(self, timeout=None):
        if timeout is not None:
            time.sleep(timeout)
            return "" if "sync clock" in self.prompt or "when filmed" in self.prompt else None
        p = self.prompt
        if "Findings for T2" in p:
            return "knob felt stiff"
        if "Master switch OFF" in p:
            self.bridge.power_off()
        elif "Master switch ON" in p:
            time.sleep(1.5)
            self.bridge.power_on()
        if "Type send" in p:
            return "send"
        if "Type the ACTIVE" in p:
            return "123.000"
        if "Does the panel show ACTIVE" in p:
            return "y"
        if "[y/n" in p:
            return "y"
        return ""


class ShortSession(session.Session):
    waits = []

    def wait(self, seconds, text):
        self.waits.append((seconds, text))
        super().wait(min(seconds, 8 if text == "navigation capture" else 2.5), text)


class SupplyFromStatus(unittest.TestCase):
    def test_voltage_becomes_a_supply_sentence_without_a_socket(self):
        with tempfile.TemporaryDirectory() as tmp:
            capture = session.Capture(Path(tmp), "127.0.0.1", {}, 80)
            capture.supply_from_status({"supply": {"volts": 13.0}})
            row = json.loads((Path(tmp) / "supply.jsonl").read_text(encoding="utf-8").splitlines()[0])
            sentence = bytes.fromhex(row["hex"]).decode()
            self.assertTrue(sentence.startswith("$POV,V,13.00*") and sentence.endswith("\r\n"))
            body, check = sentence[1:].strip().split("*")
            value = 0
            for char in body.encode():
                value ^= char
            self.assertEqual(check, f"{value:02X}")
            capture.supply_stream = True
            capture.supply_from_status({"supply": {"volts": 12.0}})
            self.assertEqual(len((Path(tmp) / "supply.jsonl").read_text(encoding="utf-8").splitlines()), 1)
            capture.close()


class EndToEnd(unittest.TestCase):
    def test_session_report_and_replay(self):
        bridge = FakeBridge()
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            capture = session.Capture(folder, "127.0.0.1", bridge.ports, bridge.http.server_address[1], supply_stream=True)
            operator = Operator(bridge)
            with patch.object(session, "STATUS_EVERY", 0.5), patch.object(session, "LOG_EVERY", 0.3):
                run = ShortSession(capture, operator, {"format": 1}, session.parse_freqs("123.500,124.000"),
                                   cut_wait=7.0)
                capture.start()
                try:
                    time.sleep(0.5)
                    run.run(["T2", "T3", "T4", "T6", "T9"])
                    time.sleep(1)
                finally:
                    capture.close()
                    run.save()
                    bridge.close()

            self.assertEqual([w for w, t in ShortSession.waits if t.startswith("recovery")], [7.0] * 3)
            data = report.load(folder)
            frames = report.radio_frames(data["radio"])
            asked = [report.pair_frame(800, s) for s in session.parse_freqs("123.500,124.000")]
            self.assertEqual([f["raw"] for f in frames["to"][0]], asked + asked * 3)  # T3, then six in T4
            self.assertEqual((folder / "zander.bin").read_bytes()[:len(FEEDS["zander"])], FEEDS["zander"])
            self.assertEqual((folder / "zander.bin").stat().st_size,
                             sum(len(x["hex"]) // 2 for x in data["zander"]))

            text, verdicts = report.report(folder)
            self.assertEqual({c: v for c, v in verdicts.items() if v != "not run"},
                             {c: "PASS" for c in ("T2", "T3", "T4", "T6", "T9")}, text)
            self.assertIn("3 restart(s) seen", text)
            self.assertIn("111 kB", text)
            self.assertIn("power on", text)
            self.assertIn("Findings: → knob felt stiff", text)
            self.assertEqual(set(run.meta["cards"].values()), {"finished"})

            timeline = replay.events(folder, "T3")
            self.assertEqual({s for _, s, _ in timeline}, {"zander", "flarm", "supply", "radio"})
            server = replay.Server("127.0.0.1", dict.fromkeys(report.STREAMS, 0))
            try:
                client = socket.create_connection(("127.0.0.1", server.port("zander")), timeout=5)
                self.assertTrue(server.connected.wait(5))
                replay.play(server, timeline, speed=50)
                self.assertTrue(client.recv(4096).startswith(b"$GPRMC"))
                client.close()
            finally:
                server.close()


class Interrupted(unittest.TestCase):
    def test_card_stopped_by_the_operator_stays_open(self):
        class Stop(Operator):
            def read(self, timeout=None):
                if "sky view" in self.prompt:
                    raise KeyboardInterrupt
                return super().read(timeout)

        bridge = FakeBridge()
        with tempfile.TemporaryDirectory() as tmp:
            capture = session.Capture(Path(tmp), "127.0.0.1", bridge.ports, bridge.http.server_address[1])
            run = ShortSession(capture, Stop(bridge), {"format": 1}, [])
            try:
                with self.assertRaises(KeyboardInterrupt):
                    run.run(["T6"])
                saved = json.loads((Path(tmp) / "session.json").read_text(encoding="utf-8"))
            finally:
                capture.close()
                bridge.close()
        self.assertEqual(saved["cards"], {"T6": "interrupted"})


if __name__ == "__main__":
    unittest.main()
