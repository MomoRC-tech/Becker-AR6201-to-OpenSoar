"""Power cuts while the bridge stores its settings (open item 9).

    python tools/settings_power_cut_test.py --uno COM9
    python tools/settings_power_cut_test.py 10.10.10.10 --uno COM9 --saves 12 --rollbacks 3 --wifi-interface "WiFi"

Two parts, both through MoBench-Uno relay 1:

 1. Save: sends a Becker baud change (9600 <-> 19200, no trial; the preset
    shows Custom meanwhile) and cuts the
    supply 0 to --cut-max seconds later, around the flash write.
 2. Rollback: starts a trial (Zander TCP port 10110 -> 10111), then cuts the
    supply during the next starts, when each start writes its trial counter
    and the third one restores the previous settings. Further restarts through
    the web page finish the rollback.

After every cut the bridge must answer with a complete record: the changed
value is either the old or the new one, every other setting is unchanged, no
"could not read/write settings" or "invalid" line, no crash or watchdog start.
The bridge keeps its own settings: the test only changes these two values
and sets them back; it ends with the same settings as at the start. It refuses
to start while a trial runs. Settings login from BRIDGE_PASSWORD (none with the
bench build). Same setup as power_cut_stress.py (hotspot, second PC adapter).
"""

import argparse
import base64
import json
import os
import random
import sys
import threading
import time
import urllib.error
import urllib.parse
import urllib.request

import power_cut_stress as pcs

ALT_BAUD = {"9600": "19200", "19200": "9600"}
TRIAL_PORT = "10111"
BAD_SETTINGS_LINES = ("could not read stored settings", "could not write settings", "could not update trial",
                      "is invalid; default in use")


def post(host, path, data, timeout=5.0):
    req = urllib.request.Request(f"http://{host}{path}", data=urllib.parse.urlencode(data).encode())
    password = os.environ.get("BRIDGE_PASSWORD", "")
    if password:
        req.add_header("Authorization", "Basic " + base64.b64encode(f"bridge:{password}".encode()).decode())
    try:
        with urllib.request.urlopen(req, timeout=timeout) as reply:
            return reply.status, reply.read().decode("utf-8", "replace")
    except urllib.error.HTTPError as exc:
        return exc.code, exc.read().decode("utf-8", "replace")


def items(settings: dict) -> dict:
    """key -> (value, origin); secret values are hidden, so only their origin counts."""
    return {i["key"]: (i["value"], i["origin"]) for i in settings["items"]}


