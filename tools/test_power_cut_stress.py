import http.server
import json
from pathlib import Path
import threading
import unittest
from unittest import mock

import power_cut_stress as pcs


class FakeBridge:
    def __init__(self):
        self.starts = 1
        self.firmware = "0.5.40"
        self.settings = {"a": 1, "wifi": {"mode": "hotspot"}}
        self.saved = ["1\t0\t100\tI\tsystem\tStart, firmware 0.5.33-ESP32, reset: power on"]
        self.bytes = 0
        self.feeding = True
        bridge = self

        class Handler(http.server.BaseHTTPRequestHandler):
            def log_message(self, *a):
                pass

            def do_GET(self):
                if self.path == "/api/status":
                    if bridge.feeding:
                        bridge.bytes += 100
                    body = json.dumps({"firmware": bridge.firmware, "uptime_s": 5,
                                       "lifetime": {"starts": bridge.starts},
                                       "ports": [{"name": "zander", "bytes_from_device": bridge.bytes,
                                                  "uart_errors": 0}]})
                elif self.path == "/api/settings":
                    body = json.dumps(bridge.settings)
                else:
                    body = "# used 1 kB\n" + "\n".join(bridge.saved) + "\n"
                data = body.encode()
                self.send_response(200)
                self.send_header("Content-Length", str(len(data)))
                self.end_headers()
                self.wfile.write(data)

        self.server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        self.host = f"127.0.0.1:{self.server.server_address[1]}"
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    def close(self):
        self.server.shutdown()
        self.server.server_close()


class FakeUno:
    def __init__(self, bridge, starts_per_cut=1, fail_on_cycle=False):
        self.bridge, self.starts_per_cut, self.fail_on_cycle = bridge, starts_per_cut, fail_on_cycle
        self.cycles, self.relay_calls, self.writes = [], [], []

    def cycle(self, ms):
        if self.fail_on_cycle:
            raise OSError("serial lost")
        self.cycles.append(ms)
        self.bridge.starts += self.starts_per_cut

    def poll_restored(self):
        return True

    def relay(self, on):
        self.relay_calls.append(on)

    def write(self, data):
        self.writes.append(data)
        return len(data)


def make_args(host, **extra):
    argv = [host, "--uno", "COM0", "--minutes", "0.1", "--seed", "5", "--settle", "0",
            "--group-min", "2", "--group-max", "3", "--boot-timeout", "5"]
    for k, v in extra.items():
        argv += [f"--{k.replace('_', '-')}"] + ([str(v)] if v != "" else [])
    return pcs.parse_args(argv)


class StressTest(unittest.TestCase):
    def setUp(self):
        self.bridge = FakeBridge()
        self.addCleanup(self.bridge.close)

    def run_stress(self, uno, **extra):
        args = make_args(self.bridge.host, **extra)
        clock = iter(range(0, 100000))  # one tick per read
        stress = pcs.Stress(args, uno, sleep=lambda s: None, clock=lambda: next(clock), log=lambda m: None)
        return stress, stress.run()

    def test_same_seed_same_sequence(self):
        args = make_args(self.bridge.host)
        a = [pcs.plan_group(random.Random(5), args) for _ in range(1)]
        b = [pcs.plan_group(random.Random(5), args) for _ in range(1)]
        self.assertEqual(a, b)
        for off_ms, _ in a[0]:
            self.assertEqual(off_ms % 100, 0)
        self.assertEqual(a[0][-1][1], 0.0)

    def test_clean_group_passes(self):
        uno = FakeUno(self.bridge)
        stress, ok = self.run_stress(uno)
        self.assertTrue(ok, stress.failures)
        self.assertEqual(uno.relay_calls, [False])
        self.assertGreaterEqual(len(stress.cuts), 2)

    def test_changed_setting_fails(self):
        class Uno(FakeUno):
            def cycle(s, ms):
                super().cycle(ms)
                self.bridge.settings["a"] = 2
        stress, ok = self.run_stress(Uno(self.bridge))
        self.assertFalse(ok)
        self.assertTrue(any("settings changed: a" in f for f in stress.failures))

    def test_error_line_fails(self):
        class Uno(FakeUno):
            def cycle(s, ms):
                super().cycle(ms)
                self.bridge.saved.append("2\t0\t50\tE\tnet\tsomething broke")
        stress, ok = self.run_stress(Uno(self.bridge))
        self.assertFalse(ok)
        self.assertTrue(any("something broke" in f for f in stress.failures))

    def test_non_power_on_start_fails(self):
        class Uno(FakeUno):
            def cycle(s, ms):
                super().cycle(ms)
                self.bridge.saved.append("2\t0\t50\tW\tsystem\tStart, firmware 0.5.33-ESP32, reset: task watchdog")
        stress, ok = self.run_stress(Uno(self.bridge))
        self.assertFalse(ok)

    def test_brownout_start_is_a_note(self):
        class Uno(FakeUno):
            def cycle(s, ms):
                super().cycle(ms)
                self.bridge.saved.append("3	0	60	W	system	Start, firmware 0.5.33-ESP32, reset: brownout, the supply voltage dropped")
        stress, ok = self.run_stress(Uno(self.bridge))
        self.assertTrue(ok)
        self.assertTrue(any("brownout" in n for g in stress.groups for n in g["notes"]))

    def test_starts_delta_above_cuts_fails(self):
        stress, ok = self.run_stress(FakeUno(self.bridge, starts_per_cut=5))
        self.assertFalse(ok)
        self.assertTrue(any("unexpected restart" in f for f in stress.failures))

    def test_relay_released_on_exception(self):
        uno = FakeUno(self.bridge, fail_on_cycle=True)
        with self.assertRaises(OSError):
            self.run_stress(uno)
        self.assertEqual(uno.relay_calls, [False])

    def test_feed_sends_valid_sentences(self):
        uno = FakeUno(self.bridge)
        stress, ok = self.run_stress(uno, feed="")
        self.assertTrue(ok, stress.failures)
        self.assertTrue(uno.writes)
        line = uno.writes[0].decode()
        body, checksum = line[1:].rstrip("\r\n").split("*")
        value = 0
        for char in body.encode():
            value ^= char
        self.assertTrue(line.startswith("$GPRMC,") and int(checksum, 16) == value)

    def test_feed_without_receiving_port_fails(self):
        self.bridge.feeding = False
        uno = FakeUno(self.bridge)
        stress, ok = self.run_stress(uno, feed="")
        self.assertFalse(ok)
        self.assertTrue(any("no bridge port receives" in f for f in stress.failures))
        self.assertEqual(uno.cycles, [])
        self.assertEqual(uno.relay_calls, [False])

    def test_lost_feed_after_cuts_fails(self):
        class Uno(FakeUno):
            def cycle(s, ms):
                super().cycle(ms)
                self.bridge.feeding = False
        stress, ok = self.run_stress(Uno(self.bridge), feed="")
        self.assertFalse(ok)
        self.assertTrue(any("no longer receives data" in f for f in stress.failures))

    def test_wifi_4_refused(self):
        with self.assertRaises(SystemExit):
            make_args(self.bridge.host, wifi_interface="WiFi 4")

    def test_minutes_above_cap_refused(self):
        with self.assertRaises(SystemExit):
            make_args(self.bridge.host, minutes=31)

    def test_out_inside_repository_refused(self):
        with self.assertRaises(SystemExit):
            make_args(self.bridge.host, out=str(pcs.REPOSITORY / "x"))


import random  # noqa: E402

if __name__ == "__main__":
    unittest.main()
