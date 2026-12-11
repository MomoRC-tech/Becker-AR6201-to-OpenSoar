"""Run the ground test from a browser page on the same phone or PC.

    python tools/field_test.py web      (or "w" in the menu)

The session tool is unchanged: this module is a second console for it. The
server listens on 127.0.0.1 only, so nothing else on the bridge Wi-Fi can
reach it, and the address carries a secret. Standard library only.
"""

import contextlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import io
import itertools
import json
from pathlib import Path
import queue
import re
import secrets
import shutil
import subprocess
import tempfile
import threading
import time
from urllib.parse import parse_qs, urlparse
import webbrowser

import aircraft_report as report
import aircraft_session as session
import field_test

PORT = 8765
KEY_FILE = Path.home() / ".paterzell-web-key"
NUMBERS = itertools.count(int(time.time() * 1000))  # never the same prompt number twice: old tabs stay harmless
HINTS = re.compile(r"\[Enter\]( to run it)?|\[y/n[^\]]*\]|▶|^\s*\? ", re.M)
TERMINAL_WORDS = (  # what the terminal asks to type has a button here
    (" Type them and press Enter (just Enter = none)", ""), (". Type send to go on, or skip", ""),
    (", n if the installation does not allow it", ""), ("press Enter", "tap Done"),
    ("then  (or skip)", "then tap Done"), ("Type more, or just Enter to go on", "Add more, or go on"))


def plain(text: str) -> str:
    text = HINTS.sub("", text)
    for old, new in TERMINAL_WORDS:
        text = text.replace(old, new)
    return text.strip()


# Shown under each instruction: what it means, on which device, what to check first.
CARD_HELP = {
    "T0": ("Write down what is installed. Nothing is switched or sent.",
           ["Camera ready (any phone) for type plates and menus",
            "Radio, Zander and FLARM can be powered to read their menus",
            "A value you cannot find: leave it empty"]),
    "T2": ("The 6a listens to the radio while you operate its knobs. Nothing is sent.",
           ["OpenSoar phone: Config > Devices > AR62xx > Disable",
            "Radio on",
            "Note the radio's ACTIVE and STANDBY, to set them back afterwards"]),
    "T3": ("The 6a sends new STANDBY frequencies to the radio. ACTIVE must not change. No transmitting.",
           ["Two unused standby frequencies were entered on the start page (else the card is skipped)",
            "OpenSoar phone: AR62xx still disabled",
            "Radio on, its panel in view"]),
    "T5": ("OpenSoar sets frequencies on the radio.",
           ["OpenSoar phone on the bridge Wi-Fi, OpenSoar 7.46.26.t20 running, mobile data off",
            "Write down the radio's ACTIVE frequency",
            "OpenSoar sends 0 MHz for the frequency you do not set: change STANDBY on the radio first, "
            "and look at the panel after every command"]),
    "T7": ("Does the bridge disturb the radio, compass or FLARM?",
           ["Radio on, squelch as normal; compass and FLARM visible",
            "You can switch the new bridge off and on",
            "Transmit only if Tom confirms the antenna is connected, on the agreed frequency and call"]),
    "T6": ("Records Zander and FLARM data for a while.",
           ["OpenSoar phone running and showing data",
            "Sky view for a GPS fix if possible (in the trailer there may be none: note that)",
            "Leave the wiring alone while it records"]),
    "T4": ("You turn the STANDBY knob while the 6a sends commands.",
           ["Keep this page visible: it vibrates when you must turn",
            "Same as T3: frequencies entered, AR62xx disabled"]),
    "T1": ("Bridge and radio started in different orders.", ["You can switch bridge and radio separately"]),
    "T9": ("Master switch off and on, three times.", ["OpenSoar showing data", "Nobody else needs the power"]),
}
KIND_HELP = {
    "done": "Do the step on the device named above, THEN tap Done.",
    "yesno": "Answer what you see now. Not checked or not sure: Cannot tell, and add a note why.",
    "yn": "Compare with the radio panel.",
    "text": "Read it off the device and type it here on the 6a. Empty is allowed.",
    "wait": "Nothing to tap: the 6a is recording. Add a note if you see anything unusual.",
    "findings": "Anything you noticed, or did differently from the instruction? Could something not be checked? "
                "For example: 'radio showed 0.000', 'no GPS fix', 'skipped squelch'. Optional.",
    "send": "This sends real commands to the radio. Check the card's points above first.",
    "log": "Stays on until you tap Finish. OpenSoar can use the radio meanwhile. Leave Termux running; "
           "copied to Download every 5 minutes and at the end. Add a note when something happens.",
    "transmit": "Only if Tom confirms the antenna is connected. Otherwise leave the transmission out; "
                "the rest of the card stays.",
    "order": "Tap Not possible if the installation cannot switch them in this order.",
}


