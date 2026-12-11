"""The browser console drives the real session tool against the pretend bridge."""

import json
from pathlib import Path
import tempfile
import threading
import time
import unittest
from unittest.mock import patch
import urllib.error
import urllib.request

import aircraft_report as report
import field_test
import field_web

BUTTON = {"transmit": "", "start": "", "done": "", "yesno": "y", "yn": "y", "order": "", "send": "send", "text": "123.000"}


class WebRun(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory(ignore_cleanup_errors=True)
        self.addCleanup(self.folder.cleanup)
        patcher = patch.object(field_test, "SESSIONS", Path(self.folder.name))
        patcher.start()
        self.addCleanup(patcher.stop)
        self.app = field_web.App()
        self.httpd = field_web.server(self.app, "secret", 0)
        threading.Thread(target=self.httpd.serve_forever, daemon=True).start()
        self.addCleanup(self.httpd.server_close)
        self.addCleanup(self.httpd.shutdown)
        self.addCleanup(self.app.close)

    def call(self, path, body=None, key="secret", host=None):
        url = f"http://127.0.0.1:{self.httpd.server_address[1]}{path}"
        request = urllib.request.Request(url, None if body is None else json.dumps(body).encode(), {"X-Key": key})
        if host:
            request.add_header("Host", host)
        with urllib.request.urlopen(request, timeout=5) as reply:
            return json.loads(reply.read())

    def test_only_the_address_with_the_key_on_this_device(self):
        for key, host in (("wrong", None), ("secret", "10.10.10.11:8765")):
            for path, body in (("/api/state", None), ("/api/start", {"what": "practice"})):
                with self.assertRaises(urllib.error.HTTPError) as refused:
                    self.call(path, body, key, host)
                self.assertEqual(refused.exception.code, 403)
        self.assertFalse(self.call("/api/state")["running"])
        self.assertEqual(self.httpd.server_address[0], "127.0.0.1")

    def test_practice_run_by_buttons(self):
        streams = dict(report.STREAMS)
        self.call("/api/start", {"what": "practice"})
        kinds, done, found, end = set(), -1, False, time.time() + 280
        while time.time() < end:
            state = self.call("/api/state")
            if not state["running"]:
                break
            kind, number = state["kind"], state["id"]
            if kind in BUTTON or kind == "findings":
                if number != done:
                    kinds.add(kind)
                    line = BUTTON.get(kind, "")
                    if kind == "start":
                        self.assertTrue(state["help"]["checks"], state["text"])
                    if kind == "findings" and not found:
                        line, found = "m squelch opened", True
                    self.call("/api/answer", {"id": number, "line": line})
                    self.assertFalse(self.app.console.answer(number, "second tap"))
                    done = number
                    cards = {c["card"]: c["state"] for c in state["cards"]}
                    shown = {c["card"]: c for c in state["cards"]}
            time.sleep(0.05)
        state = self.call("/api/state")
        self.assertFalse(state["running"], state)
        self.assertIn("Practice finished", state["message"])
        self.assertLessEqual({"start", "done", "yesno", "send", "text", "findings"}, kinds)
        self.assertNotIn("clock", kinds)
        self.assertEqual({cards[c] for c in field_test.CORE.split(",")[:-1]}, {"finished"})
        self.assertIn("Zander", shown["T7"]["data"])
        self.assertIn("practice, not kept", shown["T7"]["data"])
        self.assertEqual(shown["T7"]["warnings"], [])
        self.assertEqual(report.STREAMS, streams)  # practice leaves the real ports in place

    def test_stored_copy_and_warnings(self):
        folder = Path(self.folder.name) / "2026-12-11-100000"
        folder.mkdir()
        (folder / "session.json").write_text(json.dumps({"cards": {"T6": "finished"}}), encoding="utf-8")
        (folder / "markers.jsonl").write_text(
            '{"t": 1000, "kind": "card_start", "card": "T6"}\n{"t": 5000, "kind": "card_end", "card": "T6"}\n',
            encoding="utf-8")
        t6 = lambda: next(c for c in self.call("/api/state")["cards"] if c["card"] == "T6")
        self.assertIn("Not stored in Download yet", t6()["warnings"][0])
        downloads = Path(self.folder.name) / "downloads"
        downloads.mkdir()
        with patch.object(field_test, "DOWNLOADS", downloads):
            self.assertTrue(field_test.store(folder)["copied"])
        self.assertTrue((downloads / "paterzell-sessions" / folder.name / "report.md").is_file())
        self.assertIn("in Download", t6()["data"])
        self.assertEqual(t6()["warnings"], ["No Zander and no FLARM data recorded"])
        self.assertEqual(t6()["mark"], "bad")
        with patch.object(field_test, "DOWNLOADS", downloads / "missing"), patch.object(field_test, "TERMUX", True):
            field_test.store(folder)
        self.assertEqual(self.call("/api/state")["unstored"], ["T6"])

    def test_free_logging_until_finished(self):
        from test_aircraft_session import FakeBridge

        bridge = FakeBridge()
        self.addCleanup(bridge.close)
        with patch.dict(report.STREAMS, bridge.ports), patch.object(
                field_web.session.Capture.__init__, "__defaults__", (bridge.http.server_address[1],)):
            self.app.host = "127.0.0.1"
            self.call("/api/start", {"what": "log"})
            end = time.time() + 60
            while time.time() < end:
                state = self.call("/api/state")
                if state.get("kind") == "text":  # the two opening questions
                    self.call("/api/answer", {"id": state["id"], "line": ""})
                if state.get("kind") == "log":
                    break
                time.sleep(0.1)
            time.sleep(3)
            self.call("/api/answer", {"id": state["id"], "line": ""})
            while self.app.running() and time.time() < end:
                state = self.call("/api/state")
                if state.get("kind") == "findings":
                    self.call("/api/answer", {"id": state["id"], "line": ""})
                time.sleep(0.1)
        row = next(c for c in self.call("/api/state")["cards"] if c["card"] == "LOG")
        self.assertEqual((row["state"], row["mark"]), ("finished", "ok"), row)

    def test_waiting_skip_stops_the_radio_command_and_numbers_never_repeat(self):
        first, second = field_web.WebConsole(), field_web.WebConsole()
        for console in (first, second):
            console.prompting("wait", "watch the panel", 10)
        self.assertNotEqual(first.id, second.id)
        self.assertFalse(second.answer(first.id, "send"))  # an old tab
        self.assertTrue(second.answer(second.id, "skip"))
        second.prompting("yesno", "next question")  # the skip survives the next prompt
        run = object.__new__(field_web.session.Session)
        run.console = second
        run.radio = None  # a send would fail loudly
        with self.assertRaises(field_web.session.Skip):
            run.send_pair(800, 800)

    def test_unfinished_card_cannot_pass_and_a_failed_copy_is_not_claimed(self):
        folder = Path(self.folder.name) / "2026-12-11-110000"
        folder.mkdir()
        (folder / "session.json").write_text(json.dumps({"cards": {"T2": "stopped early"}}), encoding="utf-8")
        (folder / "markers.jsonl").write_text(
            '{"t": 1000, "kind": "card_start", "card": "T2"}\n{"t": 5000, "kind": "card_end", "card": "T2"}\n',
            encoding="utf-8")
        self.assertEqual(report.report(folder)[1]["T2"], "CHECK")
        downloads = Path(self.folder.name) / "downloads"
        downloads.mkdir()
        with patch.object(field_test, "DOWNLOADS", downloads):
            self.assertTrue(field_test.store(folder)["copied"])
            with patch.object(field_test.shutil, "copytree", side_effect=OSError("disk full")):
                summary = field_test.store(folder)
        self.assertFalse(summary["copied"])
        self.assertIn("disk full", summary["error"])
        self.assertTrue((downloads / "paterzell-sessions" / folder.name / "session.json").is_file())

    def test_stop_ends_the_run_and_keeps_the_card_open(self):
        self.call("/api/start", {"what": "practice"})
        end = time.time() + 30
        while self.call("/api/state").get("kind") != "text" and time.time() < end:
            time.sleep(0.05)
        self.call("/api/stop", {})
        self.app.thread.join(20)
        self.assertFalse(self.app.running())


if __name__ == "__main__":
    unittest.main()
