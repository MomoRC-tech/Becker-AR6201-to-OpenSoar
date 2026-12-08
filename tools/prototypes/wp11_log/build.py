# PROTOTYPE, throwaway (WP11): embeds the data into one offline HTML page
import csv, json
data = {"M": list(csv.DictReader(open("minutes.csv"))), "E": list(csv.DictReader(open("events.csv"))),
        "F": json.load(open("findings.json")), "T": list(csv.DictReader(open("encounters.csv"))), "R": json.load(open("replays.json"))}
page = open("view.tpl.html", encoding="utf-8").read().replace("/*DATA*/null", json.dumps(data, separators=(",", ":")))
open("wp11-prototype.html", "w", encoding="utf-8").write(page)
print(len(page), "bytes")