def help_for(kind: str, card: str, text: str) -> dict:
    if kind == "start":
        card = text.split()[0] if text else card
    what, checks = CARD_HELP.get(card, ("", []))
    if kind == "start":
        return {"hint": what, "checks": checks}
    if not card and kind == "text":
        return {"hint": "About the OpenSoar phone (4a or Tom's), not this 6a. Empty is allowed.", "checks": []}
    return {"hint": KIND_HELP.get(kind, ""), "checks": checks if kind in ("done", "send") else []}


class WebConsole:
    """What the session tool sees: show() text, read() the next answer."""

    def __init__(self):
        self.lines, self.lock = queue.Queue(), threading.Lock()
        self.id, self.kind, self.text, self.until = 0, "starting", "Connecting to the bridge ...", 0.0
        self.log, self.alerts, self.alert, self.session, self.since = [], 0, "", None, 0.0

    def attach(self, run):
        self.session = run

    def prompting(self, kind: str, text: str, seconds: float = 0):
        with self.lock:
            kept = []  # a late tap must not answer the new question; notes and stop stay
            while not self.lines.empty():
                line = self.lines.get()
                if line is None or line == "skip" or line.startswith("m "):
                    kept.append(line)
            for line in kept:
                self.lines.put(line)
            self.id = next(NUMBERS)
            self.kind, self.text = kind, plain(text)
            self.until, self.since = time.time() + seconds if seconds else 0.0, time.time()
            if kind == "start":
                self.log = []

    def show(self, text: str):
        if text.startswith("\x1b"):  # the terminal clock; the page draws its own
            return
        with self.lock:
            if "\a" in text:
                self.alerts, self.alert = self.alerts + 1, text.replace("\a", "").strip(" \n▶")
            clean = plain(text.replace("\a", ""))
            if clean and clean != self.text and not clean.startswith(("⏳", "===", "Film this", "Findings for")):
                self.log = (self.log + [clean])[-8:]

    def read(self, timeout=None):
        try:
            line = self.lines.get(timeout=timeout)
        except queue.Empty:
            return None
        if line is None:
            raise KeyboardInterrupt
        return line

    def answer(self, number: int, line: str) -> bool:
        """One answer for each question: a double tap is ignored."""
        with self.lock:
            if number != self.id or self.kind in ("busy", "starting"):
                return False
            self.kind = "busy"
            while line.startswith("m "):  # typed answers are never the terminal's commands
                line = line[2:].lstrip()
            self.lines.put("clock." if line == "clock" else line)
            return True


def overview(folder, states: dict, current: str, practice: bool):
    """One entry for each card of the plan: where it stands, what is stored, what to worry about."""
    try:
        summary = json.loads((folder / "overview.json").read_text(encoding="utf-8"))
    except (OSError, ValueError, TypeError):
        summary = {"copied": False, "error": "", "cards": {}}
    cards, unstored = [], []
    plan = field_test.CORE.split(",") + field_test.EXTRA.split(",") + ["LOG"]
    for number, card in enumerate(plan, 1):
        optional = card in field_test.EXTRA.split(",")
        state, entry, warnings = states.get(card, "not run"), summary["cards"].get(card), []
        if state not in ("not run", "running"):
            if not entry or entry["state"] != state:
                warnings.append("Not stored in Download yet: tap Report at the end")
                unstored.append(card)
            else:
                if summary["error"]:
                    warnings.append(summary["error"])
                    unstored.append(card)
                missing = [n for n, k in (("Zander", "zander"), ("FLARM", "flarm")) if not entry[k]]
                if missing:
                    warnings.append(f"No {' and no '.join(missing)} data recorded")
                elif not entry["nmea"]:
                    warnings.append("Zander or FLARM data holds no NMEA sentences: check the baud rate")
                if card in ("T2", "T3", "T4", "T5") and not entry["radio"]:
                    warnings.append("No radio data recorded: note whether the radio was on and connected")
            if state != "finished":
                warnings.append("Not finished: use Continue to run it again")
        mark = "none"  # the log check: not started, good, or something missing
        if state not in ("not run", "running"):
            good = (entry and entry["state"] == state and not summary["error"] and entry["zander"] and entry["flarm"]
                    and entry["nmea"] and (entry["radio"] or card not in ("T2", "T3", "T4", "T5")))
            mark = "ok" if good else "bad"
        where = ""
        if entry and state != "running":
            where = "in Download" if summary["copied"] else "practice, not kept" if practice else "in session folder"
        cards.append({"n": number, "card": card, "title": report.CARD_TITLES[card], "optional": optional,
                      "state": state, "now": card == current, "warnings": warnings, "mark": mark,
                      "result": entry["result"] if entry and state != "running" else "",
                      "data": f"{entry['time']}: {entry['data']}, {where}" if entry and state != "running" else ""})
    return cards, unstored


