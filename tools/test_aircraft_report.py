"""Report checks with synthetic captures: python -m unittest discover -s tools -p "test_aircraft*.py"."""

import json
from pathlib import Path
import tempfile
import unittest

import aircraft_report as r

# Synthetic frames of docs/research/becker-driver.md section 1.2.
VECTORS = (
    ("a5140516000003705317", 118000, 123500),
    ("a51405160320000066b7", 123000, 118000),
    ("a5140516032003c06e37", 123000, 124000),
    ("a5140516032003a56f69", 123000, 123830),  # A5 inside the payload
    ("a51405160320 0136e000".replace(" ", ""), 123000, 119935),  # zero in the CRC
    ("a5140516032000 8265bb".replace(" ", ""), 123000, 118810),
    ("a51405160320 0083e5be".replace(" ", ""), 123000, 118815),
)
T0 = 1_800_000_000_000


def line(body):
    check = 0
    for c in body.encode():
        check ^= c
    return f"${body}*{check:02X}\r\n".encode()


def decode(*parts):
    return r.decode([({"n": i}, p) for i, p in enumerate(parts)])


class Frames(unittest.TestCase):
    def test_crc_vector(self):
        self.assertEqual(r.crc16(bytes.fromhex("a5140120")), 0x43E3)
        frames, junk = decode(bytes.fromhex("a514012043e3"))
        self.assertEqual([f["id"] for f in frames], [0x20])
        self.assertEqual(junk, [])

    def test_documented_frames(self):
        for text, active, standby in VECTORS:
            raw = bytes.fromhex(text)
            self.assertEqual(r.pair_frame(r.channel_id(active), r.channel_id(standby)), raw, text)
            frames, junk = decode(raw)
            self.assertEqual((r.channel_khz(frames[0]["active"]), r.channel_khz(frames[0]["standby"])), (active, standby))
            self.assertEqual(junk, [])

    def test_a5_in_payload_split_over_chunks(self):
        raw = bytes.fromhex(VECTORS[3][0])
        frames, junk = decode(raw[:3], raw[3:8], raw[8:], raw)
        self.assertEqual([f["raw"] for f in frames], [raw, raw])
        self.assertEqual((frames[0]["n"], frames[0]["end"]["n"]), (0, 2))
        self.assertEqual(junk, [])

    def test_cut_short_and_damaged_frames(self):
        good = bytes.fromhex(VECTORS[0][0])
        damaged = good[:-1] + bytes([good[-1] ^ 1])
        frames, junk = decode(good[:4], good, damaged, good, good[:6])
        self.assertEqual([f["raw"] for f in frames], [good, good])
        self.assertEqual([j["raw"] for j in junk], [good[:4], damaged, good[:6]])

    def test_channel_labels(self):
        self.assertEqual(r.channel_id(118000), 0)
        self.assertEqual(r.channel_id(136990), 3039)
        for bad in (118020, 117990, 137000):
            self.assertRaises(ValueError, r.channel_id, bad)

    def test_replies_unsolicited_and_restart(self):
        ask = r.pair_frame(800, 960)
        status = r.pair_frame(800, 880)
        records = [{"t": T0 + ms, "bridge_ms": ms, "dir": d, "hex": raw.hex()} for ms, d, raw in (
            (1000, "from", status), (5000, "to", ask), (5040, "from", ask), (9000, "from", status))]
        records.append({"t": T0 + 20000, "bridge_ms": 100, "dir": "from", "hex": status.hex()})  # after a restart
        radio = r.radio_frames(records)
        sent, received = radio["to"][0], radio["from"][0]
        match = r.match_replies(sent, received)
        self.assertEqual((match[0]["kind"], match[0]["delay_ms"]), ("same content", 40))
        self.assertEqual(len(r.unsolicited(sent, received)), 3)


