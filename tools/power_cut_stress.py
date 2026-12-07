"""Random short power cuts on the bench bridge, then check it comes up clean.

    python tools/power_cut_stress.py --uno COM9
    python tools/power_cut_stress.py 10.10.10.10 --uno COM9 --seed 42 --out D:/private/stress
    python tools/power_cut_stress.py --uno COM9 --wifi-interface "WiFi 2"
    python tools/power_cut_stress.py --uno COM9 --feed

Cuts the bridge supply through MoBench-Uno relay 1 in random groups (random off
and on times), and after each group checks that the bridge answers, keeps its
firmware and settings, restarted only as often as it was cut, logged no errors
and still receives data on the ports that were fed. --feed sends a synthetic
GPRMC sentence once per second through the MoBench-Uno RS-232 feed (port 1),
finds the bridge port it arrives on and fails if none does, so the data check
does not depend on how the bench is wired. The same --seed replays the
same cut sequence. It needs pyserial and the MoBench-Uno repository
(MomoRC-tech/test-equipment--arduino-uno-esp32) checked out beside this one.

Bench setup: assembled bridge in hotspot mode, the PC's second adapter on the
hotspot (--wifi-interface rejoins it if the PC loses the network; never the
home Wi-Fi). Test runs are capped at 30 minutes. A failed check stops the run
and leaves the bridge powered; --keep-going continues. --out writes a JSON with
all cuts and checks into a new timestamped file there (outside the repository).
"""

import argparse
import json
from pathlib import Path
import random
import subprocess
import sys
import time
import urllib.request

MOBENCH = "test-equipment--arduino-uno-esp32"
for folder in Path(__file__).resolve().parents:  # beside this checkout, also seen from a worktree
    if (folder / MOBENCH / "tools" / "uno_bench.py").is_file():
        sys.path.append(str(folder / MOBENCH / "tools"))
        break
try:
    from uno_bench import UnoBench
except ModuleNotFoundError:
    UnoBench = None

REPOSITORY = Path(__file__).resolve().parents[1]
MAX_MINUTES = 30
HOTSPOT_SSID = "WiFi-BridgeTom"
FORBIDDEN_INTERFACE = "WiFi 4"  # the home Wi-Fi stays online


class CheckFailed(Exception):
    pass


def nmea(body: str) -> bytes:
    checksum = 0
    for char in body.encode("ascii"):
        checksum ^= char
    return f"${body}*{checksum:02X}\r\n".encode("ascii")


def feed_sentence() -> bytes:
    """Synthetic, void GPRMC with the current UTC time; changes every second."""
    now = time.gmtime()
    return nmea(f"GPRMC,{time.strftime('%H%M%S', now)},V,,,,,,,{time.strftime('%d%m%y', now)},,,N")


def http_get(host: str, path: str, timeout: float = 5.0) -> str:
    with urllib.request.urlopen(f"http://{host}{path}", timeout=timeout) as reply:
        return reply.read().decode("utf-8", "replace")


def get_status(host: str) -> dict:
    return json.loads(http_get(host, "/api/status"))


def get_settings(host: str) -> dict:
    return json.loads(http_get(host, "/api/settings"))


def get_saved(host: str) -> list:
    """Saved log lines without the '# used ...' header."""
    return [line for line in http_get(host, "/api/saved").splitlines() if line.strip() and not line.startswith("#")]


def port_key(index: int, port: dict):
    return port.get("name", port.get("tcp_port", index))


def port_bytes(status: dict) -> dict:
    return {port_key(i, p): p.get("bytes_from_device", 0) for i, p in enumerate(status.get("ports", []))}


def port_errors(status: dict) -> dict:
    return {port_key(i, p): p.get("uart_errors", 0) for i, p in enumerate(status.get("ports", []))}


