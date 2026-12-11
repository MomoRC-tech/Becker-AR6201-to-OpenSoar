"""Evaluate an aircraft ground test session (docs/project/aircraft-ground-test.md).

    python tools/aircraft_report.py <session folder>

Reads the folder written by aircraft_session.py and writes report.md into it:
per card the pass rules of section 4.1, Becker frames, NMEA, supply voltage,
restarts, receive errors, heap and Wi-Fi signal. Standard library only.

The report holds addresses and aircraft data: keep it with the captures.
"""

import argparse
import json
import re
import sys
import time
from pathlib import Path

FORMAT = 1
STREAMS = {"zander": 10110, "flarm": 2000, "radio": 4352, "supply": 4353}
STALL_MS = 3000  # a navigation stream this long without a read has stalled: the instruments send every second
CARD_TITLES = {
    "T0": "Identity", "T1": "Startup order", "T2": "Radio listen", "T3": "Tool commands",
    "T4": "Concurrent change", "T5": "OpenSoar radio", "T6": "Navigation",
    "T7": "Non-interference", "T8": "Wi-Fi path", "T9": "Power cut", "LOG": "Free logging",
}

# Becker AR62xx frames (docs/research/becker-driver.md, sections 1.1 and 1.2).
START, PROTOCOL = 0xA5, 0x14
ID_FREQUENCIES = 22
FRAME_NAMES = {1: "single channel (ID 1)", 2: "single channel (ID 2)", 3: "volume", 4: "squelch",
               12: "dual watch", 21: "voltage", 22: "active/standby", 64: "TX/RX status"}
STEPS = (0, 5, 10, 15, 25, 30, 35, 40, 50, 55, 60, 65, 75, 80, 85, 90)
REPLY_WINDOW_MS = 5000
UNSOLICITED_MS = 2000
HEAP_LINE = re.compile(r"Memory free (\d+) kB, lowest (\d+) kB")
RESET_LINE = re.compile(r"Start, firmware \S+, reset: (.+)")


def crc16(data: bytes) -> int:
    """Polynomial 0x8005, initial value 0, most significant bit first, no final XOR."""
    crc = 0
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x8005 if crc & 0x8000 else crc << 1) & 0xFFFF
    return crc


