"""Build the bench quick-view guide for soldering the glider-side DE-9 plug (A4 PDF).

Usage (from the repository root):  python tools/harness_pdf.py [--dirty]
Writes output/pdf/glider-harness-de9-guide.pdf, printed with headless Chrome or Edge.
Facts come from docs/hardware/wiring.md (section 1.1, steps 14 and 16) and docs/hardware/power.md.
The footer names the last commit that changed the source pages, the picture or this generator;
--dirty marks the revision as "+ local changes". Needs markdown-it-py (pip install markdown-it-py).
"""
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

try:
    from markdown_it import MarkdownIt
except ImportError:
    sys.exit("markdown-it-py is missing: pip install markdown-it-py")

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "output/pdf/glider-harness-de9-guide.pdf"
SVG = ROOT / "docs/images/de9-solder-guide.svg"
SOURCES = ["docs/hardware/wiring.md", "docs/hardware/power.md", "docs/images/de9-solder-guide.svg", "tools/harness_pdf.py"]
BROWSERS = [r"C:\Program Files\Google\Chrome\Application\chrome.exe",
            r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
            r"C:\Program Files\Microsoft\Edge\Application\msedge.exe",
            "msedge", "google-chrome", "chromium", "chromium-browser"]


def git(*args):
    return subprocess.run(["git", "-C", str(ROOT), *args], check=True, capture_output=True, text=True).stdout.strip()


rev = git("log", "-1", "--format=%h", "--", *SOURCES)
if git("status", "--porcelain", "--", *SOURCES):
    if "--dirty" not in sys.argv:
        sys.exit(f"Uncommitted changes under {', '.join(SOURCES)}: commit them first (or pass --dirty).")
    rev += " + local changes"

md = MarkdownIt("commonmark", {"html": True}).enable("table")
wire = (ROOT / "docs/hardware/wiring.md").read_text("utf-8")


def fmt(s):
    s = s.replace("- [ ]", "- ☐")
    return md.render(s)


def check(n):  # full text of bench check n from wiring.md
    m = re.search(rf"^- \[[ x]\] \*\*{n}\.\*\* (.*)$", wire, re.M)
    if not m:
        sys.exit(f"Cannot find bench check {n} in wiring.md.")
    return m[1]


check14, check16 = check(14), check(16)
cups = re.findall(r"^\| (\d) \| .*$", wire.split("### 1.1")[1].split("### 1.2")[0], re.M)
if cups != [str(n) for n in range(1, 10)]:
    sys.exit("Expected solder cups 1 through 9 in wiring.md section 1.1: update this script.")

pages = []


def page(title, body, label):
    pages.append(f'<section><header>GLIDER-SIDE DE-9 PLUG <span>{label}</span></header>'
                 f'<h1>{title}</h1>{body}<footer>Becker AR6201 / OpenSoar bridge &nbsp; · &nbsp; Source revision {rev} '
                 f'<span>{len(pages) + 1} / 4</span></footer></section>')


# Page 1: picture
page("Solder cups, seen from the wire side",
     f'<img class="pic" src="{SVG.as_uri()}" alt="Female DE-9 solder cups with signal and instrument contact">'
     '<table class="legend"><tr><td class="z">Zander</td><td class="f">FLARM</td><td class="b">Becker</td>'
     '<td class="g">GROUND cups 3, 6, 7</td></tr></table>'
     '<ul class="big"><li>Wide row of <b>five cups on top</b>, cup <b>1 upper left</b>. Read the moulded numbers on the plug.</li>'
     '<li><b>Pair A</b> = cups 4 + 5, <b>pair B</b> = cups 8 + 9: two separate twisted pairs.</li>'
     '<li>Three grounds on 3, 6, 7, each its own wire. The common link is inside the box.</li></ul>', "1 · PICTURE")