class Streams(unittest.TestCase):
    def test_nmea(self):
        data = line("GPRMC,1,V") + b"$BAD,1*00\r\n" + line("GPRMC,2,A") + b"$PGRMZ,1\r\n"
        records = [{"t": T0 + i, "hex": data[i:i + 5].hex()} for i in range(0, len(data), 5)]
        lines = r.nmea(records)
        self.assertEqual([x[2] for x in lines], ["ok", "bad", "ok", "none"])
        self.assertEqual(r.nmea_summary(lines, 2.0)["types"]["$GPRMC"][:2], (2, 1.0))
        self.assertEqual(r.gps_fix_t(lines), lines[2][0])

    def test_outages(self):
        def sample(s, up):
            return {"t": T0 + s * 1000, "status": {"uptime_s": up}}

        got = r.outages([sample(0, 100), sample(5, 105), {"t": T0 + 10000, "error": "x"}, sample(15, 115),
                         {"t": T0 + 20000, "error": "x"}, sample(40, 8), sample(45, 13), sample(900, 600)])
        self.assertEqual([(o["restarted"]) for o in got], [False, True, True])
        self.assertEqual(got[1]["boot"], T0 + 32000)


def make_session(folder: Path, *, restart=False, uart_errors=0, cut_frame=False, panel="y"):
    """A 60 s synthetic session: T3 in the first half, T6 in the second."""
    files = {name: [] for name in ("zander", "flarm", "radio", "supply", "log", "status", "markers")}
    mark = lambda s, kind, card, **kw: files["markers"].append(dict(t=T0 + s * 1000, kind=kind, card=card, **kw))
    mark(0, "card_start", "T3")
    active = r.channel_id(123000)
    for n, khz in enumerate((123830, 118810)):
        frame = r.pair_frame(active, r.channel_id(khz))
        at = 5000 + n * 10000
        mark(at // 1000, "tx", "T3", active=active, standby=r.channel_id(khz))
        files["radio"].append({"t": T0 + at, "bridge_ms": at, "dir": "to", "hex": frame[:7 if cut_frame else 10].hex()})
        files["radio"].append({"t": T0 + at + 30, "bridge_ms": at + 30, "dir": "from", "hex": frame.hex()})
    mark(29, "card_end", "T3")
    mark(30, "card_start", "T6")
    mark(31, "note", "T6", text="taxi light on")
    mark(60, "card_end", "T6")
    nav = line("GPRMC,120000,A,,,,,,,,,") + line("PGRMZ,100,F,3")
    flarm = line("PFLAU,0,1,2,1,0,,0,,") + line("PFLAE,A,0,0")
    for s in range(61):
        t = T0 + s * 1000
        files["zander"].append({"t": t, "hex": nav.hex()})
        files["flarm"].append({"t": t, "hex": flarm.hex()})
        files["supply"].append({"t": t, "hex": line(f"POV,V,{12.0 + (s % 3) / 10:.2f}").hex()})
    bytes_in = {10110: len(nav), 2000: len(flarm), 4352: 0}
    for s in range(0, 61, 5):
        after = restart and s >= 45
        uptime = s - 43 if after else 1000 + s
        files["status"].append({"t": T0 + s * 1000, "status": {
            "uptime_s": uptime, "wifi": {"mode": "hotspot", "stations": [-50, -61]},
            "chip_temp": {"celsius": 41.5},
            "ports": [{"tcp_port": p, "name": {10110: "Zander", 2000: "FLARM", 4352: "Becker"}[p], "baud": 19200, "tcp_clients": 1, "short_writes": 0,
                       "uart_errors": uart_errors if s >= 40 and p == 10110 else 0,
                       "bytes_from_device": uptime * n + (20 * sum(1 for x in (5000, 15000) if s * 1000 > x)
                                                          if p == 4352 else 0) // 2}
                      for p, n in bytes_in.items()]}})
    files["log"].append({"t": T0 + 40000, "q": 1, "l": "D", "s": "system", "c": T0 + 40000,
                         "m": "Memory free 150 kB, lowest 120 kB; heap 1/2/3 kB; hotspot, 1 phone(s)"})
    answers = [{"card": "T3", "t": T0 + 6000, "key": "standby_1", "q": "Panel shows standby 123.830?",
                "expect": "y", "a": panel}]
    (folder / "session.json").write_text(json.dumps({"format": 1, "answers": answers, "firmware": "test"}))
    for name, records in files.items():
        (folder / f"{name}.jsonl").write_text("".join(json.dumps(x) + "\n" for x in records))


class Report(unittest.TestCase):
    def run_report(self, **kw):
        with tempfile.TemporaryDirectory() as tmp:
            make_session(Path(tmp), **kw)
            return r.report(Path(tmp))

    def test_clean_session_passes(self):
        text, verdicts = self.run_report()
        self.assertEqual((verdicts["T3"], verdicts["T6"], verdicts["T2"]), ("PASS", "PASS", "not run"), text)
        for expected in ("123.000 / 123.830", "30 ms", "same content", "$PFLAU", "$PFLAE,A,0,0", "min 12.00 V",
                         "120 kB", "-61 to -50 dBm", "GPS fix after 0 s", "note: taxi light on"):
            self.assertIn(expected, text)

    def test_failures_are_flagged(self):
        text, verdicts = self.run_report(cut_frame=True, panel="n")
        self.assertEqual(verdicts["T3"], "FAIL")
        self.assertIn("14 byte(s) outside a frame", text)
        text, verdicts = self.run_report(restart=True)
        self.assertEqual(verdicts["T6"], "FAIL")
        self.assertIn("1 restart(s), 1 unexplained", text)
        text, verdicts = self.run_report(uart_errors=2)
        self.assertEqual(verdicts["T6"], "FAIL")
        self.assertIn("zander 2", text)

    def test_missing_bytes_are_flagged(self):
        with tempfile.TemporaryDirectory() as tmp:
            make_session(Path(tmp))
            path = Path(tmp) / "zander.jsonl"
            path.write_text("".join(x + "\n" for i, x in enumerate(path.read_text().splitlines()) if not 40 <= i < 50))
            text, verdicts = r.report(Path(tmp))
        self.assertEqual(verdicts["T6"], "FAIL")
        self.assertIn("byte counts match the capture | **FAIL**", text)

    def test_late_backlog_is_not_a_byte_mismatch(self):
        """A stalled link delivers bytes the bridge counted before the span began."""
        with tempfile.TemporaryDirectory() as tmp:
            make_session(Path(tmp))
            path = Path(tmp) / "zander.jsonl"
            reads = [json.loads(x) for x in path.read_text().splitlines()]
            late = {"t": T0 + 33000, "hex": "".join(x["hex"] for x in reads[22:34])}
            path.write_text("".join(json.dumps(x) + "\n" for x in reads[:22] + [late] + reads[34:]))
            text, verdicts = r.report(Path(tmp))
        self.assertEqual(verdicts["T6"], "PASS", text)

    def test_app_time_comes_from_the_bridge_dial_lines(self):
        def after_cut(log_lines):
            with tempfile.TemporaryDirectory() as tmp:
                make_session(Path(tmp), restart=True)
                with open(Path(tmp) / "markers.jsonl", "a") as f:
                    for s, kind in ((41, "power"), (42, "power_on")):
                        f.write(json.dumps({"t": T0 + s * 1000, "kind": kind, "card": "T6"}) + "\n")
                with open(Path(tmp) / "log.jsonl", "a") as f:
                    for q, (ms, m) in enumerate([(500, "Start, firmware x, reset: power on"), *log_lines], 2):
                        # "c" is the bridge clock, which a phone with a wrong clock can shift
                        f.write(json.dumps({"t": T0 + 55000, "q": q, "b": 7, "ms": ms, "l": "I", "s": "ports",
                                            "c": T0 + 43000 + ms + 7500, "m": m}) + "\n")
                with open(Path(tmp) / "log.jsonl", "a") as f:  # before the cut: start numbers repeat after one
                    f.write(json.dumps({"t": T0 + 20000, "q": 9, "b": 7, "ms": 3000, "l": "I", "s": "ports", "c": 0,
                                        "m": "FLARM: dialed app 10.0.0.2 connected (attempt 1)"}) + "\n")
                path = Path(tmp) / "status.jsonl"  # the tool's own stale socket beside its new one
                samples = [json.loads(x) for x in path.read_text().splitlines()]
                for x in samples:
                    for port in x["status"]["ports"]:
                        port["tcp_clients"] = 2
                path.write_text("".join(json.dumps(x) + "\n" for x in samples))
                return r.report(Path(tmp))[0]

        text = after_cut([(6000, "Zander: dialed app 10.0.0.2 connected (attempt 1)")])
        self.assertIn("app zander 7.0 s", text)
        self.assertNotIn("app flarm", text)
        self.assertIn("no app dialed", after_cut([]))


if __name__ == "__main__":
    unittest.main()