class App:
    def __init__(self, host: str = field_test.HOST):
        self.host = host
        self.console = self.thread = None
        self.practice, self.message, self.report = False, "", ""
        self.lock = threading.Lock()

    def running(self) -> bool:
        return self.thread is not None and self.thread.is_alive()

    def state(self) -> dict:
        folder = field_test.latest()
        out = {"running": self.running(), "practice": self.practice, "message": self.message,
               "report": self.report, "last": folder.name if folder else ""}
        states, folder_shown = {}, folder
        if self.running():
            c = self.console
            with c.lock:
                out.update(id=c.id, kind=c.kind, text=c.text, log=c.log, alerts=c.alerts, alert=c.alert,
                           left=max(0, round(c.until - time.time())) if c.until else 0,
                           elapsed=round(time.time() - c.since) if c.since else 0)
                out["help"] = help_for(c.kind, c.session.capture.card or "" if c.session else "", c.text)
            if c.session:
                out.update(health=c.session.health(), card=c.session.capture.card or "")
                states = dict(c.session.meta.get("cards", {}))
                folder_shown = c.session.capture.folder
                if states.get(out["card"]) == "interrupted" and out["kind"] != "findings":
                    states[out["card"]] = "running"
        elif folder:
            states = json.loads((folder / "session.json").read_text(encoding="utf-8")).get("cards", {})
        core = field_test.CORE.split(",")
        out["cards"], out["unstored"] = overview(folder_shown, states, out.get("card", ""), self.practice)
        out["open"] = ",".join(c for c in core if states.get(c) != "finished")
        return out

    def start(self, what: str, freqs: str = "", cards: str = ""):
        with self.lock:
            if self.running():
                return
            self.message = self.report = ""
            folder = field_test.latest()
            freqs = freqs.replace(" ", "")
            try:
                session.parse_freqs(freqs)
            except ValueError as error:
                self.message = f"Frequencies: {error}"
                return
            target = ["--resume", str(folder)] if folder else ["--out", str(field_test.SESSIONS)]
            if what == "core":
                args = ["--out", str(field_test.SESSIONS), "--cards", field_test.CORE, *field_test.image_argument()]
            elif what in ("continue", "card", "extra", "log"):
                if what == "continue":
                    cards = cards.replace(" ", "") or self.state()["open"]
                elif what == "extra":
                    cards = field_test.EXTRA
                elif what == "log":
                    cards = "LOG"
                if not cards or any(c not in report.CARD_TITLES for c in cards.split(",")):
                    self.message = "All core cards are finished." if what == "continue" else "Unknown card."
                    return
                args = [*target, "--cards", cards] + (["--cut-wait", "180"] if "T9" in cards else [])
            elif what == "practice":
                args, freqs = [], ""
            else:
                return
            if freqs:
                args += ["--freqs", freqs]
            self.practice = what == "practice"
            self.console = WebConsole()
            self.thread = threading.Thread(target=self._run, args=(self.console, args), daemon=True)
            self.thread.start()

    def _run(self, console: WebConsole, args: list):
        try:
            field_test.adjust_cards()
            if self.practice:
                self._practise(console)
            elif session.main([self.host, *args], console=console):
                self.message = "The bridge does not answer. Is this phone on the bridge Wi-Fi, mobile data off?"
            else:
                self.message = "Run ended. Findings and data are saved."
        except SystemExit:
            self.message = "The program refused to start: see the Termux screen."
        except Exception as error:  # show it on the page: nobody is looking at Termux
            self.message = f"Program error: {type(error).__name__}: {error}"
        finally:
            folder = console.session.capture.folder if console.session else None
            if folder and folder.parent == field_test.SESSIONS:
                field_test.store(folder)  # a stopped card is stored too

    def _practise(self, console: WebConsole):
        from test_aircraft_session import FakeBridge

        bridge, streams, defaults = FakeBridge(), dict(report.STREAMS), session.Capture.__init__.__defaults__
        try:
            report.STREAMS.update(bridge.ports)
            session.Capture.__init__.__defaults__ = (bridge.http.server_address[1],)
            with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
                session.main(["127.0.0.1", "--out", folder, "--cards", field_test.CORE,
                              "--freqs", "123.500,124.000", "--time-scale", "0.1"], console=console)
            self.message = "Practice finished. Nothing was sent to a real device."
        finally:
            report.STREAMS.update(streams)
            session.Capture.__init__.__defaults__ = defaults
            bridge.close()
            self.practice = False

    def check(self):
        with self.lock:  # redirect_stdout is process-wide: no run may start meanwhile
            if self.running():
                return
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                field_test.check_bridge()
            self.message, self.report = out.getvalue(), ""

    def write_report(self):
        with self.lock:
            self._write_report()

    def _write_report(self):
        folder = field_test.latest()
        if self.running() or not folder:
            self.message = "No session to report yet."
            return
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            written = field_test.make_report(folder)
        self.message = out.getvalue()
        self.report = written.read_text(encoding="utf-8") if written.is_file() else "The report was not written."

    def post(self, path: str, body: dict):
        if path == "/api/start":
            self.start(str(body.get("what")), str(body.get("freqs", "")), str(body.get("cards", "")))
        elif path == "/api/check":
            self.check()
        elif path == "/api/report":
            self.write_report()
        elif self.running():
            line = " ".join(str(body.get("line", "")).split())
            if path == "/api/answer":
                self.console.answer(int(body.get("id", -1)), line)
            elif path == "/api/note" and line:
                self.console.lines.put(f"m {line}")
            elif path == "/api/stop":
                self.console.lines.put(None)

    def close(self):
        if self.running():
            self.console.lines.put(None)
            self.thread.join(15)


