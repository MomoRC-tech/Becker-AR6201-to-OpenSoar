"""Run the aircraft ground test cards and capture the whole session.

    python tools/aircraft_session.py --out <private folder> --freqs 123.500,124.000

Run it on a laptop on the bridge hotspot (docs/project/aircraft-ground-test.md).
It prompts card by card and meanwhile records Zander, FLARM and supply voltage
over TCP, the Becker line through the data monitor, the bridge log and status.
Evaluate the folder with aircraft_report.py. Standard library only.

At any prompt:  m <text>  note a remark    clock  show the sync clock
                skip      leave the card   Ctrl+C end the session
Cards T3 and T4 send frequency commands to the radio, after asking.
"""

import argparse
import hashlib
import json
import os
from pathlib import Path
import queue
import socket
import sys
import threading
import time
import urllib.request

import aircraft_report as report

REPOSITORY = Path(__file__).resolve().parents[1]
MONITOR_EVERY = 0.2
LOG_EVERY = 2.0
STATUS_EVERY = 5.0
SILENT_RECONNECT = 10.0  # a TCP stream this quiet is reopened: a power cut leaves a dead socket
# Prompts name the device to touch: the phone with OpenSoar is not the one running this tool.
APP = "OpenSoar phone (4a or Tom's)"
ENTRY = "Config > Devices > AR62xx"


DOWN_WARN_EVERY = 30.0  # seconds between repeats of the lost-bridge warning

def now_ms() -> int:
    return int(time.time() * 1000)


