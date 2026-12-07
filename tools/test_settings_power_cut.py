import unittest
from unittest import mock

import settings_power_cut_test as spc


def settings(**values):
    base = {"b2": ("9600", "default"), "p2": ("ar6201", "default"), "t0": ("10110", "default"),
            "np": (None, "changed")}
    base.update(values)
    return {"trial": {"active": False}, "items": [{"key": k, "value": v, "origin": o} for k, (v, o) in base.items()]}


class SettingsCutsTest(unittest.TestCase):
    def setUp(self):
        args = spc.parse_args(["127.0.0.1:1", "--uno", "COM0", "--seed", "1"])
        self.test = spc.SettingsCuts(args, uno=None, log=lambda m: None)
        self.test.base = spc.items(settings())

    def test_allowed_value_passes(self):
        now = settings(b2=("19200", "changed"), p2=("custom", "changed"))
        self.assertEqual(self.test.compare(now, {"b2": {"9600", "19200"}, "p2": {"ar6201", "custom"}}), [])

    def test_other_setting_changed_fails(self):
        fails = self.test.compare(settings(t0=("10111", "changed")), {"b2": {"9600", "19200"}})
        self.assertEqual(len(fails), 1)
        self.assertIn("t0 changed", fails[0])

    def test_secret_origin_counts(self):
        self.assertTrue(self.test.compare(settings(np=(None, "default")), {}))

    def test_format_mismatch_fails(self):
        now = settings()
        now["format_mismatch"] = True
        self.assertIn("format_mismatch reported", self.test.compare(now, {}))

    def test_log_lines(self):
        lines = ["1\t0\t9\tI\tsystem\tStart, firmware 0.5.33-ESP32, reset: restart by the firmware",
                 "2\t0\t9\tI\tsystem\tStart, firmware 0.5.33-ESP32, reset: power on",
                 "3\t0\t9\tW\tsettings\tCould not read stored settings (0x1102); defaults in use",
                 "4\t0\t9\tW\tsystem\tStart, firmware 0.5.33-ESP32, reset: task watchdog"]
        with mock.patch.object(spc.pcs, "get_saved", return_value=lines):
            fails = self.test.new_log_fails()
        self.assertEqual(len(fails), 2)
        self.assertIn("Could not read", fails[0])
        self.assertIn("task watchdog", fails[1])
        with mock.patch.object(spc.pcs, "get_saved", return_value=lines):
            self.assertEqual(self.test.new_log_fails(), [])  # each line is reported once

    def test_out_inside_repository_refused(self):
        with self.assertRaises(SystemExit):
            spc.parse_args(["--uno", "COM0", "--out", str(spc.pcs.REPOSITORY / "x")])


if __name__ == "__main__":
    unittest.main()