def server(app: App, key: str, port: int = PORT) -> ThreadingHTTPServer:
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def reply(self, code: int, content: str, kind: str = "application/json"):
            data = content.encode("utf-8")
            self.send_response(code)
            self.send_header("Content-Type", kind + "; charset=utf-8")
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(data)

        def allowed(self, given: str) -> bool:
            host = self.headers.get("Host", "").rsplit(":", 1)[0]
            return host in ("127.0.0.1", "localhost") and secrets.compare_digest(given.encode(), key.encode())

        def do_GET(self):
            url = urlparse(self.path)
            if url.path == "/" and self.allowed(parse_qs(url.query).get("k", [""])[0]):
                self.reply(200, PAGE, "text/html")
            elif url.path == "/api/state" and self.allowed(self.headers.get("X-Key", "")):
                self.reply(200, json.dumps(app.state()))
            else:
                self.reply(403, "Open the address that Termux shows.", "text/plain")

        def do_POST(self):
            if not self.allowed(self.headers.get("X-Key", "")):
                return self.reply(403, "{}")
            try:
                length = min(int(self.headers.get("Content-Length", 0)), 4096)
                body = json.loads(self.rfile.read(length) or b"{}")
                app.post(urlparse(self.path).path, body)
            except (ValueError, AttributeError):
                return self.reply(400, "{}")
            self.reply(200, "{}")

    return ThreadingHTTPServer(("127.0.0.1", port), Handler)


def web_key() -> str:
    """The same address every time, so an open or bookmarked page keeps working."""
    if KEY_FILE.is_file() and (key := KEY_FILE.read_text().strip()):
        return key
    key = secrets.token_urlsafe(9)
    KEY_FILE.write_text(key)
    return key