class Capture:
    """Background threads that write the session folder."""

    def __init__(self, folder: Path, host: str, ports: dict, http_port: int = 80, supply_stream: bool = False):
        self.folder, self.host, self.ports, self.http_port = folder, host, ports, http_port
        self.stop = threading.Event()
        self.lock = threading.Lock()
        self.files = {}
        self.threads = []
        self.card = None
        self.supply_stream = supply_stream  # False: the voltage comes from the status poll, one socket less
        self.seen = {name: 0 for name in report.STREAMS}  # bytes from each device
        self.radio_tail = bytearray()  # latest bytes from the radio
        self.radio_index = 2
        self.status = None  # latest good /api/status, None while unreachable

    # files
    def write(self, name: str, data: bytes):
        with self.lock:
            f = self.files.get(name)
            if f is None:
                f = self.files[name] = open(self.folder / name, "ab")
            f.write(data)
            f.flush()

    def record(self, name: str, **values):
        values.setdefault("t", now_ms())
        self.write(f"{name}.jsonl", (json.dumps(values, ensure_ascii=False) + "\n").encode())

    def mark(self, kind: str, text: str = "", **values):
        self.record("markers", kind=kind, card=self.card, text=text, **values)

    def get(self, path: str, timeout: float = 3.0) -> bytes:
        with urllib.request.urlopen(f"http://{self.host}:{self.http_port}{path}", timeout=timeout) as reply:
            return reply.read()

    # threads
    def start(self):
        jobs = [(self.stream, (name,)) for name in ("zander", "flarm") + (("supply",) if self.supply_stream else ())]
        jobs += [(self.monitor, ()), (self.log, ()), (self.poll_status, ())]
        for target, args in jobs:
            thread = threading.Thread(target=target, args=args, daemon=True)
            thread.start()
            self.threads.append(thread)

    def close(self):
        self.stop.set()
        for thread in self.threads:
            thread.join(timeout=8)
        try:
            self.save_log()
        except OSError as error:
            print(f"Saved log not read: {error}")
        with self.lock:
            for f in self.files.values():
                f.close()
            self.files = {}

    def save_log(self):
        content, path = self.get("/api/saved", timeout=10), self.folder / "saved.log"
        if path.is_file() and path.read_bytes() != content:  # a resumed session keeps the earlier reading
            os.replace(path, self.folder / f"saved-{now_ms()}.log")
        path.write_bytes(content)

    def stream(self, name: str):
        sock, up, last = None, False, 0.0
        while not self.stop.is_set():
            if sock is None:
                try:
                    sock = socket.create_connection((self.host, self.ports[name]), timeout=3)
                    sock.settimeout(0.5)
                except OSError:
                    if up:  # the quiet reconnect found the bridge gone
                        self.mark("link", f"{name} lost", stream=name, up=False)
                        up = False
                    self.stop.wait(1)
                    continue
                if not up:
                    self.mark("link", f"{name} connected", stream=name, up=True)
                    up = True
                last = time.monotonic()
            try:
                data = sock.recv(4096)
            except socket.timeout:
                if time.monotonic() - last > SILENT_RECONNECT:
                    sock.close()
                    sock = None
                continue
            except OSError:
                data = b""
            if not data:
                sock.close()
                sock = None
                self.mark("link", f"{name} lost", stream=name, up=False)
                up = False
                self.stop.wait(1)
                continue
            last = time.monotonic()
            self.seen[name] += len(data)
            if name != "supply":
                self.write(f"{name}.bin", data)
            self.record(name, hex=data.hex())
        if sock:
            sock.close()

    def monitor(self):
        since, boot = 0, None
        while not self.stop.is_set():
            try:
                reply = json.loads(self.get(f"/api/monitor?port={self.radio_index}&since={since}"))
            except (OSError, ValueError):
                self.stop.wait(MONITOR_EVERY)
                continue
            got = now_ms()
            started = got - reply["now"]  # bridge start on the laptop clock
            if boot is not None and started - boot > 3000:
                self.record("radio", restart=True)
                boot = started
                if since:
                    since = 0
                    continue
            boot = started if boot is None else min(boot, started)
            if reply["lost"]:
                self.record("radio", lost=True)
            since = reply["seq"]
            for chunk in reply["chunks"]:
                data = bytes.fromhex(chunk["x"])
                direction = "to" if chunk["d"] else "from"
                self.record("radio", t=got - (reply["now"] - chunk["t"]), bridge_ms=chunk["t"],
                            dir=direction, hex=chunk["x"])
                if direction == "from":
                    self.seen["radio"] += len(data)
                    self.radio_tail = (self.radio_tail + data)[-1024:]
            self.stop.wait(MONITOR_EVERY)

    def log(self):
        since, boot, known = 0, None, {}  # known: lines recorded, with their time
        while not self.stop.is_set():
            try:
                reply = json.loads(self.get(f"/api/log?since={since}&clock={now_ms()}"))
            except (OSError, ValueError):
                self.stop.wait(LOG_EVERY)
                continue
            got = now_ms()
            started = got - reply["now"]
            if boot is not None and started - boot > 3000 and since:
                since, boot = 0, started
                continue
            boot = started
            since = reply["seq"]
            for line in reply["lines"]:
                key = (line["q"], line["t"], line["m"])
                clock = line["c"] or (started + line["t"] if line["b"] == reply["boot"] else 0)
                # Numbering starts again after a power cut: only a line of the same time is a repeat.
                if key in known and (not clock or abs(clock - known[key]) < 3000):
                    continue
                known[key] = clock
                self.record("log", t=got, q=line["q"], b=line["b"], ms=line["t"], c=clock,
                            l=line["l"], s=line["s"], m=line["m"])
            self.stop.wait(LOG_EVERY)

    def poll_status(self):
        previous, down, warned = None, False, 0.0
        while not self.stop.is_set():
            try:
                status = json.loads(self.get("/api/status"))
            except (OSError, ValueError) as error:
                self.record("status", error=str(error))
                self.status = None
                if not down:
                    self.down_since, down = time.monotonic(), True
                if time.monotonic() - warned >= DOWN_WARN_EVERY:
                    warned = time.monotonic()
                    print(f"\n  ! {self.down_text()}")
                    self.mark("bridge_lost", self.down_text())
                self.stop.wait(1)
                continue
            self.down_since = None
            self.record("status", status=status)
            self.supply_from_status(status)
            if previous is not None and status["uptime_s"] < previous["uptime_s"]:
                print(f"\n  ! bridge restarted, up {status['uptime_s']} s")
                self.mark("restart", "bridge restarted")
            elif down:
                print("\n  ! bridge answering again")
            for index, port in enumerate(status.get("ports", [])):
                if port["tcp_port"] == report.STREAMS["radio"]:
                    self.radio_index = index
            previous, down = status, False
            self.status = status
            self.stop.wait(STATUS_EVERY)

    def supply_from_status(self, status: dict):
        """Without the supply socket (the bridge allows 6 app connections in all), write the voltage as the
        sentence the supply port would have sent."""
        volts = (status.get("supply") or {}).get("volts")
        if self.supply_stream or not isinstance(volts, (int, float)):
            return
        body = f"POV,V,{volts:.2f}"
        check = 0
        for char in body.encode():
            check ^= char
        data = f"${body}*{check:02X}\r\n".encode()
        self.seen["supply"] += len(data)
        self.record("supply", hex=data.hex(), source="status")

    def down_text(self) -> str:
        """Why the bridge may be unreachable, with the time it has been."""
        since = getattr(self, "down_since", None)
        seconds = 0 if since is None else time.monotonic() - since
        return (f"BRIDGE NOT ANSWERING for {seconds:.0f} s: check that this phone is on the bridge hotspot "
                "(rejoin it) and that the bridge has power; the recording has a hole until then")

    def radio_state(self):
        """Latest active/standby frame the radio sent, or None."""
        frames, _ = report.decode([({}, bytes(self.radio_tail))])
        return next((f for f in reversed(frames) if "active" in f), None)


