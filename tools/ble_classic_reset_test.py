"""Reset test for the option B test image (firmware/ble_classic_test, B.7).

Resets the board on a fixed interval and measures, per reset, when NAV (BLE, subscribed)
and RADIO (Classic SPP) are back, plus start-up crashes and the lowest free heap.
The phone with stock OpenSoar (NAV and RADIO entries) must stay in range.

Reset kinds, alternating by default:
  en       EN pulse over the USB serial RTS line: the board sees a power-on reset and runs
           the 30 s Wi-Fi window first, then restarts into Bluetooth
  restart  RESTART command on USB serial: software restart, straight into Bluetooth

Times are taken from the board's own log ("<seconds since power-on> <event>"):
  en       NAV/RADIO time = seconds since the EN pulse (power-on)
  restart  NAV/RADIO time = seconds since the Bluetooth boot

The raw serial log contains addresses: it is written to --log (default under build/,
which is not committed). Only the summary goes into sources.md.

Usage: python tools/ble_classic_reset_test.py COM3 --minutes 60 --interval 240
Needs pyserial.
"""
import argparse
import re
import time

import serial

EVENT = re.compile(r"^(\d+) (.*)$")
STATUS = re.compile(r"STATUS .* heap=(\d+)/(\d+)/(\d+)")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("port")
    ap.add_argument("--minutes", type=float, default=60)
    ap.add_argument("--interval", type=float, default=240, help="seconds between resets")
    ap.add_argument("--kinds", default="en,restart", help="comma list, used in turn")
    ap.add_argument("--log", default="build/ble_classic_reset_test.log")
    a = ap.parse_args()
    kinds = a.kinds.split(",")

    s = serial.Serial(None, 115200, timeout=0.2)
    s.port = a.port
    s.dtr = False  # set before opening, so opening the port does not reset the board
    s.rts = False
    s.open()
    log = open(a.log, "a", encoding="utf-8", errors="replace")
    end = time.time() + a.minutes * 60
    cycles = []
    n = 0
    buf = b""

    def read_lines(until):
        nonlocal buf
        out = []
        while time.time() < until:
            chunk = s.read(512)
            if not chunk:
                continue
            buf += chunk
            while b"\n" in buf:
                line, buf = buf.split(b"\n", 1)
                text = line.decode("utf-8", "replace").rstrip("\r")
                log.write(f"{time.strftime('%H:%M:%S')} {text}\n")
                log.flush()
                out.append(text)
        return out

    while time.time() < end:
        kind = kinds[n % len(kinds)]
        n += 1
        if kind == "en":
            s.rts = True  # EN low
            time.sleep(0.2)
            s.rts = False
        else:
            s.write(b"RESTART\n")
        t0 = time.time()
        lines = read_lines(min(end, t0 + a.interval - 3))
        s.write(b"STATUS\n")
        lines += read_lines(time.time() + 2)

        c = {"n": n, "kind": kind, "boots": [], "bt_boot": None, "nav": None, "radio": None,
             "crash": 0, "heapmin": None, "block": None, "window": False}
        for text in lines:
            if "Guru Meditation" in text or "assert failed" in text or "abort()" in text:
                c["crash"] += 1
            m = STATUS.search(text)
            if m:
                c["heapmin"], c["block"] = int(m.group(2)), int(m.group(3))
                continue
            m = EVENT.match(text)
            if not m:
                continue
            t, ev = int(m.group(1)), m.group(2)
            if ev.startswith("boot "):
                c["boots"].append(ev)
            elif ev.startswith("start window"):
                c["window"] = True
            elif ev.startswith("bluetooth boot") and c["bt_boot"] is None:
                c["bt_boot"] = t
            elif ev == "NAV subscribe 1" and c["nav"] is None:
                c["nav"] = t
            elif ev.startswith("RADIO connect") and c["radio"] is None:
                c["radio"] = t
        base = 0 if kind == "en" else (c["bt_boot"] or 0)
        nav = None if c["nav"] is None else c["nav"] - base
        radio = None if c["radio"] is None else c["radio"] - base
        cycles.append((c, nav, radio))
        print(f"#{n} {kind:7} window={int(c['window'])} boots={len(c['boots'])} crash={c['crash']} "
              f"nav={nav}s radio={radio}s heapmin={c['heapmin']}kB block={c['block']}kB", flush=True)

    print("\nSummary")
    for kind in kinds:
        rows = [(c, nv, rd) for c, nv, rd in cycles if c["kind"] == kind]
        if not rows:
            continue
        navs = [nv for _, nv, _ in rows if nv is not None]
        radios = [rd for _, _, rd in rows if rd is not None]
        heaps = [c["heapmin"] for c, _, _ in rows if c["heapmin"] is not None]
        print(f"{kind}: {len(rows)} resets, NAV back {len(navs)}/{len(rows)} "
              f"({min(navs, default='-')}-{max(navs, default='-')} s), RADIO back {len(radios)}/{len(rows)} "
              f"({min(radios, default='-')}-{max(radios, default='-')} s), crashes {sum(c['crash'] for c, _, _ in rows)}, "
              f"lowest heap {min(heaps, default='-')} kB")


if __name__ == "__main__":
    main()
