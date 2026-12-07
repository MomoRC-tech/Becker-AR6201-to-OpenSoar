"""Show the bridge's recovery times after each power cut of an aircraft_session folder.

    python tools/power_cut_timing.py <session folder> [--json]

Reads log.jsonl, markers.jsonl and status.jsonl of a folder made by
aircraft_session.py (card T9). For every power-on marker it finds the next
bridge boot and prints one row with times in seconds after power-on (bridge
uptime): hotspot open, station joins (phone or PC), dialed app connections, short writes,
low memory, network self-check and error lines. A missing phone join or dial
is shown as "none within N s". The session folder is private: nothing is
written anywhere. Standard library only.
"""

import argparse
import json
from pathlib import Path
import re
import sys

START = "Start, firmware"
DIAL = re.compile(r"dialed app (\S+) connected")
RESET = re.compile(r"reset(?: reason)?[:=] *([^,;()]+)", re.I)


def read_jsonl(path: Path) -> list:
    rows = []
    if path.exists():
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            try:
                rows.append(json.loads(line))
            except ValueError:
                pass
    return rows


def boots(log: list) -> list:
    """Split the log into boots; lines re-read by the capture are dropped."""
    found, by_id, seen, current = [], {}, set(), None
    for row in log:
        message = str(row.get("m", ""))
        if message.startswith(START):
            boot_id = (row.get("b"), row.get("q"), row.get("c"))
            if boot_id not in by_id:
                by_id[boot_id] = {"start": row, "lines": [], "est": None}
                found.append(by_id[boot_id])
            current = by_id[boot_id]
        if current is None:
            continue
        key = (row.get("b"), row.get("q"), row.get("c"), row.get("ms"), message)
        if key in seen:
            continue
        seen.add(key)
        current["lines"].append(row)
    for boot in found:
        start = boot["start"]
        ms = start.get("ms") or 0
        boot["est"] = (start["c"] - ms) if start.get("c") else (start.get("t", 0) - ms)
        boot["lines"].sort(key=lambda r: r.get("ms") or 0)
    return found


def sec(row) -> float:
    return round((row.get("ms") or 0) / 1000, 1)


def analyse(folder: Path) -> list:
    log = read_jsonl(folder / "log.jsonl")
    markers = read_jsonl(folder / "markers.jsonl")
    status = [r for r in read_jsonl(folder / "status.jsonl") if isinstance(r.get("status"), dict)]
    found = boots(log)
    powers = sorted(m["t"] for m in markers if m.get("kind") == "power")
    ons = sorted(m["t"] for m in markers if m.get("kind") == "power_on")
    cuts = []
    for n, on in enumerate(ons, 1):
        boot = next((b for b in found if b["est"] >= on - 5000), None)
        later = [p for p in powers if p > on]
        end_t = later[0] if later else None
        cut = {"cut": n, "reset": None, "window_s": None}
        cuts.append(cut)
        if boot is None:
            cut["error"] = "no boot found after power-on"
            continue
        lines = boot["lines"]
        window = (end_t - on) / 1000 if end_t else (max((r.get("ms") or 0) for r in lines) / 1000)
        cut["window_s"] = round(window, 1)
        match = RESET.search(str(boot["start"].get("m", "")))
        cut["reset"] = match.group(1).strip() if match else str(boot["start"].get("m", ""))
        msgs = [(r, str(r.get("m", ""))) for r in lines if end_t is None or r.get("ms") is None or sec(r) <= window]
        hotspot = [sec(r) for r, m in msgs if m.startswith("Hotspot ") and " open at " in m]
        cut["hotspot_s"] = hotspot[0] if hotspot else None
        cut["joins_s"] = [sec(r) for r, m in msgs if "A phone joined the hotspot" in m]
        dials = {}
        for r, m in msgs:
            hit = DIAL.search(m)
            if hit and hit.group(1) not in dials:
                dials[hit.group(1)] = sec(r)
        cut["dials_s"] = dials
        short = [sec(r) for r, m in msgs if "short writes" in m]
        cut["short_writes_s"] = [short[0], short[-1]] if short else []
        cut["memory_low_s"] = [sec(r) for r, m in msgs if "Memory low" in m]
        cut["self_check_failed_s"] = [sec(r) for r, m in msgs if "Network self-check failed" in m]
        cut["self_check_passes_s"] = [sec(r) for r, m in msgs if "passes again" in m]
        cut["errors"] = [{"s": sec(r), "m": m} for r, m in msgs if r.get("l") == "E"]
        polls = [s for s in status if on <= s["t"] and (end_t is None or s["t"] < end_t)]
        station = next((s["t"] for s in polls if s["status"].get("wifi", {}).get("stations")), None)
        client = next((s["t"] for s in polls
                       if any(p.get("tcp_clients") for p in s["status"].get("ports", []))), None)
        cut["status_station_s"] = round((station - on) / 1000, 1) if station else None
        cut["status_tcp_client_s"] = round((client - on) / 1000, 1) if client else None
    return cuts