class RadioOwner:
    """The tool as the app on the radio port (cards T2 to T4)."""

    def __init__(self, host: str, port: int):
        self.host, self.port, self.sock = host, port, None

    def open(self) -> bool:
        self.close()
        try:
            sock = socket.create_connection((self.host, self.port), timeout=3)
            sock.settimeout(1.5)
            try:
                if not sock.recv(256):  # a second app is accepted and closed at once
                    sock.close()
                    return False
            except socket.timeout:
                pass
        except OSError:
            return False
        sock.settimeout(1)
        self.sock = sock
        threading.Thread(target=self.drain, args=(sock,), daemon=True).start()
        return True

    def drain(self, sock):  # an app that does not read the radio is closed by the bridge
        while self.sock is sock:
            try:
                if not sock.recv(4096):
                    break
            except socket.timeout:
                continue
            except OSError:
                break
        if self.sock is sock:
            self.sock = None

    def send(self, data: bytes) -> bool:
        if self.sock is None and not self.open():
            return False
        try:
            self.sock.sendall(data)
            return True
        except (OSError, AttributeError):
            self.close()
            return False

    def close(self):
        sock, self.sock = self.sock, None
        if sock:
            sock.close()


class Console:
    def __init__(self):
        self.lines = queue.Queue()
        threading.Thread(target=self._read, daemon=True).start()

    def _read(self):
        for line in sys.stdin:
            self.lines.put(line.rstrip("\r\n"))
        self.lines.put(None)

    def read(self, timeout=None):
        """Next typed line, or None after `timeout` seconds. End of input ends the session."""
        while True:  # short waits: a blocking get would hold back Ctrl+C on Windows
            try:
                line = self.lines.get(timeout=0.5 if timeout is None else timeout)
                break
            except queue.Empty:
                if timeout is not None:
                    return None
        if line is None:
            raise KeyboardInterrupt
        return line

    def show(self, text: str):
        print(text, flush=True)


class Skip(Exception):
    pass


DIGITS = {c: rows.split("/") for c, rows in {
    "0": "###/# #/# #/# #/###", "1": "  #/  #/  #/  #/  #", "2": "###/  #/###/#  /###", "3": "###/  #/###/  #/###",
    "4": "# #/# #/###/  #/  #", "5": "###/#  /###/  #/###", "6": "###/#  /###/# #/###", "7": "###/  #/  #/  #/  #",
    "8": "###/# #/###/# #/###", "9": "###/# #/###/  #/###", ":": " /#/ /#/ ", ".": " / / / /#"}.items()}


def big_clock(t: float) -> str:
    text = time.strftime("%H:%M:%S", time.localtime(t)) + f".{int(t * 10) % 10}"
    return "\n".join("  ".join(DIGITS[c][row].replace("#", "██").replace(" ", "  ") for c in text) for row in range(5))


