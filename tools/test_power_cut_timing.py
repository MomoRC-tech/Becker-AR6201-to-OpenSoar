"""Tests for power_cut_timing.py with a synthetic session folder."""

import json
from pathlib import Path
import tempfile
import unittest

import power_cut_timing as timing

T0 = 1_000_000_000_000  # PC epoch ms of the first power-on


def line(q, ms, c, m, level="I"):
    return {"t": c + 50, "q": q, "b": 1, "ms": ms, "c": c, "l": level, "s": "net", "m": m}


def write(folder: Path, name: str, rows: list):
    (folder / name).write_text("".join(json.dumps(r) + "\n" for r in rows), encoding="utf-8")


class PowerCutTiming(unittest.TestCase):
    def make(self, tmp):
        folder = Path(tmp)
        on1, off2, on2 = T0, T0 + 60_000, T0 + 65_000
        boot1 = [line(1, 800, on1 + 800, "Start, firmware 0.5.32, reset: power-on"),
                 line(2, 3000, on1 + 3000, "Hotspot X open at 10.10.10.1"),
                 line(3, 5500, on1 + 5500, "A phone joined the hotspot"),
                 line(4, 9000, on1 + 9000, "A phone joined the hotspot"),
                 line(5, 12000, on1 + 12000, "dialed app 10.10.10.20 connected"),
                 line(6, 14000, on1 + 14000, "dialed app 10.10.10.20 connected"),
                 line(7, 20000, on1 + 20000, "Radio: short writes 3", "W"),
                 line(8, 40000, on1 + 40000, "Radio: short writes 9", "W"),
                 line(9, 41000, on1 + 41000, "Boom", "E")]
        boot2 = [line(1, 700, on2 + 700, "Start, firmware 0.5.32, reset: power-on"),
                 line(2, 3100, on2 + 3100, "Hotspot X open at 10.10.10.1")]
        # the capture re-reads the first boot's lines after the second boot started
        write(folder, "log.jsonl", boot1 + boot1[:5] + boot2 + boot2 + boot1[5:])
        write(folder, "markers.jsonl", [
            {"kind": "power", "card": "T9", "text": "", "t": on1 - 5000},
            {"kind": "power_on", "card": "T9", "text": "", "t": on1},
            {"kind": "power", "card": "T9", "text": "", "t": off2},
            {"kind": "power_on", "card": "T9", "text": "", "t": on2}])
        write(folder, "status.jsonl", [
            {"t": on1 + 1000},
            {"t": on1 + 7000, "status": {"uptime_s": 7, "wifi": {"stations": [-50]}, "ports": []}},
            {"t": on1 + 13000, "status": {"wifi": {"stations": [-50]}, "ports": [{"tcp_clients": 1}]}}])
        return folder

    def test_two_cuts(self):
        with tempfile.TemporaryDirectory() as tmp:
            cuts = timing.analyse(self.make(tmp))
        self.assertEqual(len(cuts), 2)
        one, two = cuts
        self.assertEqual(one["reset"], "power-on")
        self.assertEqual(one["hotspot_s"], 3.0)
        self.assertEqual(one["joins_s"], [5.5, 9.0])  # duplicates ignored
        self.assertEqual(one["dials_s"], {"10.10.10.20": 12.0})
        self.assertEqual(one["short_writes_s"], [20.0, 40.0])
        self.assertEqual(len(one["errors"]), 1)
        self.assertEqual(one["window_s"], 60.0)
        self.assertEqual(one["status_station_s"], 7.0)
        self.assertEqual(one["status_tcp_client_s"], 13.0)
        self.assertEqual(two["joins_s"], [])
        self.assertEqual(two["dials_s"], {})
        self.assertEqual(two["hotspot_s"], 3.1)
        text = timing.table(cuts)
        self.assertIn("none within", text)
        self.assertIn("10.10.10.20 12 s", text)

    def test_main_json(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = self.make(tmp)
            self.assertEqual(timing.main([str(folder), "--json"]), 0)


if __name__ == "__main__":
    unittest.main()