def diff_keys(a, b, prefix="") -> list:
    """Paths whose values differ between two JSON objects."""
    if isinstance(a, dict) and isinstance(b, dict):
        out = []
        for key in sorted(set(a) | set(b), key=str):
            out += diff_keys(a.get(key), b.get(key), f"{prefix}{key}.")
        return out
    if isinstance(a, list) and isinstance(b, list) and len(a) == len(b):
        out = []
        for i, (x, y) in enumerate(zip(a, b)):
            out += diff_keys(x, y, f"{prefix}{i}.")
        return out
    return [] if a == b else [prefix.rstrip(".")]


def parse_saved(line: str):
    """(level, message) of a saved line: start_no, ?, ms, level, source, message (tab separated)."""
    parts = line.split("\t")
    if len(parts) < 5:
        return "", line
    return parts[3].strip().upper(), " ".join(p.strip() for p in parts[4:])


def plan_group(rng: random.Random, args) -> list:
    """[(off_ms, on_s)] for one group; the last cut has on_s 0."""
    cuts = rng.randint(args.group_min, args.group_max)
    plan = []
    for n in range(cuts):
        off_ms = int(round(rng.uniform(args.off_min, args.off_max) * 10)) * 100
        on_s = rng.uniform(args.on_min, args.on_max) if n < cuts - 1 else 0.0
        plan.append((max(100, off_ms), on_s))
    return plan