class Session:
    def __init__(self, capture: Capture, console, meta: dict, freqs: list, time_scale: float = 1.0,
                 cut_wait: float = 45.0):
        self.capture, self.console, self.meta, self.freqs = capture, console, meta, freqs
        self.scale = time_scale
        self.cut_wait = cut_wait
        self.radio = RadioOwner(capture.host, capture.ports["radio"])
        self.meta.setdefault("answers", [])

    def save(self):
        path = self.capture.folder / "session.json"
        temp = path.with_suffix(".tmp")
        temp.write_text(json.dumps(self.meta, indent=2, ensure_ascii=False), encoding="utf-8")
        os.replace(temp, path)

    # console
    def command(self, line: str) -> bool:
        if line.startswith("m "):
            self.capture.mark("note", line[2:])
            self.console.show("  noted")
        elif line == "clock":
            self.clock()
        elif line == "skip":
            raise Skip
        else:
            return False
        return True

    def prompting(self, kind: str, text: str, seconds: float = 0):
        """Tell a console with buttons (field_web.py) what kind of answer comes next."""
        getattr(self.console, "prompting", lambda *a: None)(kind, text, seconds)

    def input(self, prompt: str, kind: str = "text") -> str:
        self.prompting(kind, prompt)
        self.console.show(prompt)
        while True:
            line = self.console.read().strip()
            if not self.command(line):
                return line

    def enter(self, text: str, kind: str = "enter"):
        """An instruction; the operator presses Enter when done."""
        self.capture.mark("action", text)
        self.input(f"\n▶ {text}\n  [Enter]", "done")
        self.capture.mark(kind, text)

    def ask(self, key: str, question: str, expect: str = "") -> str:
        self.capture.mark("prompt", question)
        while True:
            answer = self.input(f"? {question}" + (" [y/n, ? = cannot tell]" if expect else ""),
                                "yesno" if expect else "text")
            if not expect or answer.lower() in ("y", "n", "?"):
                break
        self.meta["answers"].append({"card": self.capture.card, "t": now_ms(), "key": key, "q": question,
                                     "expect": expect, "a": answer})
        self.save()
        return answer

    def wait(self, seconds: float, text: str):
        seconds *= self.scale
        self.capture.mark("prompt", text)
        self.prompting("wait", text, seconds)
        self.console.show(f"\n⏳ {text}: {seconds:.0f} s, until {time.strftime('%H:%M:%S', time.localtime(time.time() + seconds))}"
                          "  (m <text> notes, skip ends the card)")
        end = time.monotonic() + seconds
        report_at = time.monotonic() + 60
        while (left := end - time.monotonic()) > 0:
            line = self.console.read(timeout=min(left, 1.0))
            if line is not None:
                self.command(line.strip())
            if time.monotonic() >= report_at:
                self.console.show(f"  {left:.0f} s left. {self.health()}")
                report_at += 60

    def clock(self):
        self.prompting("clock", "Film this clock with a camera (not the OpenSoar phone)")
        self.console.show("Film this screen's clock with a camera (not the OpenSoar phone), then press Enter HERE.")
        self.capture.mark("clock", "sync clock shown")
        os.system("")  # enables ANSI on Windows
        while self.console.read(timeout=0.1) is None:
            self.console.show("\x1b[2J\x1b[H" + big_clock(time.time()) + "\n\n  [Enter] when filmed")
        self.capture.mark("clock", "sync clock closed")

    def health(self) -> str:
        status = self.capture.status
        state = self.capture.down_text() if status is None else f"bridge up {status['uptime_s']} s"
        return state + ", bytes " + ", ".join(f"{k} {v}" for k, v in self.capture.seen.items())

    # radio
    def own_radio(self):
        self.enter(f"{APP}: {ENTRY} > DISABLE (this test program takes the radio)")
        while not self.radio.open():
            self.input("  The radio port is not free. Disable AR62xx on every OpenSoar phone, then [Enter] (or skip)", "done")
        self.capture.mark("action", "tool owns the radio port")

    def active_channel(self) -> int:
        state = self.capture.radio_state()
        if state and self.input(f"? Does the panel show ACTIVE {report.label(state['active'])}? [y/n]", "yn").lower() == "y":
            return state["active"]
        while True:
            typed = self.input("? Type the ACTIVE frequency the panel shows, e.g. 123.500")
            try:
                return report.channel_id(round(float(typed.replace(",", ".")) * 1000))
            except ValueError as error:
                self.console.show(f"  {error}")

    def heed(self):
        """Act on a waiting skip or stop before anything is sent."""
        while (line := self.console.read(timeout=0)) is not None:
            self.command(line.strip())

    def send_pair(self, active: int, standby: int):
        self.heed()
        frame = report.pair_frame(active, standby)
        self.capture.mark("tx", f"sent {report.label(active)} / {report.label(standby)}",
                          active=active, standby=standby, hex=frame.hex())
        if not self.radio.send(frame):
            self.capture.mark("note", "send failed: radio port not connected")
            self.console.show("  ! not sent, the radio port is not connected")
        else:
            self.console.show(f"  sent: active {report.label(active)}, standby {report.label(standby)}")

    def confirm_sending(self):
        if not self.freqs:
            self.console.show("No --freqs given: card skipped.")
            raise Skip
        if self.input(f"This card sends commands to the radio with standby "
                      f"{', '.join(report.label(f) for f in self.freqs)}. Type send to go on, or skip", "send") != "send":
            raise Skip

    # cards
    def t0(self):
        self.enter("With a camera: photograph type plates, radio power-up screen and settings menus")
        for key, question in (
                ("radio_versions", "Radio CM and CH versions from the power-up screen"),
                ("baud_radio", "Radio interface 2 baud rate"),
                ("radio_tandem", "Radio interface 2 menu: Tandem and other values"),
                ("baud_zander", "Zander output baud rate"),
                ("zander_settings", "Zander output settings and firmware"),
                ("baud_flarm", "FLARM baud rate"),
                ("flarm_settings", "FLARM type, firmware and settings"),
                ("j1", "Radio J1 connector: which pins are occupied")):
            self.ask(key, question)

    def t1(self):
        orders = ("bridge first, then radio", "radio first, then bridge", "both with the master switch")
        for order in orders:
            if self.input(f"\nStartup order '{order}': [Enter] to run it, n if the installation does not allow it", "order") == "n":
                self.capture.mark("note", f"order not possible: {order}")
                continue
            for n in range(1, 4):
                self.enter(f"({n}/3) Switch bridge and radio OFF; press Enter as you do it", "power")
                self.wait(5, "off")
                self.enter(f"({n}/3) Switch ON, {order}; press Enter as you switch the first one", "power_on")
                self.wait(30, "starting")

    def t2(self):
        self.own_radio()
        try:
            self.wait(300, "radio idle, touch nothing")
            for action in ("change the ACTIVE frequency", "change the STANDBY frequency", "SWAP active and standby",
                           "turn the VOLUME", "turn the SQUELCH", "switch DUAL WATCH on and off again"):
                self.enter(f"On the radio panel: {action}")
                self.wait(5, f"after: {action}")
        finally:
            self.radio.close()

    def t3(self):
        self.confirm_sending()
        self.own_radio()
        try:
            active = self.active_channel()
            for n, standby in enumerate(self.freqs, 1):
                self.send_pair(active, standby)
                self.wait(10, "watch the panel")
                self.ask(f"standby_{n}", f"Panel shows STANDBY {report.label(standby)}?", "y")
                if self.ask(f"active_{n}", f"ACTIVE still {report.label(active)}?", "y").lower() == "n":
                    self.console.show("! ACTIVE changed: card stopped. Set the radio back before going on.")
                    raise Skip
        finally:
            self.radio.close()

    def t4(self):
        self.confirm_sending()
        self.own_radio()
        try:
            active = self.active_channel()
            self.enter("Get ready to turn the STANDBY knob when told")
            for n in range(6):
                if n == 2:
                    self.console.show("\a\n▶▶ TURN THE STANDBY KNOB NOW, a few steps, and stop")
                    self.capture.mark("action", "turn the standby knob")
                self.send_pair(active, self.freqs[n % len(self.freqs)])
                self.wait(3, "command series")
            self.wait(10, "settle")
            self.ask("final_standby", "Which STANDBY does the panel show now?")
            self.ask("active_unchanged", f"ACTIVE still {report.label(active)}?", "y")
        finally:
            self.radio.close()

    def t5(self):
        self.enter(f"{APP}: {ENTRY} > ENABLE, wait until it is connected")
        self.wait(10, "app connects")
        for key, action, question in (
                ("standby", f"{APP}: set a STANDBY frequency", "Radio panel shows that standby?"),
                ("active", f"{APP}: set an ACTIVE frequency", "Radio panel shows that active?"),
                ("reconnect", f"{APP}: close OpenSoar, open it again", "Fresh data back by itself on the OpenSoar phone?"),
                ("wifi", f"{APP}: Wi-Fi off, wait 10 s, Wi-Fi on", "Fresh data back by itself on the OpenSoar phone?")):
            self.enter(action)
            self.wait(15, action)
            self.ask(key, question, "y")

    def t6(self):
        self.enter(f"Aircraft with sky view, {APP} running")
        self.wait(1800, "navigation capture")
        self.ask("fix", f"Did the {APP} show position and FLARM data the whole time?")

    def t7(self):
        self.enter("Bridge OFF; press Enter as you switch it off", "power")
        self.enter("Radio on, squelch as normal: listen, read the compass, check FLARM")
        self.enter("Bridge ON; press Enter as you switch it on", "power_on")
        self.wait(30, "bridge starting")
        self.ask("noise_bridge", "Any new noise or squelch opening with the bridge on?", "n")
        self.ask("compass_bridge", "Did the compass change with the bridge on or off?", "n")
        self.enter(f"{APP}: Wi-Fi OFF, listen and read the compass, then Wi-Fi ON")
        self.ask("noise_wifi", "Any new noise or squelch opening with Wi-Fi traffic?", "n")
        self.ask("compass_wifi", "Did the compass change with Wi-Fi traffic?", "n")
        self.ask("flarm", "Does FLARM show and warn as before?", "y")
        question = "Anything unusual during the transmission?"
        text = "One short transmission on the agreed frequency with the agreed call (radio rules)"
        if self.input(f"\n▶ {text}\n  [Enter] after transmitting, n to leave it out", "transmit").lower() == "n":
            self.meta["answers"].append({"card": self.capture.card, "t": now_ms(), "key": "transmit",
                                         "q": "Transmission left out", "expect": "n", "a": "?"})
            self.save()
            return
        self.capture.mark("enter", text)
        self.wait(10, "after transmission")
        self.ask("transmit", question, "n")

    def t8(self):
        for condition in ("canopy closed", "canopy open"):
            self.enter(f"{APP} in its mount, {condition}")
            self.capture.mark("condition", condition)
            self.wait(150, condition)

    def t9(self):
        self.enter(f"Data flowing and shown on the {APP}")
        for n in range(1, 4):
            self.enter(f"({n}/3) Master switch OFF; press Enter as you do it", "power")
            self.wait(5, "off")
            self.enter(f"({n}/3) Master switch ON; press Enter as you do it", "power_on")
            self.wait(self.cut_wait, "recovery, do not touch the OpenSoar phone")
            self.ask(f"fresh_{n}", "Fresh data on the OpenSoar phone without pressing Reconnect?", "y")
            self.ask(f"seconds_{n}", "Seconds until it showed, if you saw it")
        try:
            self.capture.save_log()
        except OSError as error:
            self.console.show(f"  saved log not read now: {error}")

    def run(self, cards: list):
        self.capture.card = None
        self.save()
        self.clock()
        for card in cards:
            self.capture.card = None
            title = report.CARD_TITLES[card]
            line = "" if card == "LOG" else self.console_start(card, title)
            if line == "skip":
                continue
            self.capture.card = card
            self.capture.mark("card_start", title)
            states = self.meta.setdefault("cards", {})
            states[card] = "interrupted"  # stays so if the tool is stopped or killed
            self.save()
            try:
                getattr(self, card.lower())()
                states[card] = "finished"
            except Skip:
                states[card] = "stopped early"
                self.capture.mark("note", "card skipped or stopped by the operator")
            finally:
                self.radio.close()
                self.capture.mark("card_end", title)
                self.save()
            self.findings(card)
        self.capture.card = None

    def log(self):
        """Record for as long as the operator likes; nothing is sent and the radio stays free."""
        text = "Just logging: Zander, FLARM and radio traffic are recorded until you finish"
        self.prompting("log", text)
        self.console.show(f"\n⏺ {text}  ([Enter] to finish, m <text> notes)")
        copy_at = time.monotonic() + 300
        while True:
            line = self.console.read(timeout=1.0)
            if line is not None and not self.command(line.strip()):
                return
            if time.monotonic() >= copy_at:
                self.checkpoint()
                copy_at += 300

    def checkpoint(self):
        """Called every few minutes of free logging (field_test.py copies the data then)."""

    def findings(self, card: str):
        """Optional free text after a card; the report lists it under that card."""
        question = f"\n? Findings for {card}? Type them and press Enter (just Enter = none)"
        self.console.show(question)
        while True:
            self.prompting("findings", question)
            line = self.console.read().strip().removeprefix("m ")
            if line in ("", "skip"):
                return
            self.meta["answers"].append({"card": card, "t": now_ms(), "key": "findings", "q": "Findings:", "a": line})
            self.save()
            self.console.show("  saved. Type more, or just Enter to go on")

    def console_start(self, card: str, title: str) -> str:
        self.prompting("start", f"{card} {title}")
        self.console.show(f"\n=== {card} {title} ===  {self.health()}\n[Enter] to start, skip to leave it out")
        while True:
            line = self.console.read().strip()
            if line == "skip":
                return line
            if not self.command(line):
                return line