# Page 2: table
rows = [
    ("1", "z", "Zander TX (data out)", "Existing Zander harness TX", "no", "Not yet identified"),
    ("2", "f", "FLARM TX (data out)", "FLARM Power/Data 5 (IGC numbering)", "no", "IGC numbering. Never use pins 1-3 (supply)"),
    ("3", "b", "Becker signal ground", "J1-21 D_GND", "no", "Own wire in the Becker cable, not the shield or drain"),
    ("4", "b", "Becker data out +", "J1-2 TX2+", "yes, pair A", "Pair A: 4 and 5 twisted together"),
    ("5", "b", "Becker data out −", "J1-9 TX2−", "yes, pair A", "Pair A"),
    ("6", "z", "Zander signal ground", "Existing Zander harness signal ground", "no", "Not yet identified"),
    ("7", "f", "FLARM signal ground", "Power/Data 7 or 8 (ground)", "no", "IGC 7/8"),
    ("8", "b", "Becker data in +", "J1-3 RX2+", "yes, pair B", "Pair B: 8 and 9 twisted together"),
    ("9", "b", "Becker data in −", "J1-10 RX2−", "yes, pair B", "Pair B"),
]
tbl = "".join(f'<tr class="{c}"><td class="n">{n}</td><td>{s}</td><td>{d}</td><td>{t}</td><td>{note}</td></tr>'
              for n, c, s, d, t, note in rows)
page("Cup, signal, contact at the instrument",
     '<table class="cups"><tr><th>Cup</th><th>Signal</th><th>Contact at the instrument</th><th>Twisted pair?</th><th>Notes</th></tr>'
     + tbl + "</table>"
     '<div class="warn"><b>Not yet identified:</b> the existing Zander and Becker harness ends are loose and unlabelled '
     "(Zander TX and ground; the Becker conductors; the FLARM cable's TX and ground). Identify each conductor by continuity "
     "to its instrument contact, or by labels with Tom, <b>before soldering. Never guess by wire colour.</b></div>"
     "<ul class='big'><li><b>Shield:</b> connect at the radio (J1-11) only. At the DE-9 end cut it back and insulate the drain.</li>"
     "<li><b>Grounds:</b> 3, 6 and 7 each on its own cup. The common link is inside the box.</li>"
     "<li><b>FLARM:</b> pin 5 is TX, 7/8 ground. Pins 1-3 carry supply: <b>never connect</b>.</li>"
     "<li>TX and RX are named at the instrument.</li></ul>", "2 · TABLE")

# Page 3: procedure
page("Solder procedure and checks",
     "<h2>Soldering</h2><ol class='big'>"
     "<li>Slide the <b>strain relief and backshell parts onto the cable first</b>.</li>"
     "<li>Strip, twist and <b>tin each wire end</b>; pre-fill each cup you use with a little solder.</li>"
     "<li><b>Lower row first</b> (cups 6, 7, 8, 9), then the top row (1 to 5).</li>"
     "<li><b>One cup at a time:</b> hold the wire in the cup, heat the cup, let solder flow, remove the iron, hold still until set.</li>"
     "<li><b>Heat-shrink</b> over the insulated shield drain; keep Becker pairs twisted right up to the cups.</li>"
     "<li>Look for <b>solder bridges</b> between neighbouring cups. Clean up with braid.</li>"
     "<li>Fit the backshell and clamp the cable in the strain relief.</li>"
     "<li>Tighten the <b>UNC 4-40 locking screws only when mated</b>.</li></ol>"
     "<h2>Checks, power off and instruments disconnected</h2><ul class='tasks'>"
     "<li>☐ <b>Step 16 (before the first connection):</b> using the moulded contact numbers, check each harness conductor end to end "
     "through the mated DE-9 against the cup table. Look for unintended connections between signals, and from signals to ground or "
     "the shell. Allow for the three ground cups that share GND-J.</li>"
     "<li>☐ <b>Step 14 (before plugging in J1):</b> the bridge ground and the radio's P1-13 and P1-25 each read "
     "<b>well under 1 Ω</b> to the common ground point.</li></ul>", "3 · SOLDER AND CHECK")

# Page 4: bring list
items = [
    "Soldering iron, temperature-controlled, about 330-350 °C for leaded solder",
    "Solder 0.5-0.8 mm with flux core, plus extra flux",
    "Desoldering braid",
    "Helping hands / third hand",
    "Wire stripper and flush cutter; side cutters",
    "Heat-shrink assortment (3 and 6 mm) and heat gun or lighter",
    "Cable ties",
    "Multimeter with continuity beeper",
    "Female DE-9 solder-cup connector with metal backshell, strain relief and two UNC 4-40 jackscrews/screws",
    "Shielded cable with two twisted pairs for Becker (or the existing harness)",
    "XT30 female connector with pre-fitted red/black leads (22 AWG matches the existing feed)",
    "Inline fuse holder and fuses (rating chosen by the owner; open)",
    "Kapton or electrical tape",
    "Marker and masking tape for labels",
    "Small screwdrivers",
    "Lamp or headlamp",
    "Damp sponge or brass wool for the tip",
    "Safety glasses",
    "Cutting mat or heat-resistant mat",
]
page("Bring to the bench", "<ul class='tasks bring'>" + "".join(f"<li>☐ {i}</li>" for i in items) + "</ul>"
     "<p class='note'>XT30: male on the housing, female on the powered harness. Fuse F1 sits in an inline holder at the supply end "
     "of the 12 V harness. Fuse rating and holder are open decisions.</p>", "4 · BRING LIST")