class Stress:
    def __init__(self, args, uno, sleep=time.sleep, clock=time.monotonic, log=print):
        self.args, self.uno, self.sleep, self.clock, self.log = args, uno, sleep, clock, log
        self.rng = random.Random(args.seed)
        self.cuts, self.groups = [], []
        self.failures = []
        self.cycling = False

    # -- bridge access -------------------------------------------------
    def baseline(self):
        host = self.args.host
        self.status0 = get_status(host)
        self.settings0 = get_settings(host)
        self.saved0 = set(get_saved(host))
        before = port_bytes(self.status0)
        self.wait(3)
        after = port_bytes(get_status(host))
        self.fed = sorted((k for k in after if after[k] > before.get(k, 0)), key=str)
        if self.args.feed and not self.fed:
            raise CheckFailed("--feed: no bridge port receives the MoBench-Uno feed; check the RS-232 lead")
        self.starts = self.status0["lifetime"]["starts"]
        self.errors = port_errors(self.status0)
        self.log(f"baseline: firmware {self.status0.get('firmware')}, starts {self.starts}, fed ports {self.fed}")

    def wait(self, seconds: float):
        """Sleep; with --feed, send one sentence per second meanwhile."""
        if not self.args.feed:
            self.sleep(seconds)
            return
        end = self.clock() + seconds
        while (left := end - self.clock()) > 0:
            self.uno.write(feed_sentence())
            self.sleep(min(1.0, left))

    def wait_answer(self) -> bool:
        start, rejoined = self.clock(), False
        while self.clock() - start <= self.args.boot_timeout:
            try:
                get_status(self.args.host)
                return True
            except (OSError, ValueError):
                pass
            if not rejoined and self.args.wifi_interface and self.clock() - start > 20:
                rejoined = True
                self.log("no answer after 20 s: rejoining the hotspot")
                subprocess.run(["netsh", "wlan", "connect", f"name={HOTSPOT_SSID}",
                                f"interface={self.args.wifi_interface}"], check=False)
            self.sleep(1)
        return False

    # -- one group -----------------------------------------------------
    def run_group(self, number: int) -> dict:
        plan = plan_group(self.rng, self.args)
        for off_ms, on_s in plan:
            self.uno.cycle(off_ms)
            self.cycling = True
            while not self.uno.poll_restored():
                self.sleep(0.05)
            self.cycling = False
            self.cuts.append({"time": time.strftime("%H:%M:%S"), "off_ms": off_ms, "on_s": round(on_s, 2)})
            self.log(f"  cut {time.strftime('%H:%M:%S')} off {off_ms} ms, then on {on_s:.1f} s")
            if on_s:
                self.wait(on_s)
        fails, notes = self.check(len(plan))
        group = {"group": number, "cuts": len(plan), "fails": fails, "notes": notes}
        self.groups.append(group)
        self.log(f"group {number}: {len(plan)} cuts, {'PASS' if not fails else 'FAIL'}"
                 + "".join(f"\n    FAIL {f}" for f in fails) + "".join(f"\n    note {n}" for n in notes))
        return group

    def check(self, cuts: int):
        host, fails, notes = self.args.host, [], []
        if not self.wait_answer():
            return ["bridge does not answer"], notes
        self.wait(self.args.settle)
        try:
            status = get_status(host)
            settings = get_settings(host)
            saved = get_saved(host)
        except (OSError, ValueError) as exc:
            return [f"bridge stopped answering: {exc}"], notes
        if status.get("firmware") != self.status0.get("firmware"):
            fails.append(f"firmware changed: {self.status0.get('firmware')} -> {status.get('firmware')}")
        if changed := diff_keys(self.settings0, settings):
            fails.append("settings changed: " + ", ".join(changed))
        starts = status["lifetime"]["starts"]
        delta = starts - self.starts
        self.starts = starts
        if delta < 1:
            fails.append(f"starts delta {delta}: no restart counted for {cuts} cuts")
        elif delta > cuts:
            fails.append(f"starts delta {delta} exceeds {cuts} cuts: unexpected restart")
        else:
            notes.append(f"starts delta {delta} for {cuts} cuts")
        for line in saved:
            if line in self.saved0:
                continue
            self.saved0.add(line)
            level, message = parse_saved(line)
            low = message.lower()
            reset = low.split("reset:", 1)[1].strip() if "start, firmware" in low and "reset:" in low else None
            if level == "E":
                fails.append(f"error log line: {line}")
            elif reset is not None and not reset.startswith(("power on", "brownout")):
                # a crash, watchdog or firmware restart is not caused by the cut itself
                fails.append(f"start after a {reset} reset: {line}")
            elif reset is not None and reset.startswith("brownout"):
                notes.append(f"brownout reset (short cut, supply still falling): {line}")
            elif level == "W":
                notes.append(f"warning: {line}")
        if self.fed:
            before = port_bytes(status)
            self.wait(3)
            try:
                after_status = get_status(host)
            except (OSError, ValueError) as exc:
                fails.append(f"bridge stopped answering: {exc}")
                return fails, notes
            after = port_bytes(after_status)
            for key in self.fed:
                if after.get(key, 0) <= before.get(key, 0):
                    fails.append(f"port {key} no longer receives data")
            status = after_status
        errors = port_errors(status)
        for key, count in errors.items():
            if count > self.errors.get(key, 0):
                notes.append(f"uart_errors port {key}: {self.errors.get(key, 0)} -> {count}")
        self.errors = errors
        return fails, notes

    # -- whole run -----------------------------------------------------
    def run(self) -> bool:
        end = self.clock() + self.args.minutes * 60
        try:
            try:
                self.baseline()
            except CheckFailed as exc:
                self.failures.append(str(exc))
                return False
            number = 0
            while self.clock() < end:
                number += 1
                group = self.run_group(number)
                if group["fails"]:
                    self.failures += [f"group {number}: {f}" for f in group["fails"]]
                    if not self.args.keep_going:
                        break
            return not self.failures
        finally:
            self.release()

    def release(self):
        try:
            if self.cycling:
                while not self.uno.poll_restored():
                    self.sleep(0.05)
                self.cycling = False
            self.uno.relay(False)
        except Exception as exc:  # report, never hide the original error
            self.log(f"WARNING: could not release the relay: {exc}")

    def summary(self, passed: bool) -> dict:
        offs = [c["off_ms"] for c in self.cuts]
        ons = [c["on_s"] for c in self.cuts if c["on_s"]]
        return {"seed": self.args.seed, "groups": len(self.groups), "cuts": len(self.cuts),
                "off_ms_range": [min(offs), max(offs)] if offs else None,
                "on_s_range": [min(ons), max(ons)] if ons else None,
                "result": "PASS" if passed else "FAIL", "failures": self.failures}


