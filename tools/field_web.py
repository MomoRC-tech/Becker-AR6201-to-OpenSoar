"""Run the ground test from a browser page on the same phone or PC.

    python tools/field_test.py web      (or "w" in the menu)

The session tool is unchanged: this module is a second console for it. The
server listens on 127.0.0.1 only, so nothing else on the bridge Wi-Fi can
reach it, and the address carries a secret. Standard library only.
"""

import contextlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import io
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


class WebConsole:
    """What the session tool sees: show() text, read() the next answer."""

    def __init__(self):
        self.lines, self.lock = queue.Queue(), threading.Lock()
        self.id, self.kind, self.text, self.until = 0, "starting", "Connecting to the bridge ...", 0.0
        self.log, self.alerts, self.alert, self.session = [], 0, "", None

    def attach(self, run):
        self.session = run

    def prompting(self, kind: str, text: str, seconds: float = 0):
        with self.lock:
            kept = []  # a late tap must not answer the new question; notes and stop stay
            while not self.lines.empty():
                line = self.lines.get()
                if line is None or line.startswith("m "):
                    kept.append(line)
            for line in kept:
                self.lines.put(line)
            self.id += 1
            self.kind, self.text = kind, plain(text)
            self.until = time.time() + seconds if seconds else 0.0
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
            line = line.removeprefix("m ")  # typed answers are never the terminal's commands
            self.lines.put("clock." if line == "clock" else line)
            return True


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
        states = {}
        if self.running():
            c = self.console
            with c.lock:
                out.update(id=c.id, kind=c.kind, text=c.text, log=c.log, alerts=c.alerts, alert=c.alert,
                           left=max(0, round(c.until - time.time())) if c.until else 0)
            if c.session:
                out.update(health=c.session.health(), card=c.session.capture.card or "")
                states = dict(c.session.meta.get("cards", {}))
                if states.get(out["card"]) == "interrupted" and out["kind"] != "findings":
                    states[out["card"]] = "running"
        elif folder:
            states = json.loads((folder / "session.json").read_text(encoding="utf-8")).get("cards", {})
        core = field_test.CORE.split(",")
        out["cards"] = [{"card": c, "title": report.CARD_TITLES[c], "state": states.get(c, "not run")}
                        for c in dict.fromkeys(core + list(states))]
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
            if what in ("continue", "extra") and not folder:
                self.message = "No session yet: start the test first."
                return
            if what == "core":
                args = ["--out", str(field_test.SESSIONS), "--cards", field_test.CORE, *field_test.image_argument()]
            elif what == "continue":
                cards = cards.replace(" ", "") or self.state()["open"]
                if not cards:
                    self.message = "All core cards are finished."
                    return
                args = ["--resume", str(folder), "--cards", cards]
            elif what == "extra":
                args = ["--resume", str(folder), "--cards", field_test.EXTRA, "--cut-wait", "180"]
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
        if self.running():
            return
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            field_test.check_bridge()
        self.message, self.report = out.getvalue(), ""

    def write_report(self):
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
h1{font-size:23px;margin:10px 0;white-space:pre-line}
button{font:inherit;font-weight:600;width:100%;min-height:56px;margin:6px 0;border:0;border-radius:10px;background:#155961;color:#fff}
button.second{background:#e4e9ea;color:#111;min-height:46px}button.stop{background:#8b1e1e}button:disabled{opacity:.45}
input{font:inherit;width:100%;box-sizing:border-box;padding:12px;margin:6px 0;border:1px solid #999;border-radius:8px}
pre{white-space:pre-wrap;overflow-wrap:anywhere;font-size:13px;background:#f3f4f4;padding:8px;border-radius:8px}
.row{display:flex;gap:8px}.warn{background:#ffe08a;padding:8px;border-radius:8px;font-weight:700}
#clock{font:700 14vw/1.2 monospace;text-align:center;margin:24px 0}#left{font-size:44px;font-weight:700;text-align:center}
table{width:100%;font-size:14px;border-collapse:collapse}td{border-bottom:1px solid #ddd;padding:4px}
</style></head><body>
<header id="head">Connecting ...</header>
<div id="alert"></div><div id="main"></div><div id="log"></div><div id="cards"></div>
<script>
const key = new URLSearchParams(location.search).get("k") || "";
const $ = id => document.getElementById(id);
const esc = s => String(s).replace(/[&<>"]/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]));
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
const answer = line => () => post("/api/answer", {id: state.id, line});
function running(s) {
  html(`<h1>${esc(s.text)}</h1>`);
  const k = s.kind;
  if (k === "wait") html('<div id="left"></div>');
  if (k === "clock") { html('<div id="clock"></div>'); button("Filmed", answer("")); }
  if (k === "start") button("Start this card", answer(""));
  if (k === "done") button("Done", answer(""));
  if (k === "yesno" || k === "yn") {
    button("Yes", answer("y")); button("No", answer("n"));
    if (k === "yesno") button("Cannot tell", answer("?"), "second");
  }
  if (k === "order") { button("Run this order", answer("")); button("Not possible here", answer("n"), "second"); }
  if (k === "send") button("Send commands to the radio", () => { if (confirm("Send frequency commands to the radio now?")) answer("send")(); });
  if (k === "text") {
    const i = field("Type your answer (may stay empty)");
    button("OK", () => answer(i.value)());
  }
  if (k === "findings") {
    const i = field("Anything you noticed? (optional)");
    button("Save finding", () => { if (i.value.trim()) answer(i.value)(); });
    button("No more findings, go on", answer(""), "second");
  }
  if (k !== "clock" && k !== "findings" && k !== "starting") {
    const n = field("Note about something you see");
    button("Save note", () => { if (n.value.trim()) { post("/api/note", {line: n.value}); n.value = ""; } }, "second");
    if (s.card || k === "start") button("Skip this card", () => { if (confirm("Skip the rest of this card?")) answer("skip")(); }, "second");
  }
  button("Stop the run", () => { if (confirm("Stop the run? Saved data stays.")) post("/api/stop"); }, "stop");
}
function home(s) {
  if (s.message) html(`<pre>${esc(s.message)}</pre>`);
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
  if ($("left")) $("left").textContent = s.left + " s";
  $("log").innerHTML = s.running && s.log.length ?
    s.log.map(l => `<pre class="${l.includes("!") ? "warn" : ""}">${esc(l)}</pre>`).join("") : "";
  if (s.running && s.alerts > alerts) {
    $("alert").innerHTML = `<div class="warn">${esc(s.alert)}</div>`;
    if (navigator.vibrate) navigator.vibrate([400, 150, 400]);
    setTimeout(() => $("alert").innerHTML = "", 6000);
  }
  alerts = s.alerts || 0;
  $("cards").innerHTML = "<table>" + s.cards.map(c =>
    `<tr><td>${c.card}</td><td>${esc(c.title)}</td><td>${c.state}</td></tr>`).join("") + "</table>";
}
let busy = false;
async function poll(now) {
  if (busy && !now) return;
  busy = true;
  try {
    const r = await fetch("/api/state", {headers:{"X-Key":key}, cache:"no-store"});
    if (!r.ok) throw 0;
    draw(await r.json());
  } catch (e) { $("head").textContent = "PROGRAM NOT ANSWERING - open Termux, type t, then w"; }
  busy = false;
}
function tick() {
  if ($("clock")) {
    const d = new Date(), p = n => String(n).padStart(2, "0");
    $("clock").textContent = `${p(d.getHours())}:${p(d.getMinutes())}:${p(d.getSeconds())}.${Math.floor(d.getMilliseconds()/100)}`;
  }
  requestAnimationFrame(tick);
}
setInterval(poll, 500); poll(); tick();
</script></body></html>
"""