class SettingsCuts:
    def __init__(self, args, uno, log=print):
        self.args, self.uno, self.log = args, uno, log
        self.rng = random.Random(args.seed)
        self.stress = pcs.Stress(args, uno, log=log)  # reuses wait_answer and the hotspot rejoin
        self.failures, self.rounds = [], []
        self.saved = set()

    # -- helpers -------------------------------------------------------
    def read(self):
        return pcs.get_status(self.args.host), pcs.get_settings(self.args.host)

    def cut(self, off_ms):
        self.uno.cycle(off_ms)
        self.stress.cycling = True
        while not self.uno.poll_restored():
            time.sleep(0.05)
        self.stress.cycling = False

    def back(self):
        if not self.stress.wait_answer():
            raise pcs.CheckFailed("bridge does not answer")
        time.sleep(self.args.settle)
        return self.read()

    def wait_restart(self, uptime_before):
        """After a save or restart request: wait until the bridge has started again."""
        end = time.monotonic() + self.args.boot_timeout
        while time.monotonic() < end:
            time.sleep(2)
            try:
                status = pcs.get_status(self.args.host)
                if status["uptime_s"] < uptime_before or status["uptime_s"] < 30:
                    time.sleep(self.args.settle)
                    return self.read()
            except (OSError, ValueError):
                if not self.stress.wait_answer():
                    break
        raise pcs.CheckFailed("bridge did not restart")

    def new_log_fails(self) -> list:
        fails = []
        for line in pcs.get_saved(self.args.host):
            if line in self.saved:
                continue
            self.saved.add(line)
            level, message = pcs.parse_saved(line)
            low = message.lower()
            reset = low.split("reset:", 1)[1].strip() if "start, firmware" in low and "reset:" in low else None
            if level == "E" or any(text in low for text in BAD_SETTINGS_LINES):
                fails.append(f"log: {line}")
            elif reset is not None and not reset.startswith(("power on", "brownout", "restart by the firmware")):
                fails.append(f"start after a {reset} reset: {line}")
        return fails

    def compare(self, settings, allowed: dict) -> list:
        """allowed: key -> set of acceptable values; all other items must equal the baseline."""
        now, fails = items(settings), []
        for key, (value, origin) in self.base.items():
            if key in allowed:
                if now.get(key, (None,))[0] not in allowed[key]:
                    fails.append(f"{key} = {now.get(key)}, expected one of {sorted(allowed[key])}")
            elif now.get(key) != (value, origin):
                fails.append(f"{key} changed: {(value, origin)} -> {now.get(key)}")
        if settings.get("format_mismatch"):
            fails.append("format_mismatch reported")
        return fails

    def record(self, kind, number, fails, **info):
        self.rounds.append({"kind": kind, "round": number, "fails": fails, **info})
        detail = ", ".join(f"{k} {v}" for k, v in info.items())
        self.log(f"{kind} {number}: {'PASS' if not fails else 'FAIL'} ({detail})" + "".join(f"\n    FAIL {f}" for f in fails))
        self.failures += [f"{kind} {number}: {f}" for f in fails]
        if fails and not self.args.keep_going:
            raise pcs.CheckFailed(fails[0])

    # -- part 1: cut during a save -------------------------------------
    def save_round(self, number):
        _, settings = self.read()
        old = items(settings)["b2"][0]
        new = ALT_BAUD[old]
        delay = round(self.rng.uniform(0, self.args.cut_max), 2)
        off_ms = int(round(self.rng.uniform(0.3, 2.0) * 10)) * 100
        reply = {}
        sender = threading.Thread(target=lambda: reply.update(r=self.try_post({"b2": new})), daemon=True)
        sender.start()
        time.sleep(delay)
        self.cut(off_ms)
        sender.join(6)
        status, settings = self.back()
        value = items(settings)["b2"][0]
        fails = self.compare(settings, {"b2": {old, new}, "p2": self.becker_presets}) + self.new_log_fails()
        if settings["trial"].get("active"):
            fails.append("trial active after a serial change")
        self.record("save", number, fails, delay_s=delay, off_ms=off_ms, reply=reply.get("r"),
                    stored="new" if value == new else "old", baud=value)

    def try_post(self, data):
        try:
            return post(self.args.host, "/api/settings", data)[0]
        except OSError as exc:
            return type(exc).__name__

    # -- part 2: cut during trial starts and the rollback ---------------
    def rollback_round(self, number):
        status, settings = self.read()
        code, body = post(self.args.host, "/api/settings", {"t0": TRIAL_PORT})
        if code != 200 or '"trial":true' not in body.replace(" ", ""):
            raise pcs.CheckFailed(f"trial save refused: HTTP {code} {body}")
        status, settings = self.wait_restart(status["uptime_s"])
        if not settings["trial"].get("active") or items(settings)["t0"][0] != TRIAL_PORT:
            raise pcs.CheckFailed(f"no trial after the save: {settings['trial']}, t0 {items(settings)['t0']}")
        cuts = []
        for _ in range(self.rng.randint(2, 4)):
            on_s = round(self.rng.uniform(0.2, 3.0), 2)
            off_ms = int(round(self.rng.uniform(0.3, 2.0) * 10)) * 100
            self.cut(off_ms)
            time.sleep(on_s)
            cuts.append((off_ms, on_s))
        status, settings = self.back()
        fails = self.compare(settings, {"t0": {"10110", TRIAL_PORT}}) + self.new_log_fails()
        state_after_cuts = settings["trial"].get("active")
        restarts = 0
        while settings["trial"].get("active") and restarts < 4 and not fails:
            restarts += 1
            post(self.args.host, "/api/restart", {})
            status, settings = self.wait_restart(status["uptime_s"])
            fails += self.compare(settings, {"t0": {"10110", TRIAL_PORT}}) + self.new_log_fails()
        if not fails:
            if settings["trial"].get("active"):
                fails.append(f"trial still active after {restarts} restarts")
            fails += self.compare(settings, {})  # rolled back: identical to the start
        self.record("rollback", number, fails, cuts=cuts, trial_after_cuts=state_after_cuts, restarts=restarts)

    # -- run -------------------------------------------------------------
    def run(self) -> bool:
        try:
            _, settings = self.read()
            if settings["trial"].get("active"):
                raise pcs.CheckFailed("a trial runs: keep or revert it on the settings page first")
            self.base = items(settings)
            self.becker_presets = {self.base["p2"][0], "custom"}  # an edited baud turns the preset into Custom
            self.saved = set(pcs.get_saved(self.args.host))
            self.log(f"baseline: {sum(o != 'default' for _, o in self.base.values())} changed settings, "
                     f"Becker baud {self.base['b2'][0]}, Zander port {self.base['t0'][0]}")
            if self.base["t0"][0] != "10110":
                raise pcs.CheckFailed("Zander TCP port is not 10110: the rollback part needs the default")
            for n in range(1, self.args.saves + 1):
                self.save_round(n)
            self.restore_becker(*self.read())
            for n in range(1, self.args.rollbacks + 1):
                self.rollback_round(n)
        except pcs.CheckFailed as exc:
            if str(exc) not in " ".join(self.failures):
                self.failures.append(str(exc))
        finally:
            self.stress.release()
            self.restore()
        return not self.failures

    def restore_becker(self, status, settings):
        """Becker preset, baud and frame back to the start values."""
        becker = ("p2", "b2", "f2")
        if any(items(settings)[k] != self.base[k] for k in becker):
            post(self.args.host, "/api/settings", {k: self.base[k][0] for k in becker})
            status, settings = self.wait_restart(status["uptime_s"])
        return status, settings

    def restore(self):
        """Set the Becker baud back; a trial left over by a stopped run is reverted by restarts."""
        try:
            status, settings = self.read()
            if settings["trial"].get("active"):
                self.log("a trial is still running: restarting until it is rolled back")
                for _ in range(4):
                    post(self.args.host, "/api/restart", {})
                    status, settings = self.wait_restart(status["uptime_s"])
                    if not settings["trial"].get("active"):
                        break
            if hasattr(self, "base"):
                status, settings = self.restore_becker(status, settings)
            if hasattr(self, "base"):
                left = self.compare(settings, {})
                self.log("settings as at the start" if not left else "NOT restored: " + "; ".join(left))
                if left:
                    self.failures.append("not restored: " + "; ".join(left))
        except (OSError, ValueError, pcs.CheckFailed) as exc:
            self.failures.append(f"restore failed: {exc}")
            self.log(f"WARNING: restore failed ({exc}); check the settings page")


