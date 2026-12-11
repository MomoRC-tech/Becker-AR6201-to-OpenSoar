"""Build the bench quick-view guide for soldering the glider-side DE-9 plug (A4 PDF).

Pages: DE-9 cups, instrument connectors, finding the loose wires, checks and power-on.

Usage (from the repository root):  python tools/harness_pdf.py [--dirty]
Writes output/pdf/glider-harness-de9-guide.pdf, printed with headless Chrome or Edge.
Facts come from docs/hardware/wiring.md, docs/hardware/power.md, the ZS1 handbook p.46 (S22), the FLARM
installation manual (S23) and Becker DV14307.03 (S10).
The footer names the last commit that changed the source pages, the picture or this generator;
--dirty marks the revision as "+ local changes". Standard library only.
"""
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "output/pdf/glider-harness-de9-guide.pdf"
SVG = ROOT / "docs/images/de9-solder-guide.svg"
SOURCES = ["docs/hardware/wiring.md", "docs/hardware/power.md", "docs/images/de9-solder-guide.svg",
           "docs/images/pinout-flarm-classic.svg", "docs/images/becker-reference-connectors.png", "tools/harness_pdf.py"]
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

wire = (ROOT / "docs/hardware/wiring.md").read_text("utf-8")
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

# Page 2: connectors at the instruments
def plug(pins, top, marked):
    """Male D-sub cable plug seen from the pin side: pin 1 upper left."""
    def row(numbers):
        return "<div>" + "".join(f'<i class="{marked.get(n, "")}">{n}</i>' for n in numbers) + "</div>"
    return f'<div class="dsub">{row(range(1, top + 1))}{row(range(top + 1, pins + 1))}</div>'


def image(name):
    return (ROOT / "docs/images" / name).as_uri()


page("Connectors at the instrument end",
     '<h2 class="fh">FLARM · RJ45 “Power/Data”</h2>'
     f'<img class="flarm" src="{image("pinout-flarm-classic.svg")}" alt="FLARM RJ45 pins in IGC numbering">'
     '<p><b>5</b> = TX (cup 2) · <b>7/8</b> = ground (cup 7) · <b>1, 2</b> = supply 8–26 V, <b>3</b> = +3 V: never to the DE-9. '
     'IGC numbering runs opposite to usual RJ45 numbering.</p>'
     '<h2 class="zh">Zander ZS1 · 9-pin D-sub (if your cable ends in one)</h2>'
     + plug(9, 5, {2: "z", 5: "g"}) +
     '<p>Cable plug, pin side. <b>2</b> = TX (cup 1) · <b>5</b> = ground (cup 6) · 3 = Zander input, leave open. '
     'NMEA output must be on (menu 19). Other connector, e.g. 8-pin: do not trust a pin number, use the voltage test.</p>'
     '<h2 class="bh">Becker · connector J1 (25-pin), cable plug, pin side</h2>'
     + plug(25, 13, {2: "b", 9: "b", 3: "b", 10: "b", 21: "g", 11: "s"}) +
     '<p><b>2 / 9</b> = TX2+ / TX2− (cups 4 / 5) · <b>3 / 10</b> = RX2+ / RX2− (cups 8 / 9) · <b>21</b> = D_GND (cup 3) · '
     '11 = shield. Check the moulded numbers.</p>'
     '<div class="warn"><b>J1, not P1.</b> The radio has two 25-pin connectors. <b>P1 carries the supply</b> '
     '(pins 11, 12 plus; 13, 25 ground).</div>'
     f'<img class="radio" src="{image("becker-reference-connectors.png")}" alt="Radio rear: P1 above, J1 below">',
     "2 · CONNECTORS")

