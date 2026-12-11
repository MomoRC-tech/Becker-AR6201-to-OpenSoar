"""Guided menu for the aircraft ground test: no commands to type.

    python tools/field_test.py          (or double-click tools/field-test.cmd)

Also meant for an Android phone in Termux (python field_test.py), with a
short clock on narrow screens and the report copied to the Download folder.

Practise without a bridge, check the bridge connection, run the one-hour core
cards or the optional cards, and write the report. Sessions go to
<home>/paterzell-sessions. Standard library only.
"""

import json
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import time
import urllib.request

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))

import aircraft_report as report  # noqa: E402
import aircraft_session as session  # noqa: E402

HOST = "10.10.10.10"
SESSIONS = Path.home() / "paterzell-sessions"
CORE = "T0,T2,T3,T5,T7,T6"
EXTRA = "T4,T1,T9"
SCALES = {"t2": 0.4, "t6": 0.33}  # one-hour plan: 2 min radio idle, 10 min navigation
DOWNLOADS = Path.home() / "storage" / "downloads"  # Termux, after termux-setup-storage
TERMUX = bool(shutil.which("termux-wake-lock"))


def size(count: int) -> str:
    return f"{count / 1000:.1f} kB" if count >= 1000 else f"{count} B"


def publish(folder: Path):
    """Replace the copy in Download only by a complete new one."""
    root = DOWNLOADS / "paterzell-sessions"
    target, new, old = root / folder.name, root / f"{folder.name}.new", root / f"{folder.name}.old"
    shutil.rmtree(new, ignore_errors=True)
    sizes = {f.name: f.stat().st_size for f in folder.iterdir() if f.is_file() and f.suffix != ".tmp"}
    shutil.copytree(folder, new, ignore=shutil.ignore_patterns("*.tmp"))
    short = [n for n, s in sizes.items() if not (new / n).is_file() or (new / n).stat().st_size < s]
    if short or "session.json" not in sizes or "markers.jsonl" not in sizes:
        raise OSError(f"incomplete copy: {', '.join(short) or 'session files missing'}")
    shutil.rmtree(old, ignore_errors=True)
    if target.exists():
        os.replace(target, old)
    os.replace(new, target)
    shutil.rmtree(old, ignore_errors=True)


def write_overview(folder: Path, out: dict):
    temp = folder / "overview.tmp"
    temp.write_text(json.dumps(out), encoding="utf-8")
    os.replace(temp, folder / "overview.json")