def parse_freqs(text: str) -> list:
    return [report.channel_id(round(float(f) * 1000)) for f in text.split(",") if f.strip()]


def main(argv=None, console=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("host", nargs="?", default="10.10.10.10", help="bridge address (default: hotspot 10.10.10.10)")
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument("--out", type=Path, help="private folder; a <date>-<time> session folder is made in it")
    target.add_argument("--resume", type=Path, help="session folder to continue")
    parser.add_argument("--freqs", default="", help="standby frequencies for T3 and T4, comma separated")
    parser.add_argument("--cards", default=",".join(c for c in report.CARD_TITLES if c != "LOG"),
                        help="cards to run, e.g. T6,T8; LOG records until you press Enter")
    parser.add_argument("--supply-stream", action="store_true",
                        help="read the supply voltage from its TCP port (4353) instead of the status poll; uses one more of the bridge's 6 app connections")
    parser.add_argument("--image", type=Path, help="firmware .bin on the bridge; its SHA-256 is recorded")
    parser.add_argument("--time-scale", type=float, default=1.0, help="shorten the timers for a rehearsal, e.g. 0.1")
    parser.add_argument("--cut-wait", type=float, default=45.0, help="card T9: seconds to wait after each power-on (default 45)")
    args = parser.parse_args(argv)
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(errors="replace")
    cards = [c.strip().upper() for c in args.cards.split(",") if c.strip()]
    if unknown := [c for c in cards if c not in report.CARD_TITLES]:
        parser.error(f"unknown card(s): {', '.join(unknown)}")
    try:
        freqs = parse_freqs(args.freqs)
    except ValueError as error:
        parser.error(str(error))
    folder = args.resume or args.out / time.strftime("%Y-%m-%d-%H%M%S")
    if folder.resolve().is_relative_to(REPOSITORY):
        parser.error("the session folder holds private data: choose a folder outside the repository")
    if args.resume:
        meta = json.loads((folder / "session.json").read_text(encoding="utf-8"))
    else:
        folder.mkdir(parents=True)
        meta = {"format": report.FORMAT, "started": time.strftime("%Y-%m-%d %H:%M:%S %z")}
    meta.update(host=args.host, time_scale=args.time_scale, cut_wait=args.cut_wait)
    if freqs:
        meta["freqs"] = ", ".join(report.label(f) for f in freqs)
    if args.image:
        meta["image_sha256"] = hashlib.sha256(args.image.read_bytes()).hexdigest()

    capture = Capture(folder, args.host, dict(report.STREAMS), supply_stream=args.supply_stream)
    try:
        meta["firmware"] = json.loads(capture.get("/api/status"))["firmware"]
        meta["settings"] = json.loads(capture.get("/api/settings"))
    except (OSError, ValueError) as error:
        print(f"FAIL the bridge does not answer at {args.host}: {error}", file=sys.stderr)
        return 1
    console = console or Console()
    session = Session(capture, console, meta, freqs, args.time_scale, args.cut_wait)
    getattr(console, "attach", lambda s: None)(session)
    print(f"Session folder: {folder}\n{meta['firmware']}")
    capture.start()
    try:
        for key, question in (("phone", "OpenSoar phone model and Android version (e.g. Pixel 4a)"), ("app", "OpenSoar version on that phone")):
            if not meta.get(key):
                meta[key] = session.input(f"? {question}")
        session.run(cards)
    except (KeyboardInterrupt, Skip):
        print("\nSession ended by the operator.")
    finally:
        session.radio.close()
        session.save()
        print("Closing the capture ...", flush=True)
        capture.close()
    print(f"\nEvaluate with:\n  python tools/aircraft_report.py \"{folder}\"")
    return 0


if __name__ == "__main__":
    sys.exit(main())
