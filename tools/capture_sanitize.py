"""Make a session folder safe for the public repository.

    python tools/capture_sanitize.py <session folder> <output folder> [--to 48.5,9.0] [--card T6,LOG]

Writes a replayable copy (`capture_replay.py` and `aircraft_report.py` read it):

- keeps the byte streams zander, flarm, radio and supply with their timing and chunk sizes
- moves every position (GPRMC, GPGGA, GPRMB) to a synthetic spot: the first fix lands on
  `--to`, later fixes keep their distance from it; sentence length stays the same and the
  NMEA checksum is recomputed
- renames the Zander active waypoint (`$PZAN5`) to `WPT`
- keeps only the card start and end markers
- drops session.json settings and answers, the bridge log, status polls, `saved.log`: they
  hold the hotspot name, phone addresses, operator answers and serial settings

Standard library only. The offset to the real position is never written anywhere.
"""

import argparse
import json
from pathlib import Path
import re
import sys

STREAMS = ("zander", "flarm", "radio", "supply")


def checksum(body: bytes) -> bytes:
    value = 0
    for byte in body:
        value ^= byte
    return b"%02X" % value


def minutes(text: bytes) -> float:
    """ddmm.mmmm or dddmm.mmmm as minutes; the degree part is everything before the last 2 digits of minutes."""
    point = text.index(b".")
    degrees = int(text[:point - 2])
    return degrees * 60 + float(text[point - 2:])


def fmt(value: float, like: bytes) -> bytes:
    """Same width and decimals as `like`."""
    point = like.index(b".")
    decimals = len(like) - point - 1
    degrees, rest = divmod(value, 60)
    text = f"{int(degrees):0{point - 2}d}{rest:0{3 + decimals}.{decimals}f}"
    if len(text) != len(like):
        raise ValueError("position changed width")
    return text.encode()


class Mover:
    """One offset per hemisphere axis, learned from the first fix seen in the stream."""

    def __init__(self, lat: float, lon: float):
        self.target = (lat * 60, lon * 60)
        self.offset = None

    def move(self, lat: bytes, lon: bytes):
        a, b = minutes(lat), minutes(lon)
        if self.offset is None:
            self.offset = (self.target[0] - a, self.target[1] - b)
        return fmt(a + self.offset[0], lat), fmt(b + self.offset[1], lon)


POSITION = {  # sentence -> (index of latitude, hemisphere N/S follows, lon index)
    b"$GPRMC": 3,
    b"$GPGGA": 2,
    b"$GPRMB": 6,
}


def fix_sentence(line: bytes, mover: Mover) -> bytes:
    """One NMEA sentence without its line end. A sentence cut short (no checksum) keeps its length."""
    if not line.startswith(b"$"):
        return line
    body, star, _ = line[1:].partition(b"*")
    fields = body.split(b",")
    name = b"$" + fields[0]
    changed = False
    try:
        if name in POSITION:
            i = POSITION[name]
            if len(fields) > i + 2 and fields[i] and fields[i + 2]:
                fields[i], fields[i + 2] = mover.move(fields[i], fields[i + 2])
                changed = True
        elif name == b"$PZAN5" and len(fields) > 2:
            fields[2] = b"WPT".ljust(len(fields[2]), b"X")[:len(fields[2])]
            changed = True
    except ValueError:  # a position cut in the middle of a number: blank the digits
        fields = [fields[0]] + [re.sub(rb"\d", b"0", f) for f in fields[1:]]
        changed = True
    if not changed:
        return line
    body = b",".join(fields)
    return b"$" + body + (b"*" + checksum(body) if star else b"")


def sanitize_stream(chunks: list, mover: Mover) -> list:
    """Records with `hex`, keeping their timing and chunk lengths."""
    data = b"".join(bytes.fromhex(r["hex"]) for r in chunks)
    out, start = [], 0
    for match in re.finditer(rb"\$[^\r\n$]*", data):
        out.append(data[start:match.start()])
        out.append(fix_sentence(match.group(), mover))
        start = match.end()
    out.append(data[start:])
    new = b"".join(out)
    if len(new) != len(data):
        raise ValueError("stream length changed")
    result, at = [], 0
    for r in chunks:
        size = len(r["hex"]) // 2
        result.append({**r, "hex": new[at:at + size].hex()})
        at += size
    return result


def read_jsonl(path: Path) -> list:
    if not path.exists():
        return []
    rows = []
    for line in path.read_text(encoding="utf-8").splitlines():
        try:
            rows.append(json.loads(line))
        except ValueError:
            pass
    return rows


def write_jsonl(path: Path, rows: list):
    path.write_text("".join(json.dumps(r, separators=(",", ":")) + "\n" for r in rows), encoding="utf-8")


def sanitize(source: Path, target: Path, lat: float, lon: float, cards=None) -> dict:
    target.mkdir(parents=True, exist_ok=True)
    markers = [m for m in read_jsonl(source / "markers.jsonl")
               if m.get("kind") in ("card_start", "card_end") and (not cards or m.get("card") in cards)]
    markers = [{k: m[k] for k in ("kind", "card", "t") if k in m} for m in markers]
    spans = []
    if cards:
        start = None
        for m in markers:
            if m["kind"] == "card_start":
                start = m["t"]
            elif start is not None:
                spans.append((start, m["t"]))
                start = None
    mover = {name: Mover(lat, lon) for name in STREAMS}
    mover["flarm"] = mover["zander"]  # one place for both receivers
    counts = {}
    for name in STREAMS:
        rows = read_jsonl(source / f"{name}.jsonl")
        if spans:
            rows = [r for r in rows if any(a <= r["t"] <= b for a, b in spans)]
        rows = sanitize_stream(rows, mover[name]) if name in ("zander", "flarm") else rows
        write_jsonl(target / f"{name}.jsonl", rows)
        counts[name] = len(rows)
    write_jsonl(target / "markers.jsonl", markers)
    session = json.loads((source / "session.json").read_text(encoding="utf-8"))
    (target / "session.json").write_text(json.dumps({
        "format": session.get("format", 1),
        "started": session.get("started", ""),
        "firmware": session.get("firmware", ""),
        "image_sha256": session.get("image_sha256", ""),
        "sanitized": True,
    }, indent=2) + "\n", encoding="utf-8")
    return counts


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("source", type=Path)
    parser.add_argument("target", type=Path)
    parser.add_argument("--to", default="48.5,9.0", help="latitude,longitude in degrees of the synthetic position")
    parser.add_argument("--card", default="", help="keep only these cards, e.g. LOG")
    args = parser.parse_args(argv)
    lat, lon = (float(v) for v in args.to.split(","))
    cards = {c.strip().upper() for c in args.card.split(",") if c.strip()}
    if args.target.exists() and any(args.target.iterdir()):
        print("FAIL output folder is not empty", file=sys.stderr)
        return 1
    print(sanitize(args.source, args.target, lat, lon, cards))
    return 0


if __name__ == "__main__":
    sys.exit(main())