CSS = """@page{size:A4;margin:0}*{box-sizing:border-box}body{margin:0;font:12pt/1.35 'Segoe UI',Arial,sans-serif;color:#172d39}
section{height:296mm;padding:10mm 14mm 15mm;position:relative;break-after:page;overflow:hidden}section:last-child{break-after:auto}
header,footer{font-size:9pt;color:#395e70;border-bottom:1px solid #a7bec5;padding-bottom:2mm;font-weight:600}span{float:right}
footer{position:absolute;bottom:8mm;left:14mm;right:14mm;border:0;border-top:1px solid #a7bec5;padding-top:2mm}
h1{font-size:22pt;line-height:1.1;margin:3mm 0 3mm}h2{font-size:15pt;color:#155961;margin:4mm 0 2mm}
.pic{display:block;width:100%;height:auto}ul,ol{padding-left:7mm;margin:2mm 0}li{margin-bottom:1.6mm}
.big{font-size:13pt}.legend{width:100%;border-collapse:separate;border-spacing:2mm;margin:1mm 0;table-layout:fixed}
.legend td{text-align:center;font-weight:700;font-size:13pt;padding:2mm;border-radius:2mm;color:#fff}
.z{background:#1d4ed8}.f{background:#c2410c}.b{background:#15803d}.g{background:#172b4d}
table.cups{border-collapse:collapse;width:100%;font-size:11.5pt}.cups th{background:#e8f2f2;text-align:left;padding:2mm}
.cups td{padding:2.2mm;border-bottom:1px solid #becdd0;vertical-align:top}
.cups tr.z td{background:#dbeafe;color:inherit}.cups tr.f td{background:#ffedd5;color:inherit}.cups tr.b td{background:#dcfce7;color:inherit}
.cups td.n{font-weight:800;font-size:16pt;text-align:center}
.warn{background:#fff3cd;border-left:4px solid #c2410c;padding:3mm;margin:4mm 0;font-size:12.5pt}
ul.tasks{list-style:none;padding-left:0}.tasks li{margin-bottom:3mm;font-size:12.5pt}
.bring li{font-size:13pt;margin-bottom:2.6mm}.note{font-size:11pt;color:#395e70;margin-top:4mm}"""

OUT.parent.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
    html = Path(tmp) / "guide.html"
    html.write_text("<meta charset=utf-8><title>Glider-side DE-9 plug: soldering guide</title><style>" + CSS + "</style>"
                    + "".join(pages), "utf-8")
    if "--html" in sys.argv:
        shutil.copyfile(html, ROOT / "output/pdf/_preview.html")
    for name in BROWSERS:
        executable = shutil.which(name)
        if not executable:
            continue
        profile = Path(tmp) / Path(executable).stem
        pdf = profile.with_suffix(".pdf")
        cmd = [executable, "--headless", "--disable-gpu", "--no-first-run", "--no-pdf-header-footer",
               f"--user-data-dir={profile}", f"--print-to-pdf={pdf}", html.as_uri()]
        try:
            result = subprocess.run(cmd, timeout=60, capture_output=True)
        except subprocess.TimeoutExpired:
            continue
        if result.returncode == 0 and pdf.is_file():
            break
    else:
        sys.exit("Neither Chrome nor Edge produced a PDF.")
    count = len(re.findall(rb"/Type\s*/Page\b", pdf.read_bytes()))
    if count != len(pages):
        sys.exit(f"Expected {len(pages)} PDF pages, got {count}. Check the layout.")
    shutil.copyfile(pdf, OUT)
print(f"{OUT.relative_to(ROOT)}: {count} pages, {OUT.stat().st_size:,} bytes, source revision {rev}")