def fmt(values, empty, window) -> str:
    return ", ".join(f"{v:g}" for v in values) if values else f"none within {window:g} s"


def table(cuts: list) -> str:
    rows = ["| Cut | Reset | Hotspot open | Station joins (first two) | Dialed app | Short writes (first / last) | Other |",
            "| --- | --- | --- | --- | --- | --- | --- |"]
    notes = []
    for c in cuts:
        if "error" in c:
            rows.append(f"| {c['cut']} | - | - | - | - | - | {c['error']} |")
            continue
        w = c["window_s"]
        hotspot = f"{c['hotspot_s']:g} s" if c["hotspot_s"] is not None else "not seen"
        joins = fmt(c["joins_s"][:2], "", w) + (" s" if c["joins_s"] else "")
        dial = ", ".join(f"{ip} {t:g} s" for ip, t in c["dials_s"].items()) or f"none within {w:g} s"
        short = " / ".join(f"{v:g}" for v in c["short_writes_s"]) + " s" if c["short_writes_s"] else "none"
        other = []
        if c["memory_low_s"]:
            other.append(f"memory low x{len(c['memory_low_s'])}")
        if c["self_check_failed_s"]:
            other.append(f"self-check failed {c['self_check_failed_s'][0]:g} s")
        if c["self_check_passes_s"]:
            other.append(f"passes again {c['self_check_passes_s'][0]:g} s")
        if c["errors"]:
            other.append(f"E lines x{len(c['errors'])}")
        rows.append(f"| {c['cut']} | {c['reset']} | {hotspot} | {joins} | {dial} | {short} | {'; '.join(other) or '-'} |")
        notes.append(f"- Cut {c['cut']}: window {w:g} s"
                     + (f"; all joins at {', '.join(f'{v:g}' for v in c['joins_s'])} s" if len(c["joins_s"]) > 2 else "")
                     + (f"; status poll saw a station at {c['status_station_s']:g} s" if c["status_station_s"] is not None else "")
                     + (f"; first TCP client at {c['status_tcp_client_s']:g} s" if c["status_tcp_client_s"] is not None else "")
                     + "".join(f"; E at {e['s']:g} s: {e['m']}" for e in c["errors"]))
    return "\n".join(rows) + "\n\nTimes: seconds after power-on (bridge uptime).\n\n" + "\n".join(notes)


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("folder", type=Path, help="session folder made by aircraft_session.py")
    parser.add_argument("--json", action="store_true", help="print JSON instead of a table")
    args = parser.parse_args(argv)
    if not (args.folder / "log.jsonl").exists():
        parser.error(f"no log.jsonl in {args.folder}")
    cuts = analyse(args.folder)
    if not cuts:
        print("No power_on markers found (card T9 not run).", file=sys.stderr)
        return 1
    print(json.dumps(cuts, indent=2) if args.json else table(cuts))
    return 0


if __name__ == "__main__":
    sys.exit(main())