# Page 3: identify the loose wires
page("Which loose wire is which?",
     "<div class='warn'><b>Before unplugging the old bridge:</b> photograph and label every wire. Zander and FLARM data "
     "work there today, so the wires on its inputs are good candidates for TX and ground.</div>"
     "<h2>A · Power off: continuity (best proof)</h2><ul class='tasks'>"
     "<li>☐ Unplug the cable at the instrument.</li>"
     "<li>☐ Beep from the contact on page 2 to the loose end. Label the wire with its <b>cup number</b>.</li>"
     "<li>☐ Becker: find all five (J1 2, 9, 3, 10, 21). 2+9 must be one twisted pair, 3+10 the other.</li></ul>"
     "<h2>B · Power on: voltage against aircraft ground (DC volts)</h2>"
     "<p>Instrument plugged in, bridge <b>not</b> connected, loose ends apart and taped except the one you measure. "
     "Never use beep or ohms now.</p>"
     "<table class='cups'><tr><th>Reading</th><th>Meaning</th><th>Do</th></tr>"
     "<tr class='f'><td><b>about +12 V</b> (or +3 V on FLARM)</td><td>supply</td><td>Insulate. Never to the DE-9</td></tr>"
     "<tr class='z'><td><b>negative, below −3 V</b> (may flicker)</td><td>RS-232 data <b>out</b> = TX</td><td>Cup 1 or 2</td></tr>"
     "<tr><td><b>about 0 V</b>, beeps to ground with power off</td><td>ground</td><td>Cup 6 or 7</td></tr>"
     "<tr><td><b>about 0 V</b>, no beep to ground</td><td>input or unused</td><td>Leave open</td></tr></table>"
     "<h2>Becker pairs, radio on</h2><ul class='big'>"
     "<li>Measure <b>between the two wires of one pair</b>. The radio's <b>output</b> pair (TX2, cups 4/5) shows a steady "
     "voltage of a few volts. The <b>input</b> pair (RX2, cups 8/9) shows about 0 V.</li>"
     "<li>Polarity: red probe on TX2+ should read positive (usual RS-422 convention; Becker does not state it). "
     "A swapped pair gives no data but is not expected to damage anything.</li></ul>"
     "<p class='note'>The voltage values are standard RS-232 / RS-422 behaviour, not measured on this glider. "
     "If a reading does not fit, stop and use method A. Never guess by wire colour.</p>", "3 · FIND THE WIRES")

# Page 4: solder, check, power on
page("Solder, check, power on",
     "<h2>Solder</h2><ol class='big'><li>Backshell parts onto the cable <b>first</b>.</li>"
     "<li>One cup at a time; Becker pairs twisted up to the cups.</li>"
     "<li>Shield: at the radio only. At this end cut back and insulate.</li>"
     "<li>No solder bridges.</li></ol>"
     "<h2>Check, power off, instruments disconnected</h2><ul class='tasks'>"
     "<li>☐ Each cup beeps to its instrument contact (table on page 2).</li>"
     "<li>☐ <b>No beep</b> between signal cups 1, 2, 4, 5, 8, 9, or from them to ground or shell. "
     "Grounds 3, 6, 7 are joined inside the box.</li>"
     "<li>☐ Bridge ground and radio <b>P1-13 and P1-25</b> each <b>well under 1 Ω</b> to the common ground point. "
     "A broken radio ground would send up to 3 A through the bridge.</li>"
     "<li>☐ <b>Fuse</b> in the F1 holder, XT30 polarity checked with the meter.</li></ul>"
     "<h2>Power on</h2><ol class='big'><li>Instruments connected, then the DE-9 into the bridge, then power.</li>"
     "<li>Radio, Zander and FLARM start as usual. If not: <b>power off</b> and unplug the DE-9.</li>"
     "<li>Phone on the bridge Wi-Fi: Zander and FLARM data appear. None from Zander: check menu 19 and the baud rate.</li>"
     "<li>Something hot or smells: power off.</li></ol>", "4 · CHECK AND POWER ON")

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
.note{font-size:11pt;color:#395e70;margin-top:3mm}p{margin:1.5mm 0}
.fh{color:#c2410c}.zh{color:#1d4ed8}.bh{color:#15803d}.flarm{display:block;width:100mm}.radio{display:block;width:48mm;margin:1mm auto}
.dsub{display:inline-block;border:2px solid #395e70;border-radius:3mm 3mm 7mm 7mm;padding:1.5mm 3mm;text-align:center}
.dsub i{display:inline-block;width:11.5mm;height:7mm;line-height:7mm;margin:.5mm;border-radius:50%;background:#dde5e8;font-style:normal;font-size:10pt}
.dsub i.z{background:#1d4ed8;color:#fff}.dsub i.b{background:#15803d;color:#fff}.dsub i.g{background:#172b4d;color:#fff}.dsub i.s{background:#fde68a}"""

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
