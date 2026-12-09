"""Bench check of the flight log's FLARM values (WP11 increment 3, ADR-13).

    python tools/flarm_log_test.py <bridge address> COM4 [--seconds 190]

Feeds synthetic FLARM and GPS sentences at 19,200 baud to the bridge's FLARM
input through a USB-RS-232 adapter, then downloads the log and checks the rows
of the run (fake date 2026-12-08, 12:00 UTC). Timeline, in seconds from start:
    0-99    flying at 55 kn; two aircraft with track at 500 m and 1,500 m,
            two flagged "no track" (one at 50 m, one at 3,000 m from 20 s)
    5       FLARM version     10  FLARM error, severity 2
    40-45   warning level 2   46-48  warning level 3 (both with details)
    60-62   warning level 2 from the flagged aircraft (time and level only)
    70-72   level 1 aircraft alarm (one event, with details)
    75, 77  level 1 traffic advisory (AlarmType 4; one event, the second is within 10 s)
    80-99   Alert Zone (AlarmType 0x12): level 1 for 4 s, 0 for 12 s, twice (one event)
    100-    standing still: landing after 30 s, with the no-track count of 2
The sentences are synthetic; nothing is sent to the bridge but the feed.
"""

import argparse
import sys
import time
import urllib.request

import serial


def nmea(body):
    crc = 0
    for ch in body:
        crc ^= ord(ch)
    return f"${body}*{crc:02X}\r\n".encode()


def second(t):
    speed = 55.0 if t < 100 else 0.0
    hh, mm, ss = 12, t // 60, t % 60
    out = [nmea(f"GPRMC,{hh:02d}{mm:02d}{ss:02d},A,4807.038,N,01131.000,E,{speed:.1f},084.4,081226,,,A")]
    if t == 5:
        out.append(nmea("PFLAV,A,2.00,7.13,obs1"))
    if t == 10:
        out.append(nmea("PFLAE,A,2,81,Firmware expired"))
    level, bearing, vert, dist, kind = 0, 0, 0, 0, 2
    if 40 <= t <= 45:
        level, bearing, vert, dist = 2, -30, 20, 500
    elif 46 <= t <= 48:
        level, bearing, vert, dist = 3, -30, 20, 300
    elif 60 <= t <= 62:
        level, bearing, vert, dist = 2, 10, 0, 50
    elif 70 <= t <= 72:
        level, bearing, vert, dist = 1, 20, 10, 800
    elif t in (75, 77):
        level, bearing, vert, dist, kind = 1, 45, 100, 1200, 4
    elif 80 <= t <= 99 and (t - 80) % 16 < 4:
        level, kind = 1, 0x12  # Alert Zone: no bearing, vertical or distance
    out.append(nmea(f"PFLAU,4,1,2,1,{level},{bearing},{kind:X},{vert},{dist}"))
    flagged_alarm = 2 if 60 <= t <= 62 else 0
    aircraft = [(0, 300, 400, 20, "AA0001", 0), (0, 1500, 0, -100, "BB0002", 0),
                (flagged_alarm, 50, 0, 0, "CC0003", 1)]
    if t >= 20:
        aircraft.append((0, 0, 3000, 0, "DD0004", 1))
    if level and kind == 2 and not flagged_alarm:
        aircraft[0] = (level, 300, 400, 20, "AA0001", 0)
    for alarm, n, e, v, ident, flag in aircraft:
        out.append(nmea(f"PFLAA,{alarm},{n},{e},{v},2,{ident},90,0,30,0.5,1,{flag},0,-80"))
    return b"".join(out)


def open_feed(name):
    """19,200 8N1; some CH340 adapters only accept it after opening at 9600 (as bridge_acceptance_test.py does)."""
    try:
        return serial.Serial(name, 19200, timeout=1)
    except OSError as error:
        if "Cannot configure port" not in str(error):
            raise
        com = serial.Serial(baudrate=9600, timeout=1)
        com.port = name
        com.dtr = False
        com.rts = False
        com.open()
        com.baudrate = 19200
        return com


def fetch(host, path):
    with urllib.request.urlopen(f"http://{host}{path}", timeout=60) as r:
        return r.read().decode().splitlines()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("host")
    ap.add_argument("port")
    ap.add_argument("--seconds", type=int, default=190)
    args = ap.parse_args()
    start = time.monotonic()
    print("start", time.strftime("%H:%M:%S"), flush=True)
    with open_feed(args.port) as com:
        for t in range(args.seconds):
            com.write(second(t))
            time.sleep(max(0, start + t + 1 - time.monotonic()))
    print("end", time.strftime("%H:%M:%S"), flush=True)
    time.sleep(3)

    events = [r for r in fetch(args.host, "/api/flightlog/events.csv") if ",2026-12-08T12:" in r]
    minutes = [r for r in fetch(args.host, "/api/flightlog/minutes.csv") if ",2026-12-08T12:" in r]
    kinds = [r.split(",")[5:7] for r in events]
    print("events:")
    for k in kinds:
        print("  ", k)
    print("minutes:")
    for r in minutes:
        print("  ", ",".join(r.split(",")[-8:]))

    def has(name, detail=None):
        return any(k[0] == name and (detail is None or k[1] == detail) for k in kinds)

    checks = {
        "version": has("flarm_version", "2.00/7.13/obs1"),
        "error": has("flarm_error", "severity 2 code 0x81"),
        "warning 2 with detail": any(k[0] == "warning" and k[1].startswith("level 2 type 2 bearing -30") for k in kinds),
        "warning 3 with detail": any(k[0] == "warning" and k[1].startswith("level 3 type 2") for k in kinds),
        "warning no track, level only": has("warning", "level 2"),
        "warning level 1 aircraft with detail": has("warning", "level 1 type 2 bearing 20 deg dist 800 m dv 10 m"),
        "warning level 1 advisory once": [k[1] for k in kinds if k[0] == "warning" and "type 4" in k[1]]
        == ["level 1 type 4 advisory bearing 45 deg dist 1200 m dv 100 m"],
        "warning level 1 zone once": [k[1] for k in kinds if k[0] == "warning" and "zone" in k[1]]
        == ["level 1 type 0x12 zone"],
        "takeoff": has("takeoff"),
        "landing": has("landing"),
        "no track count 2": has("no_track", "count 2"),
        "minute values": any(r.split(",")[-8:] == ["1", "2", "1", "4", "500", "20", "1", "1500"] for r in minutes),
    }
    for name, ok in checks.items():
        print("PASS" if ok else "FAIL", name)
    return 0 if all(checks.values()) else 1


if __name__ == "__main__":
    sys.exit(main())