def channel_khz(channel: int) -> int:
    """Channel ID to the displayed label in kHz."""
    return (channel // 16 + 1180) * 100 + STEPS[channel % 16]


def channel_id(khz: int) -> int:
    channel = (khz // 100 - 1180) * 16 + STEPS.index(khz % 100) if khz % 100 in STEPS else -1
    if not 0 <= channel < 3040:
        raise ValueError(f"{khz / 1000:.3f} is not a channel label from 118.000 to 136.990")
    return channel


def label(channel: int) -> str:
    return f"{channel_khz(channel) / 1000:.3f}" if channel < 3040 else f"ID 0x{channel:04X}"


def pair_frame(active: int, standby: int) -> bytes:
    body = bytes([START, PROTOCOL, 5, ID_FREQUENCIES]) + active.to_bytes(2, "big") + standby.to_bytes(2, "big")
    return body + crc16(body).to_bytes(2, "big")


def decode(chunks):
    """Frames and unframed bytes in a list of (info, bytes) of one direction.

    The length byte and the CRC delimit a frame, so an A5 inside the payload does
    not start a new one. Returns (frames, junk); each carries the info of its
    first byte's chunk, and a frame the info of its last byte's chunk as "end".
    """
    data, infos = bytearray(), []
    for info, part in chunks:
        data += part
        infos += [info] * len(part)
    frames, junk, i, bad = [], [], 0, 0
    while i < len(data):
        size = data[i + 2] + 5 if i + 2 < len(data) else 0
        if (data[i] == START and size > 5 and data[i + 1] == PROTOCOL and i + size <= len(data)
                and crc16(data[i:i + size - 2]) == int.from_bytes(data[i + size - 2:i + size], "big")):
            raw = bytes(data[i:i + size])
            if bad < i:
                junk.append(dict(infos[bad], raw=bytes(data[bad:i])))
            frame = dict(infos[i], raw=raw, id=raw[3] & 0x7F, body=raw[4:-2], end=infos[i + size - 1])
            if frame["id"] == ID_FREQUENCIES and len(frame["body"]) == 4:
                frame["active"] = int.from_bytes(raw[4:6], "big")
                frame["standby"] = int.from_bytes(raw[6:8], "big")
            frames.append(frame)
            i += size
            bad = i
        else:
            i += 1
    if bad < len(data):
        junk.append(dict(infos[bad], raw=bytes(data[bad:])))
    return frames, junk


def radio_frames(records):
    """Decode radio.jsonl; {"from": (frames, junk), "to": (frames, junk)}.

    A bridge restart or a monitor overrun ends a run of bytes: nothing is joined
    across it.
    """
    runs, run, last = [], [], None
    for r in records:
        if "hex" not in r or (last is not None and r["bridge_ms"] < last):
            runs.append(run)
            run = []
        if "hex" in r:
            run.append(r)
            last = r["bridge_ms"]
        else:
            last = None
    runs.append(run)
    out = {"from": ([], []), "to": ([], [])}
    for number, part in enumerate(runs):
        for direction, (frames, junk) in out.items():
            f, j = decode([({"t": r["t"], "bridge_ms": r["bridge_ms"], "run": number}, bytes.fromhex(r["hex"]))
                           for r in part if r["dir"] == direction])
            frames += f
            junk += j
    return out


def match_replies(sent, received):
    """For each frame to the radio: the answering frame and its delay on the bridge clock."""
    used, out = set(), []
    for request in sent:
        done = request["end"]["bridge_ms"]
        later = [(i, f) for i, f in enumerate(received) if i not in used and f["run"] == request["run"]
                 and 0 <= f["end"]["bridge_ms"] - done <= REPLY_WINDOW_MS]
        same = [x for x in later if x[1]["id"] == request["id"] and x[1]["body"] == request["body"]]
        alike = [x for x in later if x[1]["id"] == request["id"]]
        pick = (same or alike or later or [(None, None)])[0]
        kind = "none" if pick[1] is None else "same content" if same else "same ID, other content" if alike else "other ID"
        if pick[0] is not None:
            used.add(pick[0])
        out.append({"request": request, "reply": pick[1], "kind": kind,
                    "delay_ms": None if pick[1] is None else pick[1]["end"]["bridge_ms"] - done})
    return out


def unsolicited(sent, received):
    return [f for f in received if not any(
        s["run"] == f["run"] and 0 <= f["bridge_ms"] - s["bridge_ms"] <= UNSOLICITED_MS for s in sent)]


def nmea(records):
    """Lines of a text stream as (t of the line end, line, checksum "ok"/"bad"/"none")."""
    out, buf = [], b""
    for r in records:
        buf += bytes.fromhex(r["hex"])
        *lines, buf = buf.split(b"\n")
        for line in lines:
            line = line.strip(b"\r")
            start = max(line.rfind(b"$"), line.rfind(b"!"))
            if start < 0:
                continue
            body, star, check = line[start + 1:].partition(b"*")
            value = 0
            for c in body:
                value ^= c
            state = "none" if not star else "ok" if check.upper() == b"%02X" % value else "bad"
            out.append((r["t"], line[start:].decode("ascii", "replace"), state))
        if len(buf) > 512:  # not a text stream
            buf = buf[-512:]
    return out


def nmea_summary(lines, seconds):
    types = {}
    for t, line, state in lines:
        entry = types.setdefault(line.split(",")[0].split("*")[0], {"n": 0, "gap": 0.0, "last": None})
        entry["n"] += 1
        if entry["last"] is not None:
            entry["gap"] = max(entry["gap"], (t - entry["last"]) / 1000)
        entry["last"] = t
    gaps = [(b[0] - a[0]) / 1000 for a, b in zip(lines, lines[1:])]
    return {"types": {k: (v["n"], v["n"] / seconds if seconds else 0, v["gap"]) for k, v in sorted(types.items())},
            "bad": sum(s == "bad" for _, _, s in lines), "none": sum(s == "none" for _, _, s in lines),
            "gap": max(gaps, default=0.0), "count": len(lines)}


def gps_fix_t(lines):
    """Time of the first sentence that reports a GPS fix."""
    for t, line, state in lines:
        f = line.split("*")[0].split(",")
        if state != "bad" and ((f[0][3:] == "RMC" and len(f) > 2 and f[2] == "A")
                               or (f[0][3:] == "GGA" and len(f) > 6 and f[6] not in ("", "0"))):
            return t
    return None


def supply_volts(lines):
    out = []
    for t, line, state in lines:
        f = line.split("*")[0].split(",")
        if state == "ok" and f[:2] == ["$POV", "V"] and len(f) > 2:
            try:
                out.append((t, float(f[2])))
            except ValueError:
                pass
    return out


def outages(status):
    """Times the bridge did not answer or had restarted.

    {"down": last good answer before, "up": first good answer after (None if
    none), "restarted": bool, "boot": start time on the laptop clock}.
    """
    out, previous, missed = [], None, False
    for r in status:
        if "status" not in r:
            missed = True
            continue
        up = r["status"]["uptime_s"]
        restarted = previous is not None and up < previous["status"]["uptime_s"] + (r["t"] - previous["t"]) / 1000 - 5
        if previous is not None and (missed or restarted):
            out.append({"down": previous["t"], "up": r["t"], "restarted": restarted, "boot": r["t"] - up * 1000})
        previous, missed = r, False
    if missed and previous is not None:
        out.append({"down": previous["t"], "up": None, "restarted": False, "boot": None})
    return out


def port_of(sample, stream):
    for port in sample["status"].get("ports", []):
        if port["tcp_port"] == STREAMS[stream]:
            return port
    return None


def counter_total(samples, field):
    """Increase of a port counter over the samples, a restart counting from zero."""
    total, previous = {}, None
    for r in samples:
        restarted = previous is not None and r["status"]["uptime_s"] < previous["status"]["uptime_s"]
        for stream in ("zander", "flarm", "radio"):
            now = port_of(r, stream)
            if now is None:
                continue
            before = port_of(previous, stream) if previous else None
            if restarted:
                total[stream] = total.get(stream, 0) + now[field]
            elif before:
                total[stream] = total.get(stream, 0) + now[field] - before[field]
            else:
                total.setdefault(stream, 0)
        previous = r
    return total


def byte_match(samples, records, breaks):
    """Bridge byte counters against the capture over every uninterrupted span.

    The counters and the capture are not read at the same instant, so the bridge
    count has to lie between the bytes captured in the span shortened and
    lengthened by one second. After a stalled link the laptop gets a backlog the
    bridge counted before the span, so that much extra is accepted on the
    navigation streams; missing bytes never are.
    {stream: [(bridge, low, high, ok), ...]}
    """
    spans, span = [], []
    for r in samples:
        if span and (r["status"]["uptime_s"] < span[-1]["status"]["uptime_s"]
                     or r["t"] - span[-1]["t"] > 15000
                     or any(span[-1]["t"] - 1000 <= t <= r["t"] + 1000 for t in breaks)):
            spans.append(span)
            span = []
        span.append(r)
    spans.append(span)
    out = {}
    for span in spans:
        if len(span) < 2 or span[-1]["t"] - span[0]["t"] < 5000:
            continue
        a, b = span[0]["t"], span[-1]["t"]
        for stream in ("zander", "flarm", "radio"):
            first, last = port_of(span[0], stream), port_of(span[-1], stream)
            if not first or not last:
                continue
            captured = [(r["t"], len(r["hex"]) // 2) for r in records[stream]
                        if "hex" in r and r.get("dir", "from") == "from"]
            low = sum(n for t, n in captured if a + 1000 <= t <= b - 1000)
            high = sum(n for t, n in captured if a - 1000 <= t <= b + 1000)
            bridge = last["bytes_from_device"] - first["bytes_from_device"]
            late = 0 if stream == "radio" else sum(
                n for (before, _), (t, n) in zip(captured, captured[1:])
                if t - before > STALL_MS and a - 1000 <= t <= b + 1000)
            out.setdefault(stream, []).append((bridge, low, high, low - late <= bridge <= high))
    return out


def read_jsonl(path: Path):
    if not path.exists():
        return []
    out = []
    for line in path.read_text(encoding="utf-8").splitlines():
        try:
            out.append(json.loads(line))
        except ValueError:
            pass  # a line cut off when the laptop stopped
    return out


def load(folder: Path):
    session = json.loads((folder / "session.json").read_text(encoding="utf-8"))
    data = {name: read_jsonl(folder / f"{name}.jsonl")
            for name in ("zander", "flarm", "radio", "supply", "log", "status", "markers")}
    data["session"] = session
    saved = folder / "saved.log"
    data["saved"] = saved.read_text(encoding="utf-8", errors="replace") if saved.exists() else None
    return data


def windows(markers, card, end_of_data):
    out, start = [], None
    for m in markers:
        if m.get("card") != card:
            continue
        if m["kind"] == "card_start":
            start = m["t"]
        elif m["kind"] == "card_end" and start is not None:
            out.append((start, m["t"]))
            start = None
    if start is not None:
        out.append((start, end_of_data))
    return out


def within(records, spans):
    return [r for r in records if any(a <= r["t"] <= b for a, b in spans)]


def log_time(line):
    return line.get("c") or line["t"]


def clock(t):
    return time.strftime("%H:%M:%S", time.localtime(t / 1000))


def table(head, rows):
    return ["| " + " | ".join(head) + " |", "|" + " --- |" * len(head)] + [
        "| " + " | ".join(str(c).replace("|", "\\|") for c in row) + " |" for row in rows]


def frame_text(frame):
    name = FRAME_NAMES.get(frame["id"], f"ID {frame['id']}")
    if "active" in frame:
        return f"{name}: {label(frame['active'])} / {label(frame['standby'])}"
    return f"{name}: {frame['body'].hex(' ') or 'no data'}"


def dial_times(data, outage):
    """When the bridge reached an app on each port after a restart: {"app zander": t}.

    Taken from the bridge's own dial lines, which never mean the session tool, and
    counted from the bridge start, so a clock set by a phone does not shift them.
    None if the log of that start was not captured; {} if no app was dialed
    before the next power cut. An app that connects to the bridge by itself
    (TCP client entry) is not seen.
    """
    start = next((x for x in data["log"]
                  if RESET_LINE.search(x["m"]) and abs(log_time(x) - outage["boot"]) < 20000), None)
    if start is None or "b" not in start:
        return None
    until = next((m["t"] for m in data["markers"] if m["kind"] == "power" and m["t"] > outage["boot"]), float("inf"))
    samples = [r for r in data["status"] if "status" in r]
    names = {"supply": "Supply voltage"}
    for stream in ("zander", "flarm", "radio"):
        port = next((p for p in (port_of(r, stream) for r in samples) if p), None)
        if port and "name" in port:
            names[stream] = port["name"]
    out = {}
    # The start number begins again after a power cut: only lines read since this start belong to it.
    lines = [x for x in data["log"] if x.get("b") == start["b"] and outage["boot"] <= x["t"] < until]
    for x in sorted(lines, key=lambda x: x["ms"]):
        t = outage["boot"] + x["ms"]
        for stream, name in names.items():
            if x["m"].startswith(f"{name}: dialed app ") and " connected (attempt " in x["m"]:
                out.setdefault(f"app {stream}", t)
    return out


def evaluate(card, data, spans):
    """Return (rules, report lines) for one card. A rule is (text, True/False/None, detail)."""
    rules, lines = [], []
    seconds = sum(b - a for a, b in spans) / 1000
    inside = {k: within(data[k], spans) for k in ("zander", "flarm", "supply", "markers")}
    answers = [a for a in data["session"].get("answers", []) if a["card"] == card]
    samples = [r for r in data["status"] if "status" in r]
    inside_samples = within(samples, spans)
    first = spans[0][0]
    before = [r for r in samples if r["t"] < first][-1:]
    counted = before + inside_samples
    power = [m for m in inside["markers"] if m["kind"] in ("power", "power_on")]

    gone = [o for o in outages(data["status"])  # a restart belongs to the card in which the bridge started
            if any(a <= (o["boot"] if o["restarted"] else o["down"]) <= b for a, b in spans)]
    restarts = [o for o in gone if o["restarted"]]
    unexplained = [o for o in restarts
                   if not any(o["down"] - 120000 <= m["t"] <= o["up"] for m in power)]
    rules.append(("Bridge: no unexplained restart", None if not inside_samples else not unexplained,
                  "no status samples" if not inside_samples else
                  f"{len(restarts)} restart(s), {len(unexplained)} unexplained"
                  + "".join(f", at {clock(o['boot'])}" for o in unexplained)))
    errors = counter_total(counted, "uart_errors")
    rules.append(("Bridge: no receive errors", None if not errors else not any(errors.values()),
                  ", ".join(f"{k} {v}" for k, v in errors.items()) or "no counters"))

    breaks = [m["t"] for m in data["markers"] if m["kind"] == "link" and not m.get("up")]
    breaks += [r["t"] for r in data["radio"] if "hex" not in r]
    radio_all = data["radio"]
    match = byte_match(inside_samples, {"zander": data["zander"], "flarm": data["flarm"], "radio": radio_all}, breaks)
    if match:
        detail = ", ".join(f"{k} {sum(x[0] for x in v)} B" + ("" if all(x[3] for x in v) else " (differs: " + "; ".join(
            f"bridge {x[0]}, captured {x[1]}–{x[2]}" for x in v if not x[3]) + ")") for k, v in match.items())
        rules.append(("Bridge: byte counts match the capture", all(x[3] for v in match.values() for x in v), detail))
    elif card == "T6":
        rules.append(("Bridge: byte counts match the capture", None, "no uninterrupted span"))

    radio_records = within(radio_all, spans)
    radio = radio_frames(radio_records)
    sent, sent_junk = radio["to"]
    received, received_junk = radio["from"]
    overruns = sum(bool(r.get("lost")) for r in radio_records)

    if card == "T0":
        for stream in ("zander", "flarm", "radio"):
            typed = next((a["a"] for a in reversed(answers) if a["key"] == f"baud_{stream}"), "")
            port = port_of(counted[-1], stream) if counted else None
            if not typed.strip().isdigit() or not port:
                rules.append((f"Settings: {stream} baud matches the bridge", None,
                              f"typed '{typed}', bridge {port['baud'] if port else 'unknown'}"))
            else:
                rules.append((f"Settings: {stream} baud matches the bridge", int(typed) == port["baud"],
                              f"typed {int(typed)}, bridge {port['baud']}"))
    if card == "T2":
        rules.append(("Radio: nothing sent to the radio", not sent and not sent_junk,
                      f"{len(sent)} frame(s), {sum(len(j['raw']) for j in sent_junk)} other byte(s)"))
    if card in ("T3", "T5"):
        junk = sum(len(j["raw"]) for j in sent_junk)
        rules.append(("OpenSoar: frames to the radio are complete" if card == "T5" else "Tool frames to the radio are complete",
                      False if junk else (True if sent and not overruns else None),
                      f"{len(sent)} complete frame(s), {junk} byte(s) outside a frame, {overruns} monitor overrun(s)"))
    if card == "T3":
        commanded = {m["active"] for m in inside["markers"] if m["kind"] == "tx"}
        states = [f for f in received if "active" in f]
        changed = [f for f in states if f["active"] not in commanded]
        rules.append(("Radio: reported active channel never changed", None if not states or not commanded else not changed,
                      f"{len(states)} report(s)" + "".join(f", {label(f['active'])} at {clock(f['t'])}" for f in changed[:5])))
    if card == "T6":
        for stream in ("zander", "flarm"):
            rules.append((f"Navigation: sentences from {stream}", bool(nmea(inside[stream])),
                          f"{len(nmea(inside[stream]))} sentence(s)"))
    if card == "T9":
        cuts = [m for m in power if m["kind"] == "power"]
        rules.append(("Bridge: back after every power cut", None if not cuts else len(restarts) >= len(cuts),
                      f"{len(cuts)} cut(s), {len(restarts)} restart(s) seen"))
        starts = None if data["saved"] is None else sum(bool(RESET_LINE.search(x)) for x in data["saved"].splitlines())
        rules.append(("Bridge: saved log holds a start for every cut",
                      None if starts is None or not cuts else starts >= len(cuts),
                      "saved log not read" if starts is None else f"{starts} start line(s)"))
    for a in {a["key"]: a for a in answers if a.get("expect")}.values():  # a repeated card: the latest answer counts
        if a.get("expect"):
            given = a["a"].strip().lower()[:1]
            rules.append((f"Operator: {a['q']}", None if given not in ("y", "n") else given == a["expect"],
                          f"answered '{a['a']}', pass is '{a['expect']}'"))

    # Restarts, power switching and recovery times
    if power or gone:
        lines += ["", "### Restarts and power", ""]
        rows = []
        for o in gone:
            reason = next((RESET_LINE.search(x["m"]).group(1) for x in data["log"]
                           if RESET_LINE.search(x["m"]) and o["restarted"] and abs(log_time(x) - o["boot"]) < 20000), "")
            action = [m for m in power if m["t"] <= (o["up"] or o["down"])]
            since = action[-1]["t"] if action else None
            seen = {}
            if o["restarted"] and since:
                for stream in ("zander", "flarm", "supply"):
                    seen[stream] = next((r["t"] for r in data[stream] if r["t"] >= o["boot"]), None)
                seen["radio"] = next((r["t"] for r in radio_all if r.get("dir") == "from" and r["t"] >= o["boot"]), None)
            if o["restarted"] and since:
                apps = dial_times(data, o)
                seen.update(apps or {})
            after = lambda t: "–" if t is None or since is None else f"{(t - since) / 1000:.1f} s"
            first_seen = [f"{k} {after(v)}" for k, v in seen.items() if v]
            if o["restarted"] and since and apps == {}:
                first_seen.append("no app dialed")
            rows.append([clock(o["down"]), "restart" if o["restarted"] else "no answer", reason or "–",
                         after(o["boot"]), after(o["up"]), ", ".join(first_seen) or "–"])
        lines += table(["Last answer", "Kind", "Reset reason", "Bridge start", "Answering", "First data / app after the power action"],
                       rows) if rows else ["The bridge answered throughout."]
        if power:
            lines += ["", "Power actions: " + "; ".join(f"{clock(m['t'])} {m.get('text', '')}" for m in power)]

    # Radio
    if radio_records:
        lines += ["", "### Radio frames", ""]
        counts = {}
        for direction, frames in (("from radio", received), ("to radio", sent)):
            for f in frames:
                counts.setdefault((direction, f["id"]), []).append(f)
        lines += table(["Direction", "Frame", "Count", "Per minute", "Example"], [
            [d, FRAME_NAMES.get(i, f"ID {i}"), len(v), f"{len(v) / seconds * 60:.1f}" if seconds else "–",
             f"`{v[0]['raw'].hex(' ').upper()}`"] for (d, i), v in sorted(counts.items())]) if counts else ["No complete frames."]
        for name, junk in (("from", received_junk), ("to", sent_junk)):
            if junk:
                lines += ["", f"Bytes {name} the radio outside a valid frame (damaged, cut short or bad CRC): "
                          f"{sum(len(j['raw']) for j in junk)}; first: `{junk[0]['raw'][:24].hex(' ').upper()}`"]
        if overruns:
            lines += ["", f"Monitor overruns: {overruns} (radio bytes are missing)."]
        if sent:
            lines += ["", "#### Requests and replies", ""]
            lines += table(["Time", "Sent", "Reply", "Content", "Delay"], [
                [clock(x["request"]["t"]), frame_text(x["request"]), x["kind"],
                 frame_text(x["reply"]) if x["reply"] else "–",
                 "–" if x["delay_ms"] is None else f"{x['delay_ms']} ms"]
                for x in match_replies(sent, received)])
        alone = unsolicited(sent, received)
        if alone:
            lines += ["", f"#### Unsolicited frames ({len(alone)})", ""]
            actions = [m for m in inside["markers"] if m["kind"] in ("prompt", "enter", "note", "action")]
            changes, previous = [], {}
            for f in alone:
                if previous.get(f["id"]) != f["body"]:
                    before_it = [m for m in actions if m["t"] <= f["t"]]
                    changes.append([clock(f["t"]), frame_text(f), before_it[-1].get("text", "") if before_it else "–"])
                    previous[f["id"]] = f["body"]
            lines += table(["Time", "Frame (first of its content)", "Last action before"], changes[:60])

    # Navigation
    for stream in ("zander", "flarm"):
        sentences = nmea(inside[stream])
        if not sentences:
            continue
        s = nmea_summary(sentences, seconds)
        fix = gps_fix_t(sentences)
        lines += ["", f"### NMEA from {stream}", "",
                  f"{s['count']} sentences, {s['bad']} checksum errors, {s['none']} without checksum, "
                  f"longest gap {s['gap']:.1f} s, GPS fix " + ("not seen" if fix is None else f"after {(fix - first) / 1000:.0f} s"), ""]
        lines += table(["Type", "Count", "Per second", "Longest gap"],
                       [[k, n, f"{rate:.2f}", f"{gap:.1f} s"] for k, (n, rate, gap) in s["types"].items()])
        pflau = [x for x in sentences if x[1].startswith("$PFLAU,")]
        pflae = sorted({x[1] for x in sentences if x[1].startswith("$PFLAE,")})
        if pflau:
            alarms = sum(1 for x in pflau if len(x[1].split(",")) > 5 and x[1].split(",")[5] not in ("", "0"))
            lines += ["", f"`$PFLAU`: {len(pflau)}, {alarms} with an alarm level; last `{pflau[-1][1]}`"]
        if pflae:
            lines += ["", "`$PFLAE`: " + ", ".join(f"`{x}`" for x in pflae[:10])]

    # Bridge state
    lines += ["", "### Bridge", ""]
    state = []
    volts = [v for _, v in supply_volts(nmea(inside["supply"]))]
    state.append(["Supply voltage", f"min {min(volts):.2f} V, mean {sum(volts) / len(volts):.2f} V ({len(volts)} readings)"
                  if volts else "no readings"])
    heap = [int(m.group(2)) for x in data["log"] if any(a <= log_time(x) <= b for a, b in spans)
            for m in [HEAP_LINE.search(x["m"])] if m]
    state.append(["Lowest free memory", f"{min(heap)} kB" if heap else "no log line"])
    short = counter_total(counted, "short_writes")
    state.append(["Short writes", ", ".join(f"{k} {v}" for k, v in short.items()) or "–"])
    signal = []
    for r in inside_samples:
        wifi = r["status"].get("wifi", {})
        signal += wifi.get("stations", []) if wifi.get("mode") == "hotspot" else [wifi["rssi_dbm"]] if "rssi_dbm" in wifi else []
    state.append(["Wi-Fi signal (all stations)", f"{min(signal)} to {max(signal)} dBm, mean {sum(signal) / len(signal):.0f}"
                  if signal else "–"])
    chip = [r["status"]["chip_temp"]["celsius"] for r in inside_samples
            if r["status"].get("chip_temp", {}).get("celsius") is not None]
    state.append(["Chip temperature, highest", f"{max(chip):.0f} °C" if chip else "–"])
    state.append(["Captured bytes", ", ".join(
        f"{k} {sum(len(r['hex']) // 2 for r in inside[k])}" for k in ("zander", "flarm", "supply"))
        + f", radio {sum(len(r['hex']) // 2 for r in radio_records if 'hex' in r)}"])
    losses = [m for m in inside["markers"] if m["kind"] == "link" and not m.get("up")]
    state.append(["Capture connections lost", len(losses)])
    lines += table(["Item", "Value"], state)

    conditions = [m for m in inside["markers"] if m["kind"] == "condition"]
    if conditions:
        lines += ["", "### Per condition", ""]
        rows = []
        for m, end in zip(conditions, [c["t"] for c in conditions[1:]] + [spans[-1][1]]):
            part = [(m["t"], end)]
            rssi = [x for r in within(samples, part) for x in r["status"].get("wifi", {}).get("stations", [])]
            rows.append([m["text"], f"{(end - m['t']) / 1000:.0f} s",
                         sum(1 for x in within(data["markers"], part) if x["kind"] == "link" and not x.get("up")),
                         sum(1 for x in within(data["log"], part) if "phone left" in x["m"]),
                         f"{min(rssi)} to {max(rssi)} dBm" if rssi else "–"])
        lines += table(["Condition", "Time", "Capture connections lost", "Stations that left", "Signal"], rows)

    problems = [x for x in data["log"] if x["l"] in "EW" and any(a <= log_time(x) <= b for a, b in spans)]
    if problems:
        lines += ["", "### Bridge warnings and errors", "", "```text"]
        lines += [f"{clock(log_time(x))} {x['l']} {x['s']}: {x['m']}" for x in problems[:40]]
        if len(problems) > 40:
            lines.append(f"... {len(problems) - 40} more")
        lines.append("```")

    notes = [m for m in inside["markers"] if m["kind"] == "note"]
    if answers or notes:
        lines += ["", "### Operator", ""]
        lines += [f"- {clock(a['t'])} {a['q']} → {a['a'] or '(empty)'}" for a in answers]
        lines += [f"- {clock(m['t'])} note: {m['text']}" for m in notes]
    return rules, lines


def verdict(rules):
    if any(ok is False for _, ok, _ in rules):
        return "FAIL"
    return "CHECK" if any(ok is None for _, ok, _ in rules) else "PASS"


def report(folder: Path):
    """Return (markdown, {card: verdict})."""
    data = load(folder)
    session = data["session"]
    ends = [r["t"] for k in ("markers", "status", "zander", "flarm", "radio", "supply") for r in data[k][-1:]]
    end_of_data = max(ends, default=0)
    verdicts, parts = {}, []
    for card, title in CARD_TITLES.items():
        spans = windows(data["markers"], card, end_of_data)
        if not spans:
            verdicts[card] = "not run"
            continue
        rules, lines = evaluate(card, data, spans)
        state = session.get("cards", {}).get(card)
        if state in ("stopped early", "interrupted"):
            rules.append(("Card completed", None, f"last attempt {state}"))
        verdicts[card] = verdict(rules)
        parts += ["", f"## {card} {title}: {verdicts[card]}", "",
                  ", ".join(f"{clock(a)} to {clock(b)} ({(b - a) / 1000:.0f} s)" for a, b in spans), ""]
        parts += table(["Rule", "Result", "Detail"],
                       [[text, {True: "PASS", False: "**FAIL**", None: "check"}[ok], detail] for text, ok, detail in rules])
        parts += lines
    head = ["# Aircraft ground test report", "",
            "Private: holds addresses and aircraft data. Redact before quoting anything in the repository.", ""]
    head += table(["Item", "Value"], [[k, session.get(k) or "–"] for k in
                                      ("started", "firmware", "image_sha256", "phone", "app", "freqs", "time_scale")])
    head += ["", *table(["Card", "Result"], [[f"{c} {CARD_TITLES[c]}", v] for c, v in verdicts.items()]),
             "", "PASS: every rule met. FAIL: a rule broken. check: a rule could not be decided from the data."]
    return "\n".join(head + parts) + "\n", verdicts


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("folder", type=Path)
    folder = parser.parse_args(argv).folder
    text, verdicts = report(folder)
    (folder / "report.md").write_text(text, encoding="utf-8")
    print("\n".join(f"{card} {CARD_TITLES[card]:18} {result}" for card, result in verdicts.items()))
    print(f"Written: {folder / 'report.md'}")
    return 1 if "FAIL" in verdicts.values() else 0


if __name__ == "__main__":
    sys.exit(main())