def parse_args(argv=None):
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("host", nargs="?", default="10.10.10.10")
    p.add_argument("--uno", required=True, help="MoBench-Uno serial port, e.g. COM9")
    p.add_argument("--saves", type=int, default=10, help="cuts during a save (default 10)")
    p.add_argument("--rollbacks", type=int, default=2, help="trials cut during their starts (default 2)")
    p.add_argument("--cut-max", type=float, default=0.25, help="latest cut after the save request, s (default 0.25)")
    p.add_argument("--seed", type=int, default=None)
    p.add_argument("--settle", type=float, default=5)
    p.add_argument("--boot-timeout", type=float, default=90)
    p.add_argument("--wifi-interface", help="PC adapter on the hotspot, rejoined if the network is lost")
    p.add_argument("--keep-going", action="store_true")
    p.add_argument("--out", help="folder for the JSON result (outside the repository)")
    args = p.parse_args(argv)
    args.feed = False  # Stress.wait_answer needs these
    if args.wifi_interface and args.wifi_interface.strip().lower() == pcs.FORBIDDEN_INTERFACE.lower():
        p.error(f'refusing --wifi-interface "{pcs.FORBIDDEN_INTERFACE}": it is the home Wi-Fi')
    if args.out and os.path.realpath(args.out).startswith(str(pcs.REPOSITORY)):
        p.error("the result holds private data: choose a folder outside the repository")
    if not 0 < args.cut_max <= 5:
        p.error("--cut-max must be in (0, 5] s")
    if args.seed is None:
        args.seed = random.SystemRandom().randrange(1 << 31)
    return args


def main(argv=None) -> int:
    args = parse_args(argv)
    if pcs.UnoBench is None:
        sys.exit("MoBench-Uno repository not found beside this checkout")
    minutes = (args.saves * 25 + args.rollbacks * 150) / 60
    now = time.time()
    print(f"Start {time.strftime('%H:%M:%S')}, about {minutes:.0f} min, estimated end "
          f"{time.strftime('%H:%M:%S', time.localtime(now + minutes * 60))}, seed {args.seed}")
    with pcs.UnoBench(args.uno) as uno:
        test = SettingsCuts(args, uno)
        try:
            passed = test.run()
        except KeyboardInterrupt:
            test.failures.append("interrupted")
            passed = False
    stored = [r["stored"] for r in test.rounds if r["kind"] == "save"]
    summary = {"seed": args.seed, "saves": len(stored), "stored_new": stored.count("new"),
               "stored_old": stored.count("old"), "rollbacks": sum(r["kind"] == "rollback" for r in test.rounds),
               "result": "PASS" if passed else "FAIL", "failures": test.failures}
    print("\nSummary: " + json.dumps(summary))
    if args.out:
        os.makedirs(args.out, exist_ok=True)
        target = os.path.join(args.out, time.strftime("settings_power_cut_%Y%m%d_%H%M%S.json"))
        with open(target, "w", encoding="utf-8") as f:
            json.dump({**summary, "args": vars(args), "rounds": test.rounds}, f, indent=2)
        print(f"Result written to {target}")
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
