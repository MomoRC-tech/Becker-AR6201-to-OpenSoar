# PROTOTYPE, throwaway (WP11): synthetic records with hidden faults -> minutes.csv, events.csv
import csv, math, random
random.seed(11)
FMT, FW = 1, "0.6.0-proto"
MIN_COLS = ("fmt fw start minute utc v_min v_mean v_max low_s chip_c stations rssi_dbm apps_zander apps_flarm "
            "apps_becker apps_supply zander_bytes flarm_bytes becker_bytes uart_err_zander uart_err_flarm "
            "uart_err_becker heap_min_kb gps_fix lat lon alt_m speed_kmh").split()
EV_COLS = "fmt fw start minute second utc type value1 value2".split()
minutes, events = [], []
LAT0, LON0 = 45.0000, 5.0000   # invented location

def clock(t):  # t = minutes after 10:00 UTC
    return f"2026-06-14T{10 + t // 60:02d}:{t % 60:02d}:00Z"

def ev(start, minute, t, kind, a="", b="", sec=0):
    events.append(dict(zip(EV_COLS, [FMT, FW, start, minute, sec, clock(t), kind, a, b])))

lat, lon = LAT0, LON0
FLIGHTS = [(25, 120), (160, 290)]   # airborne [from, to) in minutes after 10:00
BROWNOUT = 232                       # the bridge restarts here
for t in range(0, 320):
    start = 1 if t < BROWNOUT else 2
    minute = t if start == 1 else t - BROWNOUT
    fl = next((f for f in FLIGHTS if f[0] <= t < f[1]), None)
    alt, spd = 410, 0
    if fl:
        p = (t - fl[0]) / (fl[1] - fl[0])
        alt = int(410 + 1500 * math.sin(math.pi * p) + 180 * math.sin(t / 3.1))
        spd = int(105 + 30 * math.sin(t / 4.7) + random.uniform(-8, 8))
        head = t / 14.0
        lat += math.cos(head) * spd / 60 / 111.0
        lon += math.sin(head) * spd / 60 / 78.0
    v = 12.9 - t * 0.0042 + random.uniform(-0.03, 0.03)
    vmin = v - 0.1
    if BROWNOUT - 6 <= t < BROWNOUT:
        vmin = 10.9 - (t - (BROWNOUT - 6)) * 0.28; v -= 0.7
    if t >= BROWNOUT:
        v += 0.1; vmin = v - 0.15
    r = dict(zip(MIN_COLS, [FMT, FW, start, minute, clock(t), round(vmin, 1), round(v, 1), round(v + 0.1, 1),
        60 if vmin < 11.5 and v < 11.9 else (20 if vmin < 11.5 else 0), int(36 + 12 * math.sin(math.pi * t / 320)),
        1, -52 + random.randint(-5, 4), 1, 1, 1, 1,
        random.randint(41000, 43000), random.randint(21000, 24000), random.randint(60, 140), 0, 0, 0,
        78 + random.randint(-3, 3), 1, round(lat, 4), round(lon, 4), alt, spd]))
    if 55 <= t < 59:     # phone drops off Wi-Fi
        r.update(stations=0, rssi_dbm="", apps_zander=0, apps_flarm=0, apps_becker=0, apps_supply=0)
    if t in (53, 54): r["rssi_dbm"] = -86
    if 190 <= t < 196:   # Zander goes silent
        r["zander_bytes"] = 0
    if 262 <= t < 265:   # memory runs short
        r["heap_min_kb"] = 15 + t - 262
    if t >= 300:         # phone gone after landing, one session stays open
        r.update(stations=0, rssi_dbm="", apps_zander=1, apps_flarm=0, apps_becker=0, apps_supply=0)
    if t == 0 or t == BROWNOUT:
        r.update(gps_fix=0, lat="", lon="", alt_m="", speed_kmh="")
    minutes.append(r)

ev(1, 0, 0, "start", "power on")
ev(2, 0, BROWNOUT, "start", "brownout")
# radio: active, standby as reported by the radio
for t, a, s in [(2, "123.500", "122.805"), (23, "122.805", "123.500"), (48, "130.125", "122.805"),
                (101, "122.805", "130.125"), (158, "122.805", "123.500"), (205, "123.155", "122.805"),
                (233, "123.155", "122.805"), (281, "122.805", "123.155")]:
    st = 1 if t < BROWNOUT else 2
    ev(st, t if st == 1 else t - BROWNOUT, t, "radio", a, s, sec=random.randint(0, 59))
ev(1, 77, 77, "flarm_alarm", "2", "", sec=14)
minutes_sorted = minutes
events.sort(key=lambda e: e["utc"])
for name, cols, rows in (("minutes.csv", MIN_COLS, minutes_sorted), ("events.csv", EV_COLS, events)):
    with open(name, "w", newline="") as f:
        w = csv.DictWriter(f, cols); w.writeheader(); w.writerows(rows)
print(len(minutes), "minute records,", len(events), "events")