def serve():
    app, key = App(), web_key()
    try:
        httpd = server(app, key)
    except OSError as error:
        print(f"Port {PORT} is busy ({error}). Is the browser page already running in another Termux session?")
        return
    address = f"http://127.0.0.1:{PORT}/?k={key}"
    if shutil.which("termux-wake-lock"):
        subprocess.run(["termux-wake-lock"])
    print(f"Browser page running. Open:\n  {address}\nLeave Termux running. Stop it with CTRL then c.")
    if shutil.which("termux-open-url"):
        subprocess.run(["termux-open-url", address])
    else:
        webbrowser.open(address)
    try:
        httpd.serve_forever()
    finally:
        app.close()
        httpd.server_close()


PAGE = """<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Paterzell ground test</title><style>
body{font:17px/1.35 system-ui,sans-serif;margin:0;padding:10px;max-width:640px;margin:auto;background:#fff;color:#111}
header{font-size:13px;color:#555;border-bottom:1px solid #ccc;padding-bottom:6px;margin-bottom:8px}
h1{font-size:19px;margin:10px 0 6px;white-space:pre-line}
.help{font-size:14px;color:#333;margin:0 0 8px}.help ul{margin:4px 0;padding-left:18px}.help li{margin-bottom:3px}
button{font:inherit;font-weight:600;width:100%;min-height:56px;margin:6px 0;border:0;border-radius:10px;background:#155961;color:#fff}
button.second{background:#e4e9ea;color:#111;min-height:46px}button.small{min-height:34px;font-size:13px;margin:6px 0 0}
.mark{font-size:13px;font-weight:700;color:#666;white-space:nowrap}.mark.ok{color:#14803c}.mark.bad{color:#b3261e}button.stop{background:#8b1e1e}button:disabled{opacity:.45}
input{font:inherit;width:100%;box-sizing:border-box;padding:12px;margin:6px 0;border:1px solid #999;border-radius:8px}
pre{white-space:pre-wrap;overflow-wrap:anywhere;font-size:13px;background:#f3f4f4;padding:8px;border-radius:8px}
.row{display:flex;gap:8px}.warn{background:#ffe08a;padding:8px;border-radius:8px;font-weight:700}
#left{font-size:44px;font-weight:700;text-align:center}
h2{font-size:15px;margin:18px 0 4px}.c{border:1px solid #ccc;border-radius:8px;padding:6px 8px;margin:5px 0;font-size:14px}
.c.now{border:3px solid #155961}.c.opt{border-style:dashed}.top{display:flex;gap:6px;align-items:center}.top b{flex:1}
.n{display:inline-block;width:20px;height:20px;border-radius:10px;background:#155961;color:#fff;text-align:center;font-size:12px;line-height:20px}
.badge{font-size:12px;font-weight:700;border-radius:6px;padding:2px 6px;background:#e4e9ea}
.finished,.PASS{background:#c9ead0}.running{background:#cfe3ff}.interrupted,.stopped,.CHECK{background:#ffe08a}.FAIL{background:#f4b4b4}
.d{font-size:12px;color:#555;margin-top:3px}.w{font-size:13px;color:#8b1e1e;font-weight:700;margin-top:3px}
.bad{background:#f4b4b4;padding:8px;border-radius:8px;font-weight:700;margin-bottom:6px}
</style></head><body>
<header id="head">Connecting ...</header>
<div id="alert"></div><div id="main"></div><div id="log"></div><div id="cards"></div>
<script>
const key = new URLSearchParams(location.search).get("k") || "";
const $ = id => document.getElementById(id);
const esc = s => String(s).replace(/[&<>"]/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]));
let cardsShown = "";
let state = {}, shown = "", alerts = 0, freqs = localStorage.getItem("freqs") || "";
async function post(path, body) {
  try { await fetch(path, {method:"POST", headers:{"X-Key":key}, body:JSON.stringify(body || {})}); } catch (e) {}
  poll(true);
}
function button(label, action, cls) {
  const b = document.createElement("button");
  b.textContent = label; b.className = cls || ""; b.onclick = action; $("main").append(b); return b;
}
function field(placeholder, value) {
  const i = document.createElement("input");
  i.placeholder = placeholder; i.value = value || ""; $("main").append(i); return i;
}
function html(text) { $("main").insertAdjacentHTML("beforeend", text); }
function running(s) {
  const id = s.id;  // the prompt these buttons were drawn for
  const send = line => { $("main").querySelectorAll("button").forEach(b => b.disabled = true);
                         post("/api/answer", {id, line}); };
  const answer = line => () => send(line);
  const k = s.kind, h = s.help || {hint: "", checks: []};
  html(`<h1>${esc(k === "start" ? "Card " + s.text : s.text)}</h1>`);
  html('<div class="help">' + esc(h.hint) + (h.checks.length ?
    "<div><b>Check first:</b><ul>" + h.checks.map(c => `<li>${esc(c)}</li>`).join("") + "</ul></div>" : "") + "</div>");
  if (k === "wait" || k === "log") html('<div id="left"></div>');
  if (k === "log") button("Finish logging", answer(""));
  if (k === "start") button("Start this card", answer(""));
  if (k === "done") button("Done", answer(""));
  if (k === "yesno" || k === "yn") {
    button("Yes", answer("y")); button("No", answer("n"));
    if (k === "yesno") button("Cannot tell", answer("?"), "second");
  }
  if (k === "order") { button("Run this order", answer("")); button("Not possible here", answer("n"), "second"); }
  if (k === "send") button("Send commands to the radio", () => { if (confirm("Send frequency commands to the radio now?")) send("send"); });
  if (k === "transmit") { button("Done, I transmitted", answer("")); button("Do not transmit (leave it out)", answer("n"), "second"); }
  if (k === "text") {
    const i = field("Type your answer (may stay empty)");
    button("OK", () => send(i.value));
  }
  if (k === "findings") {
    const i = field("Anything you noticed? (optional)");
    button("Save finding", () => { if (i.value.trim()) send(i.value); });
    button("No more findings, go on", answer(""), "second");
  }
  if (k !== "findings" && k !== "starting") {
    const n = field("Note about something you see");
    button("Save note", () => { if (n.value.trim()) { post("/api/note", {line: n.value}); n.value = ""; } }, "second");
    if ((s.card && k !== "log") || k === "start") button("Skip this card", () => { if (confirm("Skip the rest of this card?")) send("skip"); }, "second");
  }
  button("Stop the run", () => { if (confirm("Stop the run? Saved data stays.")) post("/api/stop"); }, "stop");
}
function home(s) {
  if (s.message) html(`<pre>${esc(s.message)}</pre>`);
  html(`<div class="help"><b>Before you start, check:</b><ul>
    <li>This 6a: joined to the bridge Wi-Fi (stay connected), mobile data OFF</li>
    <li>This 6a: on a power bank or well charged, screen timeout 30 min, Termux left running</li>
    <li>OpenSoar runs on the other phone (4a or Tom's), never on this 6a</li>
    <li>Old bridge unplugged, new bridge powered</li>
    <li>Asked Tom: antenna connected? Two unused standby frequencies?</li></ul></div>`);
  button("Check the bridge connection", () => post("/api/check"));
  const f = field("Two unused standby frequencies, e.g. 123.500,124.000", freqs);
  f.oninput = () => { freqs = f.value; localStorage.setItem("freqs", freqs); };
  const go = (what, ask) => () => { if (!ask || confirm(ask)) post("/api/start", {what, freqs}); };
  button("Start the test (core cards)", go("core", s.last ? "Start a NEW session? To go on with the last one use Continue." : ""));
  if (s.last) {
    button(s.open ? "Continue: " + s.open : "Continue (all core cards finished)", go("continue"));
    button("Optional cards (knob, startup order, power cuts)", go("extra"), "second");
    button("Report and copy to Download", () => post("/api/report"), "second");
  }
  button("Just log (record until you finish)", go("log"), "second");
  button("Practise without a bridge", go("practice"), "second");
  if (s.report) html(`<pre>${esc(s.report)}</pre>`);
}
function draw(s) {
  state = s;
  $("head").textContent = (s.practice ? "PRACTICE - no real device. " : "") +
    (s.running ? `${s.card || ""} ${s.health || ""}` : "Ready" + (s.last ? `, last session ${s.last}` : ""));
  const view = s.running ? `run ${s.id} ${s.kind === "busy"}` : `home ${s.message} ${s.last} ${s.open} ${s.report.length}`;
  if (view !== shown) {  // redraw only on a new step, so typing is not lost
    if (!(s.running && s.kind === "busy")) {
      $("main").innerHTML = "";
      s.running ? running(s) : home(s);
      const buttons = $("main").querySelectorAll("button");  // no accidental double tap
      buttons.forEach(b => b.disabled = true);
      setTimeout(() => buttons.forEach(b => b.disabled = false), 500);
      window.scrollTo(0, 0);
    }
    shown = view;
  }
  if ($("left")) $("left").textContent = s.kind === "log" ?
    `${Math.floor(s.elapsed / 60)} min ${s.elapsed % 60} s` : s.left + " s";
  $("log").innerHTML = s.running && s.log.length ?
    s.log.map(l => `<pre class="${l.includes("!") ? "warn" : ""}">${esc(l)}</pre>`).join("") : "";
  if (s.running && s.alerts > alerts) {
    $("alert").innerHTML = `<div class="warn">${esc(s.alert)}</div>`;
    if (navigator.vibrate) navigator.vibrate([400, 150, 400]);
    setTimeout(() => $("alert").innerHTML = "", 6000);
  }
  alerts = s.alerts || 0;
  const row = c => `<div class="c ${c.now ? "now" : ""} ${c.optional ? "opt" : ""}">
    <div class="top"><span class="n">${c.n}</span><b>${c.card === "LOG" ? "" : c.card} ${esc(c.title)}</b>
    <span class="mark ${c.mark}">${{ok: "&#10004;", bad: "&#10008;", none: "--"}[c.mark]} log</span>
    <span class="badge ${c.state.split(" ")[0]}">${c.state}</span>${c.result ? `<span class="badge ${c.result}">${c.result}</span>` : ""}</div>
    ${c.data ? `<div class="d">${esc(c.data)}</div>` : ""}${c.warnings.map(w => `<div class="w">&#9888; ${esc(w)}</div>`).join("")}
    ${s.running ? "" : `<button class="second small" data-card="${c.card}">${c.state === "not run" ? "Run only this" : "Repeat"}</button>`}</div>`;
  const core = s.cards.filter(c => !c.optional && c.card !== "LOG");
  const done = core.filter(c => c.state === "finished").length;
  const table = (s.unstored.length ? `<div class="bad">&#9888; NOT STORED in Download: ${s.unstored.join(", ")}</div>` : "") +
    `<h2>Test sequence: ${done} of ${core.length} core cards finished</h2>` +
    core.map(row).join("") + "<h2>Optional, if time is left</h2>" +
    s.cards.filter(c => c.optional).map(row).join("") + "<h2>Free logging</h2>" +
    s.cards.filter(c => c.card === "LOG").map(row).join("") +
    '<div class="d">&#10004; log: recorded and stored. &#10008; log: something is missing. -- not started.<br>' +
    'PASS: every rule met. CHECK: needs a look afterwards. FAIL: a rule broken.</div>';
  if (table !== cardsShown) { $("cards").innerHTML = cardsShown = table; }  // keep buttons tappable
}
let busy = false, asked = 0, drawn = 0;
async function poll(now) {
  if (busy && !now) return;
  busy = true;
  const number = ++asked;
  try {
    const r = await fetch("/api/state", {headers:{"X-Key":key}, cache:"no-store"});
    if (!r.ok) throw 0;
    const fresh = await r.json();
    if (number > drawn) { drawn = number; draw(fresh); }  // an older reply never covers a newer one
  } catch (e) { $("head").textContent = "PROGRAM NOT ANSWERING - open Termux, type t, then w"; }
  busy = false;
}
$("cards").onclick = e => {
  const card = e.target.dataset && e.target.dataset.card;
  if (!card) return;
  const row = state.cards.find(c => c.card === card);
  if (confirm(row.state === "not run" ? `Run ${card} now?` : `Repeat ${card}? The earlier attempt stays stored.`))
    post("/api/start", card === "LOG" ? {what: "log", freqs} : {what: "card", cards: card, freqs});
  window.scrollTo(0, 0);
};
setInterval(poll, 500); poll();
</script></body></html>
"""
