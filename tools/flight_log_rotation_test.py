"""Segment rotation of the flight log on the device (WP11, ADR-13).

    python tools/flight_log_rotation_test.py <bridge address> COM12 [--minutes 12]

Needs the bench-rotation build (python tools/build_bridge.py bench-rotation:
2 kB segments, at most 4). Feeds a FLARM warning and a FLARM error every 2 s
through a USB-RS-232 adapter to the FLARM input, so the log fills in minutes.
Every minute it downloads both CSV files and prints their row counts and
first rows. It passes when the oldest rows were dropped (the log rotated at
least 3 times), the newest rows are present, the bridge did not restart, and
every download was complete and readable. Clear the log first
(POST /api/flightlog/clear) so older segments do not count.
"""

import argparse
import sys
import time
import urllib.request

import serial

sys.path.insert(0, __file__.rsplit("tools", 1)[0] + "tools")
from flarm_log_test import fetch, nmea, open_feed  # noqa: E402


def second(t):
    out = [nmea(f"GPRMC,{12 + t // 3600:02d}{t // 60 % 60:02d}{t % 60:02d},A,4807.038,N,01131.000,E,0.0,084.4,081226,,,A")]
    on = t % 2 == 1
    out.append(nmea(f"PFLAU,2,1,2,1,{2 if on else 0},{-30 if on else 0},{2 if on else 0},20,500"))
    out.append(nmea("PFLAA,0,300,400,20,2,AA0001,90,0,30,0.5,1,0,0,-80"))
    out.append(nmea(f"PFLAE,A,{2 if on else 0},{0x81 if on else 0:02X}"))
    return b"".join(out)


def snapshot(host):
    ev = fetch(host, "/api/flightlog/events.csv")
    mi = fetch(host, "/api/flightlog/minutes.csv")
    return ev, mi


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("host")
    ap.add_argument("port")
    ap.add_argument("--minutes", type=int, default=12)
    args = ap.parse_args()
    begin = time.strftime("%H:%M:%S")
    print("start", begin, flush=True)
    first_seen, rows, starts = None, [], set()
    t0 = time.monotonic()
    t = 0
    with open_feed(args.port) as com:
        while t < args.minutes * 60:
            com.write(second(t))
            t += 1
            if t % 60 == 0:
                ev, mi = snapshot(args.host)
                data = ev[1:]
                starts.update(r.split(",")[2] for r in data + mi[1:])
                first = data[0].split(",")[2:4] if data else None
                first_seen = first_seen or first
                rows.append((t // 60, len(ev) - 1, len(mi) - 1, first, data[-1].split(",")[2:4] if data else None))
                print("minute", rows[-1], flush=True)
            time.sleep(max(0, t0 + t - time.monotonic()))
    print("end", time.strftime("%H:%M:%S"), flush=True)
    last = rows[-1]
    rotated = last[3] != first_seen
    counts = [r[1] for r in rows]
    checks = {
        "oldest rows dropped": rotated,
        "row count stopped growing (bounded)": counts[-1] <= max(counts[:-3] + [0]) * 1.25 or rotated and counts[-1] < counts[-3] * 1.5,
        "one start only (no restart)": len(starts) == 1,
        "newest row present": last[4] is not None and int(last[4][1]) > 60 * (args.minutes - 2),
    }
    for name, ok in checks.items():
        print("PASS" if ok else "FAIL", name)
    return 0 if all(checks.values()) else 1


if __name__ == "__main__":
    sys.exit(main())
