# PROTOTYPE, throwaway (WP11): answers the questions from the two CSV files only -> findings.json
import csv, json
M = list(csv.DictReader(open("minutes.csv")))
E = list(csv.DictReader(open("events.csv")))
hm = lambda r: r["utc"][11:16]
n = lambda r, k: float(r[k]) if r[k] != "" else None

def spans(cond):
    out, cur = [], []
    for r in M:
        if cond(r): cur.append(r)
        elif cur: out.append(cur); cur = []
    if cur: out.append(cur)
    return out

def when(s): return f"{hm(s[0])}–{hm(s[-1])} ({len(s)} min)"

# user questions
flights = []
for s in spans(lambda r: (n(r, "speed_kmh") or 0) > 40):
    if flights and s[0]["utc"] and int(s[0]["minute"]) <= 1 and s[0]["start"] != flights[-1]["_last"]["start"]:
        flights[-1]["_rows"] += s   # a restart in flight does not make two flights
        flights[-1]["_last"] = s[-1]; continue
    flights.append({"_rows": list(s), "_last": s[-1]})
for f in flights:
    r = f.pop("_rows"); f.pop("_last")
    freqs = [e for e in E if e["type"] == "radio" and r[0]["utc"] <= e["utc"] <= r[-1]["utc"]]
    before = [e for e in E if e["type"] == "radio" and e["utc"] < r[0]["utc"]]
    used = [x for x in ([before[-1]["value1"]] if before else []) + [e["value1"] for e in freqs]]
    f.update(takeoff=hm(r[0]), landing=hm(r[-1]), minutes=int((int(r[-1]["utc"][11:13]) * 60 + int(r[-1]["utc"][14:16]))
             - (int(r[0]["utc"][11:13]) * 60 + int(r[0]["utc"][14:16]))) + 1,
             max_alt=int(max(n(x, "alt_m") or 0 for x in r)), max_speed=int(max(n(x, "speed_kmh") or 0 for x in r)),
             frequencies=list(dict.fromkeys(used)), track=[[n(x, "lat"), n(x, "lon")] for x in r if x["lat"]])

# diagnosis questions
found = []
def add(q, hits, fields): found.append({"q": q, "hits": hits, "fields": fields})
add("Did the bridge restart, and why?", [f"{e['utc'][11:16]} start {e['start']}: {e['value1']}" for e in E if e["type"] == "start" and e["value1"] != "power on"], "events: start, reason")
add("Was the 12 V supply low?", [f"{when(s)}, lowest {min(n(x,'v_min') for x in s)} V" for s in spans(lambda r: n(r, "v_min") < 11.5)], "v_min, low_s")
add("Did an instrument go silent?", [f"{p}: {when(s)}" for p in ("zander", "flarm") for s in spans(lambda r: int(r[p + "_bytes"]) == 0)], "zander_bytes, flarm_bytes")
add("Did the phone drop off while the instruments kept sending?", [when(s) for s in spans(lambda r: int(r["stations"]) == 0 and int(r["apps_zander"]) == 0 and int(r["zander_bytes"]) > 0)], "stations, apps_*, *_bytes, rssi_dbm")
add("Was a session stuck open?", [when(s) for s in spans(lambda r: int(r["stations"]) == 0 and any(int(r[k]) for k in ("apps_zander","apps_flarm","apps_becker","apps_supply")))], "stations, apps_*")
add("Was memory running out?", [f"{when(s)}, lowest {min(int(x['heap_min_kb']) for x in s)} kB" for s in spans(lambda r: int(r["heap_min_kb"]) < 25)], "heap_min_kb")
add("Serial receive errors?", [when(s) for s in spans(lambda r: any(int(r["uart_err_" + p]) for p in ("zander","flarm","becker")))], "uart_err_*")
json.dump({"flights": flights, "checks": found}, open("findings.json", "w"), indent=1)
for f in flights: print("flight", {k: v for k, v in f.items() if k != "track"})
for c in found: print(c["q"], "->", "; ".join(c["hits"]) or "nothing found")
