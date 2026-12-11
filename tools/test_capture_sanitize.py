"""Tests for capture_sanitize.py with a synthetic capture."""

import json
from pathlib import Path
import tempfile
import unittest

import capture_sanitize as sanitize


def nmea(body: str) -> bytes:
    return f"${body}*".encode() + sanitize.checksum(body.encode()) + b"\r\n"


RMC = "GPRMC,160851,A,4750.6166,N,01103.5499,E,000.0,226.0,270407,001.0,E"
RMB = "GPRMB,A,,,,,4750.9499,N,01103.7166,E,000.3,017.0,,V"
WPT = "PZAN5,SF,PATER,000.6,KM,M,262"


def records(data: bytes, size: int):
    return [{"hex": data[i:i + size].hex(), "t": 1000 + i} for i in range(0, len(data), size)]


class Sanitize(unittest.TestCase):
    def test_positions_move_and_checksums_hold(self):
        data = nmea(RMC) + nmea(RMB) + nmea(WPT) + b"$GPRMB,A,,,,,4750.9499,N,01103.7"  # last one cut short
        mover = sanitize.Mover(48.5, 9.0)
        out = sanitize.sanitize_stream(records(data, 7), mover)
        text = b"".join(bytes.fromhex(r["hex"]) for r in out)
        self.assertEqual(len(text), len(data))
        self.assertEqual([len(r["hex"]) for r in out], [len(r["hex"]) for r in records(data, 7)])
        for secret in (b"4750", b"01103", b"PATER"):
            self.assertNotIn(secret, text)
        self.assertIn(b"$GPRMC,160851,A,4830.0000,N,00900.0000,E,", text)
        self.assertIn(b"4830.3333,N,00900.1667,E", text)  # the waypoint keeps its offset from the fix
        for line in text.split(b"\r\n"):
            if b"*" in line:
                body, _, check = line[1:].partition(b"*")
                self.assertEqual(sanitize.checksum(body), check)

    def test_folder(self):
        with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b:
            src, dst = Path(a), Path(b) / "out"
            (src / "zander.jsonl").write_text(
                "".join(json.dumps(r) + "\n" for r in records(nmea(RMC), 9)), encoding="utf-8")
            (src / "markers.jsonl").write_text(
                json.dumps({"kind": "prompt", "card": "T0", "text": "secret", "t": 1}) + "\n"
                + json.dumps({"kind": "card_start", "card": "T0", "text": "x", "t": 2}) + "\n", encoding="utf-8")
            (src / "session.json").write_text(json.dumps({"firmware": "f", "answers": ["x"]}), encoding="utf-8")
            sanitize.sanitize(src, dst, 48.5, 9.0)
            self.assertEqual(json.loads((dst / "markers.jsonl").read_text()), {"kind": "card_start", "card": "T0", "t": 2})
            self.assertNotIn("answers", json.loads((dst / "session.json").read_text()))
            self.assertFalse((dst / "log.jsonl").exists())


if __name__ == "__main__":
    unittest.main()