def parse_args(argv=None):
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("host", nargs="?", default="10.10.10.10")
    p.add_argument("--uno", required=True, help="MoBench-Uno serial port, e.g. COM9")
    p.add_argument("--minutes", type=float, default=5, help=f"run time in minutes (default 5, about 25 cuts), at most {MAX_MINUTES}")
    p.add_argument("--seed", type=int, default=None)
    p.add_argument("--off-min", type=float, default=0.1)
    p.add_argument("--off-max", type=float, default=5)
    p.add_argument("--on-min", type=float, default=0.5)
    p.add_argument("--on-max", type=float, default=8)
    p.add_argument("--group-min", type=int, default=3)
    p.add_argument("--group-max", type=int, default=6)
    p.add_argument("--settle", type=float, default=10)
    p.add_argument("--boot-timeout", type=float, default=90)
    p.add_argument("--out", help="folder for the JSON result (outside the repository)")
    p.add_argument("--wifi-interface", help="PC adapter on the hotspot, rejoined if the network is lost")
    p.add_argument("--keep-going", action="store_true", help="continue after a failed group")
    p.add_argument("--feed", action="store_true",
                   help="send a test sentence through MoBench-Uno port 1 and require it to arrive")
    args = p.parse_args(argv)
    if args.minutes > MAX_MINUTES:
        p.error(f"--minutes above {MAX_MINUTES}: test runs are capped at {MAX_MINUTES} minutes")
    if args.minutes <= 0:
        p.error("--minutes must be positive")
    if args.wifi_interface and args.wifi_interface.strip().lower() == FORBIDDEN_INTERFACE.lower():
        p.error(f'refusing --wifi-interface "{FORBIDDEN_INTERFACE}": it is the home Wi-Fi')
    if not 0.1 <= args.off_min <= args.off_max <= 60:
        p.error("off times must satisfy 0.1 <= --off-min <= --off-max <= 60 s")
    if not 0 <= args.on_min <= args.on_max:
        p.error("on times must satisfy 0 <= --on-min <= --on-max")
    if not 1 <= args.group_min <= args.group_max:
        p.error("group sizes must satisfy 1 <= --group-min <= --group-max")
    if args.out and Path(args.out).resolve().is_relative_to(REPOSITORY):
        p.error("the result holds private data: choose a folder outside the repository")
    if args.seed is None:
        args.seed = random.SystemRandom().randrange(1 << 31)
    return args


def main(argv=None) -> int:
    args = parse_args(argv)
    if UnoBench is None:
        sys.exit(f"MoBench-Uno repository ({MOBENCH}) not found beside this checkout, or uno_bench import failed")
    now = time.time()
    print(f"Start {time.strftime('%H:%M:%S', time.localtime(now))}, planned {args.minutes:g} min, "
          f"estimated end {time.strftime('%H:%M:%S', time.localtime(now + args.minutes * 60))}, seed {args.seed}")
    with UnoBench(args.uno) as uno:
        stress = Stress(args, uno)
        try:
            passed = stress.run()
        except KeyboardInterrupt:
            stress.failures.append("interrupted")
            passed = False
        except Exception as exc:
            stress.failures.append(f"error: {exc!r}")
            passed = False
    summary = stress.summary(passed)
    print("\nSummary: " + json.dumps(summary))
    print(summary["result"])
    if args.out:
        folder = Path(args.out)
        folder.mkdir(parents=True, exist_ok=True)
        target = folder / time.strftime("power_cut_stress_%Y%m%d_%H%M%S.json")
        target.write_text(json.dumps({**summary, "args": vars(args), "cut_list": stress.cuts,
                                      "group_list": stress.groups}, indent=2), encoding="utf-8")
        print(f"Result written to {target}")
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