def store(folder: Path, keep: bool = True) -> dict:
    """Write the report, copy the session to Download and note what is stored for each card.

    The raw data and answers are already on disk; keep is False for a practice run.
    """
    out = {"copied": False, "error": "", "cards": {}}
    try:
        text, verdicts = report.report(folder)
        (folder / "report.md").write_text(text, encoding="utf-8")
        data = report.load(folder)
        meta = data["session"]
        ends = [r["t"] for k in ("markers", "zander", "flarm", "radio") for r in data[k][-1:]]
        for card, state in meta.get("cards", {}).items():
            spans = report.windows(data["markers"], card, max(ends, default=0))
            if not spans:
                continue
            counts = {k: sum(len(r["hex"]) // 2 for r in report.within(data[k], spans) if "hex" in r)
                      for k in ("zander", "flarm", "radio")}
            answers = [a for a in meta.get("answers", []) if a["card"] == card]
            findings = sum(a["key"] == "findings" for a in answers)
            sentences = {k: re.search(rb"\$[A-Z0-9]{3,6},[^\r\n$]*\*[0-9A-Fa-f]{2}", b"".join(
                         bytes.fromhex(r["hex"]) for r in report.within(data[k], spans) if "hex" in r))
                         for k in ("zander", "flarm")}
            out["cards"][card] = {
                "radio": counts["radio"], "nmea": all(sentences.values()),
                "state": state, "result": verdicts.get(card, ""), "time": report.clock(spans[-1][1])[:5],
                "zander": counts["zander"], "flarm": counts["flarm"],
                "data": f"Zander {size(counts['zander'])}, FLARM {size(counts['flarm'])}, radio {size(counts['radio'])}, "
                        f"{len(answers) - findings} answers, {findings} findings"}
    except Exception as error:  # storing must never end the test
        out["error"] = f"no report: {type(error).__name__}: {error}"
    try:
        if keep and DOWNLOADS.is_dir():
            out["copied"] = True
            write_overview(folder, out)
            publish(folder)
        elif keep and TERMUX:
            out["error"] = "no copy in Download (in Termux run termux-setup-storage)"
        if not out["copied"]:
            write_overview(folder, out)
    except OSError as error:
        out["copied"], out["error"] = False, f"not copied to Download: {error}"
        try:
            write_overview(folder, out)
        except OSError:
            pass
    return out


def stored_line(summary: dict, card: str) -> str:
    entry = summary["cards"].get(card)
    if summary["error"] or not entry:
        return f"! {card} {summary['error'] or 'has no stored result'}"
    where = "copied to Download" if summary["copied"] else "saved in the session folder"
    return f"{card} stored ({where}): {entry['result']}, {entry['data']}"


ADJUSTED = []


def adjust_cards():
    """Shorter timers for the one-hour plan, the radio warning before T5, phone screens."""
    if ADJUSTED:  # the browser page runs several sessions in one process
        return
    ADJUSTED.append(True)
    if shutil.get_terminal_size().columns < 80:  # the large clock would wrap
        session.big_clock = lambda t: "\n    " + time.strftime("%H:%M:%S", time.localtime(t)) + f".{int(t * 10) % 10}"
    if shutil.which("termux-wake-lock"):  # Android: keep capturing with the screen off
        subprocess.run(["termux-wake-lock"])
    for name, factor in SCALES.items():
        def card(self, original=getattr(session.Session, name), factor=factor):
            before, self.scale = self.scale, self.scale * factor
            try:
                original(self)
            finally:
                self.scale = before
        setattr(session.Session, name, card)

    def t5(self, original=session.Session.t5):
        self.console.show(
            "\n!! The OpenSoar phone sends 0 MHz for the frequency you do not set.\n"
            "!! Write down the radio's ACTIVE frequency now. With that phone connected, first change\n"
            "!! STANDBY on the radio (again after a reconnect). Check the panel after every command.")
        original(self)
    session.Session.t5 = t5
    session.Session.clock = lambda self: None  # no video of this session, so no sync clock

    def findings(self, card, original=session.Session.findings):
        folder = self.capture.folder
        keep = folder.parent == SESSIONS  # not for a practice run
        self.console.show(stored_line(store(folder, keep), card))
        before = len(self.meta["answers"])
        try:
            original(self, card)
        finally:
            if len(self.meta["answers"]) != before:
                store(folder, keep)  # again, with the findings
    session.Session.findings = findings

    def checkpoint(self):
        folder = self.capture.folder
        if folder.parent == SESSIONS and DOWNLOADS.is_dir():
            try:
                publish(folder)
                self.console.show(f"copied to Download at {time.strftime('%H:%M')}")
            except OSError as error:
                self.console.show(f"! copy to Download failed: {error}")
    session.Session.checkpoint = checkpoint


def image_argument() -> list:
    for folder in (TOOLS.parent, TOOLS.parent.parent, TOOLS.parent / "build" / "bridge"):
        for found in sorted(folder.glob("bridge*.bin")):
            return ["--image", str(found)]
    return []


def run_practice():
    """The real session tool against a pretend bridge on this PC."""
    from test_aircraft_session import FakeBridge

    bridge = FakeBridge()
    report.STREAMS.update(bridge.ports)
    session.Capture.__init__.__defaults__ = (bridge.http.server_address[1],)
    adjust_cards()
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
        session.main(["127.0.0.1", "--out", folder, "--cards", CORE,
                      "--freqs", "123.500,124.000", "--time-scale", "0.1"])
    print("\nPractice finished. Nothing was sent to a real device.")


def run_cards(arguments: list):
    adjust_cards()
    resumed = Path(arguments[arguments.index("--resume") + 1]) if "--resume" in arguments else None
    before = latest()
    try:
        session.main([HOST, *arguments])
    finally:
        folder = resumed or (latest() if latest() != before else None)
        if folder:  # a stopped card is stored too
            store(folder)


def check_bridge():
    print(f"Python {sys.version.split()[0]}, sessions in {SESSIONS}")
    try:
        with urllib.request.urlopen(f"http://{HOST}/api/status", timeout=4) as reply:
            status = json.load(reply)
    except (OSError, ValueError) as error:
        print(f"FAIL  no answer from {HOST}: {error}\n      Is this device on the bridge Wi-Fi?")
        return
    print(f"OK    bridge answers: {status.get('firmware')}")
    for name, port in report.STREAMS.items():
        if name == "radio":  # the app owns this port; leave it alone
            continue
        count = 0
        try:
            with socket.create_connection((HOST, port), timeout=3) as sock:
                sock.settimeout(3)
                count = len(sock.recv(4096))
        except TimeoutError:
            pass
        except OSError as error:
            print(f"FAIL  {name}: {error}")
            continue
        print(f"{'OK  ' if count else 'none'}  {name}: {'data arriving' if count else 'connected, no data'}")
    print("No data from Zander or FLARM is normal while they are not connected.")


def latest():
    folders = sorted(p for p in SESSIONS.glob("*") if (p / "session.json").is_file())
    return folders[-1] if folders else None


def open_cards(folder: Path) -> str:
    """Print what the session did with each card; return the core cards not finished."""
    states = json.loads((folder / "session.json").read_text(encoding="utf-8")).get("cards", {})
    print(f"\nSession {folder.name} (pass or fail is in the report):")
    for card in dict.fromkeys(CORE.split(",") + list(states)):
        print(f"  {card}  {states.get(card, 'not run'):<14} {report.CARD_TITLES[card]}")
    return ",".join(c for c in CORE.split(",") if states.get(c) != "finished")


def make_report(folder: Path) -> Path:
    summary = store(folder)
    if summary["copied"]:
        print(f"Session copied to Download/paterzell-sessions/{folder.name}")
    if summary["error"]:
        print(f"WARNING: {summary['error']}")
    return folder / "report.md"


def show_report(folder: Path):
    written = make_report(folder)
    if not written.is_file():
        return
    if os.name == "nt":
        subprocess.run(["notepad", str(written)])
    else:
        print(written.read_text(encoding="utf-8"))


def child(*arguments: str):
    """Each run in its own process: the session tool keeps reading the keyboard."""
    subprocess.run([sys.executable, str(Path(__file__).resolve()), *arguments])


def frequencies() -> list:
    while True:
        text = input("Two unused standby frequencies agreed with Tom, e.g. 123.500,124.000\n"
                     "(empty = leave out the cards that send from the laptop): ").strip().replace(" ", "")
        if not text:
            return []
        try:
            session.parse_freqs(text)
            return ["--freqs", text]
        except ValueError as error:
            print(f"  {error}")


def menu():
    while True:
        last = latest()
        print("\n=== Paterzell ground test ===\n"
              "  1  Practise now, without a bridge (about 5 min)\n"
              "  2  Check the bridge connection\n"
              "  3  Run the test: core cards, about 40 min\n"
              "  4  Continue the last session\n"
              "  5  Optional cards (knob, startup order, power cuts)\n"
              "  6  Write and open the report\n"
              "  l  Just log: record until you press Enter\n"
              "  w  Browser page: run the test from Chrome instead\n"
              "  q  Quit")
        if last:
            print(f"  Last session: {last.name}")
        choice = input("Choice: ").strip().lower()
        if choice == "q":
            return
        if choice == "w":
            child("web")
        elif choice == "l":
            child("cards", *(["--resume", str(last)] if last else ["--out", str(SESSIONS)]), "--cards", "LOG")
        elif choice == "1":
            child("practice")
        elif choice == "2":
            check_bridge()
        elif choice == "3":
            print("In every card: Enter starts or confirms, skip leaves the card, m <text> notes something.")
            child("cards", "--out", str(SESSIONS), "--cards", CORE, *frequencies(), *image_argument())
        elif choice in ("4", "5", "6") and not last:
            print("No session yet: run 3 first.")
        elif choice == "4":
            todo = open_cards(last)
            hint = f"Enter = {todo}" if todo else "all core cards finished, Enter = back"
            cards = input(f"Cards to run ({hint}; b = back): ").strip() or todo
            if cards.lower() in ("", "b"):
                continue
            child("cards", "--resume", str(last), "--cards", cards, *frequencies())
        elif choice == "5":
            child("cards", "--resume", str(last), "--cards", EXTRA, "--cut-wait", "180", *frequencies())
        elif choice == "6":
            show_report(last)


def main(argv: list) -> int:
    try:
        if argv[:1] == ["practice"]:
            run_practice()
        elif argv[:1] == ["web"]:
            import field_web
            field_web.serve()
        elif argv[:1] == ["cards"]:
            run_cards(argv[1:])
        else:
            menu()
    except (KeyboardInterrupt, EOFError):
        print()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
