# PROTOTYPE, throwaway (WP11): invented FLARM encounters, no IDs -> encounters.csv, replays.json
import csv, json, math, random
random.seed(7)
TYPES = {"glider": 0.7, "tow plane": 0.1, "paraglider": 0.1, "powered": 0.1}
COLS = "flight enc closest_utc seconds type h_dist_m v_diff_m clock closing_kmh speed_diff_kmh other_climb_ms alarm circling_both".split()
rows, replays = [], {}
def utc(m, s): return f"2026-06-14T{10 + m // 60:02d}:{m % 60:02d}:{s:02d}Z"
for flight, (a, b) in enumerate([(25, 120), (160, 290)], 1):
    n = 14 if flight == 1 else 19
    for e in range(1, n + 1):
        m = random.randint(a + 3, b - 3)
        t = random.choices(list(TYPES), TYPES.values())[0]
        d = int(math.exp(random.uniform(math.log(250), math.log(1500))))
        v = random.randint(-280, 280)
        circ = t == "glider" and random.random() < 0.45
        if circ: d, v = random.randint(150, 600), random.randint(-120, 120)
        rows.append([flight, e, utc(m, random.randint(0, 59)), random.randint(20, 400) if circ else random.randint(8, 60), t, d, v,
                     random.randint(1, 12), random.randint(5, 60) if circ else random.randint(40, 220),
                     random.randint(-30, 30), round(random.uniform(-2, 3.5) if circ else random.uniform(-2, 1), 1), 0, int(circ)])
rows.sort(key=lambda r: (r[0], r[2]))
for f in (1, 2):
    for i, r in enumerate([r for r in rows if r[0] == f], 1): r[1] = i
# two close calls with a 1 Hz relative trace (nose up, metres right/ahead/above)
def close(flight, m, s, typ, d, v, clk, alarm, sx, sy, vx, vy, dv):
    r = [flight, 0, utc(m, s), 34, typ, d, v, clk, int(math.hypot(vx, vy) * 3.6), 12, -0.6, alarm, 0]
    rows.append(r)
    tr = [[round(sx + vx * k), round(sy + vy * k), round(v + dv * (k - 30))] for k in range(0, 41)]
    return r, tr
c1, t1 = close(1, 77, 14, "glider", 120, -35, 2, 2, 782, 562, -23, -21.3, 1.5)
c2, t2 = close(2, 214, 40, "tow plane", 260, 60, 11, 1, -900, 900, 29, -21.5, -2.0)
rows.sort(key=lambda r: (r[0], r[2]))
for f in (1, 2):
    for i, r in enumerate([r for r in rows if r[0] == f], 1): r[1] = i
replays = {f"{c1[0]}-{c1[1]}": t1, f"{c2[0]}-{c2[1]}": t2}
with open("encounters.csv", "w", newline="") as fh:
    w = csv.writer(fh); w.writerow(COLS); w.writerows(rows)
json.dump(replays, open("replays.json", "w"))
print(len(rows), "encounters, replays:", list(replays))
