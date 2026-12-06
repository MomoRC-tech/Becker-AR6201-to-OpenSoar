"""Generate the documentation's navigation graphics: menu cards, feature cards, pills and state strips.

Usage (from the repository root):  python tools/nav_graphics.py [--preview out.html] [--snippets]
Writes light and dark SVGs into docs/images/nav. Pages show them with <picture>, so
GitHub picks the variant that matches its theme. Section menus are rebuilt from each
docs page's numbered H2 sections and written into the page; run the script after
adding or renaming a section. Step strips and state strips are edited below. Check the
preview in a browser, commit script, SVGs and pages together.
"""
import os
import sys
from xml.sax.saxutils import escape

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
OUT = os.path.join(ROOT, "docs", "images", "nav")
FONT = "-apple-system,BlinkMacSystemFont,'Segoe UI','Noto Sans',Helvetica,Arial,sans-serif"

# GitHub's own surface colours, so the graphics sit flush on the page in both themes.
THEMES = {
    "light": dict(bg="#ffffff", card="#f6f8fa", line="#d1d9e0", ink="#1f2328", sub="#59636e", arrow="#818b98"),
    "dark": dict(bg="#0d1117", card="#151b23", line="#3d444d", ink="#f0f6fc", sub="#9198a1", arrow="#656c76"),
}
# Accent per meaning: (disc / stroke, light tint, dark tint)
TONES = {
    "use": ("#00897b", "#e0f2f1", "#0f2e2b"),
    "build": ("#e8710a", "#fdeedd", "#33230f"),
    "ref": ("#5b6b7a", "#eceff1", "#1e252c"),
    "neutral": ("#6e7781", "#f6f8fa", "#151b23"),
    "busy": ("#1f6feb", "#ddf4ff", "#0c2d6b"),
    "good": ("#1a7f37", "#dafbe1", "#0f2d19"),
    "fallback": ("#bc4c00", "#fff1e5", "#3d1f00"),
}


def text_width(s, size, bold=False):
    """Rough width for the sans stack above; errs on the wide side."""
    narrow = sum(c in "ilj.,:;|!'· ()" for c in s)
    wide = sum(c in "MWmw@" for c in s)
    return size * (0.56 * (len(s) - narrow - wide) + 0.3 * narrow + 0.85 * wide) * (1.06 if bold else 1.0)


def icon(kind, cx, cy, color):
    """White line icon on a coloured disc, 36 px."""
    st = 'fill="none" stroke="#ffffff" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"'
    o = [f'<circle cx="{cx}" cy="{cy}" r="18" fill="{color}"/>']
    p = {
        "book": [f'M{cx} {cy - 6} C{cx - 3} {cy - 9} {cx - 8} {cy - 9} {cx - 10} {cy - 8} V{cy + 7} C{cx - 8} {cy + 6} {cx - 3} {cy + 6} {cx} {cy + 9} Z',
                 f'M{cx} {cy - 6} C{cx + 3} {cy - 9} {cx + 8} {cy - 9} {cx + 10} {cy - 8} V{cy + 7} C{cx + 8} {cy + 6} {cx + 3} {cy + 6} {cx} {cy + 9}'],
        "chip": [f'M{cx - 6} {cy - 6} H{cx + 6} V{cy + 6} H{cx - 6} Z',
                 f'M{cx - 3} {cy - 6} V{cy - 10} M{cx + 3} {cy - 6} V{cy - 10} M{cx - 3} {cy + 6} V{cy + 10} M{cx + 3} {cy + 6} V{cy + 10}',
                 f'M{cx - 6} {cy - 3} H{cx - 10} M{cx - 6} {cy + 3} H{cx - 10} M{cx + 6} {cy - 3} H{cx + 10} M{cx + 6} {cy + 3} H{cx + 10}'],
        "list": [f'M{cx - 4} {cy - 6} H{cx + 9} M{cx - 4} {cy} H{cx + 9} M{cx - 4} {cy + 6} H{cx + 6}',
                 f'M{cx - 9} {cy - 6} h0.5 M{cx - 9} {cy} h0.5 M{cx - 9} {cy + 6} h0.5'],
        "wifi": [f'M{cx - 10} {cy - 2} A14 14 0 0 1 {cx + 10} {cy - 2}', f'M{cx - 6} {cy + 2} A8.5 8.5 0 0 1 {cx + 6} {cy + 2}'],
        "gauge": [f'M{cx - 9} {cy + 5} A10 10 0 1 1 {cx + 9} {cy + 5}', f'M{cx} {cy + 2} L{cx + 5} {cy - 5}'],
        "radio": [f'M{cx - 9} {cy - 3} H{cx + 9} V{cy + 9} H{cx - 9} Z', f'M{cx - 6} {cy - 3} L{cx + 5} {cy - 10}',
                  f'M{cx - 5} {cy + 3} h0.5 M{cx + 1} {cy + 1} H{cx + 6} M{cx + 1} {cy + 5} H{cx + 6}'],
        "globe": [f'M{cx - 9} {cy} A9 9 0 1 1 {cx + 9} {cy} A9 9 0 1 1 {cx - 9} {cy} Z', f'M{cx} {cy - 9} C{cx - 5} {cy - 4} {cx - 5} {cy + 4} {cx} {cy + 9}',
                  f'M{cx} {cy - 9} C{cx + 5} {cy - 4} {cx + 5} {cy + 4} {cx} {cy + 9}', f'M{cx - 9} {cy} H{cx + 9}'],
        "refresh": [f'M{cx + 8} {cy - 3} A8.5 8.5 0 1 0 {cx + 7} {cy + 5}', f'M{cx + 9} {cy - 10} V{cy - 3} H{cx + 2}'],
        "shield": [f'M{cx} {cy - 10} L{cx + 8} {cy - 6} V{cy + 1} C{cx + 8} {cy + 6} {cx + 4} {cy + 9} {cx} {cy + 11} C{cx - 4} {cy + 9} {cx - 8} {cy + 6} {cx - 8} {cy + 1} V{cy - 6} Z',
                   f'M{cx - 4} {cy} L{cx - 1} {cy + 3} L{cx + 4} {cy - 3}'],
        "phone": [f'M{cx - 6} {cy - 10} H{cx + 6} V{cy + 10} H{cx - 6} Z', f'M{cx - 2} {cy + 6.5} H{cx + 2}'],
        "battery": [f'M{cx - 9} {cy - 5} H{cx + 7} V{cy + 5} H{cx - 9} Z', f'M{cx + 9.5} {cy - 2} V{cy + 2}',
                    f'M{cx - 5.5} {cy - 1.5} V{cy + 1.5} M{cx - 1} {cy - 1.5} V{cy + 1.5} M{cx + 3.5} {cy - 1.5} V{cy + 1.5}'],
        "map": [f'M{cx - 10} {cy - 7} L{cx - 3} {cy - 9} L{cx + 3} {cy - 7} L{cx + 10} {cy - 9} V{cy + 7} L{cx + 3} {cy + 9} L{cx - 3} {cy + 7} L{cx - 10} {cy + 9} Z',
                f'M{cx - 3} {cy - 9} V{cy + 7} M{cx + 3} {cy - 7} V{cy + 9}'],
        "code": [f'M{cx - 4} {cy - 6} L{cx - 10} {cy} L{cx - 4} {cy + 6}', f'M{cx + 4} {cy - 6} L{cx + 10} {cy} L{cx + 4} {cy + 6}', f'M{cx + 2} {cy - 8} L{cx - 2} {cy + 8}'],
        "bluetooth": [f'M{cx - 6} {cy - 5} L{cx + 6} {cy + 5} L{cx} {cy + 10} V{cy - 10} L{cx + 6} {cy - 5} L{cx - 6} {cy + 5}'],
    }[kind]
    o += [f'<path d="{d}" {st}/>' for d in p]
    if kind == "wifi":
        o.append(f'<circle cx="{cx}" cy="{cy + 7}" r="2" fill="#ffffff"/>')
    return o


def svg(w, h, body, title, theme):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" role="img" aria-label="{escape(title)}">\n'
            f'<title>{escape(title)}</title>\n<g font-family="{FONT}">\n' + "\n".join(body) + "\n</g>\n</svg>\n")


def save(name, w, h, draw, title):
    """draw(theme_dict, theme_name) -> body list; writes name.svg and name-dark.svg."""
    for t in THEMES:
        path = os.path.join(OUT, f"{name}{'' if t == 'light' else '-dark'}.svg")
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(svg(w, h, draw(THEMES[t], t), title, t))
    return name


def tint(tone, t):
    c, light, dark = TONES[tone]
    return c, (light if t == "light" else dark)


def txt(x, y, s, size, color, bold=False, anchor="start"):
    b = ' font-weight="600"' if bold else ""
    return f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" text-anchor="{anchor}"{b}>{escape(s)}</text>'


# ------------------------------------------------------------------ menu cards

def card(name, kind, tone, title, sub, w=300, h=72):
    def draw(th, t):
        c, _ = tint(tone, t)
        return [f'<rect x="0.75" y="0.75" width="{w - 1.5}" height="{h - 1.5}" rx="12" fill="{th["card"]}" stroke="{th["line"]}" stroke-width="1.5"/>',
                f'<rect x="0.75" y="{h / 2 - 16}" width="3.5" height="32" rx="1.75" fill="{c}"/>',
                *icon(kind, 38, h / 2, c),
                txt(68, h / 2 - 3, title, 17, th["ink"], bold=True),
                txt(68, h / 2 + 17, sub, 13, th["sub"]),
                f'<path d="M{w - 26} {h / 2 - 6} L{w - 20} {h / 2} L{w - 26} {h / 2 + 6}" fill="none" stroke="{th["arrow"]}" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>']
    return save(name, w, h, draw, f"{title}: {sub}")


# --------------------------------------------------------------- feature cards
# README feature grid: (name, icon, tone, title, two subtitle lines, badge, hover text, link).
FEATURES = [
    ("instruments", "gauge", "use", "Instruments on your phone", ("Zander ZS1 and Classic FLARM", "in stock OpenSoar, no cable"), None,
     "Flight and navigation data from the Zander ZS1 and traffic from the Classic FLARM, shown in stock OpenSoar over Wi-Fi.",
     "docs/manual/user-manual.md#connect-opensoar"),
    ("radio", "radio", "use", "Radio from OpenSoar", ("Becker AR6201 through the", "built-in AR62xx driver"), None,
     "The Becker AR6201 gets its own port; OpenSoar controls it with its built-in AR62xx driver.",
     "docs/manual/user-manual.md#connect-opensoar"),
    ("internet", "globe", "use", "Phone keeps its internet", ("Mobile data stays on while", "the phone is on the hotspot"), None,
     "The bridge connects to OpenSoar by itself, so the phone keeps mobile internet for weather and live tracking.",
     "docs/manual/user-manual.md#join-wifi"),
    ("reconnect", "refresh", "use", "Reconnects by itself", ("After a power cut, restart", "or Wi-Fi gap: nothing to press"), None,
     "After a power cut, a restart or a Wi-Fi gap the data returns in OpenSoar without touching the phone.",
     "docs/manual/user-manual.md#behaviour"),
    ("recovery", "shield", "use", "Recovers from faults", ("Restarts itself if it hangs;", "unkept settings roll back"), None,
     "Self-checks restart a hung bridge, stuck apps are dropped, and new settings roll back unless you press Keep.",
     "docs/manual/user-manual.md#restart"),
    ("browser", "phone", "use", "Setup in the browser", ("Status, settings, data monitor,", "log and baud-rate Detect"), None,
     "Live status per instrument, settings, a data monitor and a log in the phone's browser; Detect finds the baud rate.",
     "docs/manual/user-manual.md#web-pages"),
    ("health", "battery", "use", "Health at a glance", ("Supply voltage in OpenSoar,", "chart, temperature, records"), None,
     "Supply voltage in OpenSoar, a 12-hour voltage chart, chip temperature and a lifetime record of hours and extremes.",
     "docs/manual/user-manual.md#web-pages"),
    ("bluetooth", "bluetooth", "busy", "Bluetooth mode", ("Wi-Fi off, Bluetooth LE on:", "about half the power at 12 V"), "Version 2",
     "Version 2 on an ESP32-C6: Bluetooth LE instead of Wi-Fi, about 40 mA instead of 79 mA at 12 V.",
     "docs/project/roadmap.md#bluetooth-decision"),
]


def feature_card(name, kind, tone, title, sub, badge, w=280, h=132):
    def draw(th, t):
        c, tt = tint(tone, t)
        o = [f'<rect x="0.75" y="0.75" width="{w - 1.5}" height="{h - 1.5}" rx="14" fill="{th["card"]}" stroke="{th["line"]}" stroke-width="1.5"/>',
             f'<rect x="20" y="0.75" width="40" height="3.5" rx="1.75" fill="{c}"/>',
             *icon(kind, 40, 38, c),
             txt(22, 84, title, 17, th["ink"], bold=True),
             txt(22, 105, sub[0], 13.5, th["sub"]),
             txt(22, 123, sub[1], 13.5, th["sub"])]
        if badge:
            bw = text_width(badge, 11.5, bold=True) + 18
            o += [f'<rect x="{w - 16 - bw}" y="27" width="{bw}" height="22" rx="11" fill="{tt}" stroke="{c}" stroke-width="1.2"/>',
                  txt(w - 16 - bw / 2, 42, badge, 11.5, th["ink"], bold=True, anchor="middle")]
        return o
    return save(f"feature-{name}", w, h, draw, f"{title}: {sub[0]} {sub[1]}")


def feature_grid(rel=""):
    """README markup: two rows of four linked cards with hover text."""
    rows = []
    for r in (FEATURES[:4], FEATURES[4:]):
        cells = [f'<a href="{rel}{link}" title="{escape(hover)}">{picture(f"feature-{n}", f"{title}: {hover}", rel + "docs/images/nav", width="24%")}</a>'
                 for n, _, _, title, _, _, hover, link in r]
        rows.append('<p align="center">\n' + "\n".join(cells) + "\n</p>")
    return "\n".join(rows)


# ------------------------------------------------------------- pills and strips

def pill(name, number, label, tone="neutral", active=False, chevron=False):
    """Section or step button: number disc + label; chevron adds the step arrow on the right."""
    h, size = 30, 13
    tw = text_width(label, size, bold=True)
    w_pill = 30 + tw + 14
    w = w_pill + (22 if chevron else 0)

    def draw(th, t):
        c, tt = tint(tone, t)
        fill, stroke, ink = (tt, c, th["ink"]) if active else (th["card"], th["line"], th["ink"])
        o = [f'<rect x="0.75" y="0.75" width="{w_pill - 1.5}" height="{h - 1.5}" rx="{(h - 1.5) / 2}" fill="{fill}" stroke="{stroke}" stroke-width="1.5"/>',
             f'<circle cx="15" cy="{h / 2}" r="10" fill="{c}"/>',
             txt(15, h / 2 + 4.3, str(number), 12, "#ffffff", bold=True, anchor="middle"),
             txt(30, h / 2 + 4.6, label, size, ink, bold=True)]
        if chevron:
            x = w_pill + 8
            o.append(f'<path d="M{x} {h / 2 - 5} L{x + 5} {h / 2} L{x} {h / 2 + 5}" fill="none" stroke="{th["arrow"]}" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>')
        return o
    return save(name, round(w + 1), h, draw, f"{number} · {label}")


# ---------------------------------------------------------------- state strips

class Strip:
    """Compact left-to-right state diagram. Nodes: (id, x, y, w, title, sub, tone)."""

    def __init__(self, w, h, title):
        self.w, self.h, self.title, self.nodes, self.edges, self.labels = w, h, title, {}, [], []

    def node(self, nid, x, y, w, title, sub, tone, start=False):
        self.nodes[nid] = (x, y, w, title, sub, tone, start)

    def edge(self, pts, label=None, at=None):
        self.edges.append((pts, label, at))

    def draw(self, th, t):
        o = []
        for pts, label, at in self.edges:
            d = "M" + " L".join(f"{x} {y}" for x, y in pts)
            o.append(f'<path d="{d}" fill="none" stroke="{th["arrow"]}" stroke-width="1.6" stroke-linejoin="round"/>')
            (x1, y1), (x2, y2) = pts[-2], pts[-1]
            dx, dy = (x2 > x1) - (x2 < x1), (y2 > y1) - (y2 < y1)
            o.append(f'<path d="M{x2 - 6 * dx - 4 * dy} {y2 - 6 * dy - 4 * dx} L{x2} {y2} L{x2 - 6 * dx + 4 * dy} {y2 - 6 * dy + 4 * dx}" fill="none" stroke="{th["arrow"]}" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"/>')
            if label:
                o.append(txt(at[0], at[1], label, 11.5, th["sub"], anchor=at[2] if len(at) > 2 else "middle"))
        for x, y, w, title, sub, tone, start in self.nodes.values():
            c, tt = tint(tone, t)
            h = 46 if sub else 32
            r = h / 2 if start else 9
            o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{tt}" stroke="{c}" stroke-width="1.4"/>')
            if sub:
                o += [txt(x + w / 2, y + 19, title, 13.5, th["ink"], bold=True, anchor="middle"),
                      txt(x + w / 2, y + 35, sub, 11.5, th["sub"], anchor="middle")]
            else:
                o.append(txt(x + w / 2, y + 20.5, title, 13.5, th["ink"], bold=True, anchor="middle"))
        return o

    def save(self, name):
        return save(name, self.w, self.h, self.draw, self.title)


def wifi_startup():
    s = Strip(720, 112, "Wi-Fi start-up: join the stored network, otherwise open the hotspot until the next restart")
    s.node("on", 4, 40, 112, "Power on", "or restart", "neutral", start=True)
    s.node("join", 168, 40, 168, "Joining network", "up to the join time", "busy")
    s.node("net", 432, 6, 284, "On the network", "reconnects by itself after a drop", "good")
    s.node("ap", 432, 60, 284, "Hotspot WiFi-BridgeTom", "10.10.10.10 · until the next restart", "fallback")
    s.edge([(116, 63), (166, 63)])
    s.edge([(336, 55), (376, 55), (376, 29), (430, 29)], "found", (404, 22))
    s.edge([(336, 71), (376, 71), (376, 83), (430, 83)], "not found", (404, 100))
    return s.save("state-wifi-startup")


def settings_trial():
    s = Strip(720, 140, "Settings trial: press Keep within 10 minutes, otherwise the previous settings come back")
    s.node("save", 4, 62, 150, "Saved", "Wi-Fi, hotspot or port", "neutral", start=True)
    s.node("trial", 206, 62, 160, "On trial", "Keep within 10 min", "busy")
    s.node("kept", 462, 28, 254, "Kept", "new settings stay", "good")
    s.node("back", 462, 86, 254, "Previous settings back", "bridge restarts with them", "fallback")
    s.edge([(154, 85), (204, 85)])
    s.edge([(366, 77), (406, 77), (406, 51), (460, 51)], "Keep", (433, 44))
    s.edge([(366, 93), (406, 93), (406, 109), (460, 109)], "10 min or 3rd start", (400, 124, "end"))
    s.edge([(250, 62), (250, 30), (322, 30), (322, 60)], "restart: 10 min again", (286, 22))
    return s.save("state-settings-trial")


# ---------------------------------------------------------------- preview page

def preview(path, items):
    rows = []
    for t in THEMES:
        th = THEMES[t]
        suf = "" if t == "light" else "-dark"
        blocks = []
        for kind, names in items:
            imgs = " ".join(f'<img src="{os.path.relpath(os.path.join(OUT, n + suf + ".svg"), os.path.dirname(path))}" alt="">' for n in names)
            blocks.append(f'<p style="margin:14px 0">{imgs}</p>')
        rows.append(f'<section style="background:{th["bg"]};padding:24px 32px"><h3 style="color:{th["ink"]};font:600 15px sans-serif">{t}</h3>{"".join(blocks)}</section>')
    with open(path, "w", encoding="utf-8") as f:
        f.write('<!doctype html><meta charset="utf-8"><title>Navigation graphics</title><body style="margin:0">' + "".join(rows))


# ------------------------------------------------------------------- contents
# Section menus are read from the pages: every docs page with three or more numbered H2
# sections gets one pill per section, on the line that ends with MENU_MARK.
MENU_MARK = "<!-- page-menu -->"
OLD_MENU = "📑 **On this page:**"
CATEGORY_TONE = {"📖 Manual": "use", "🔧 Hardware": "build"}


def page_menus():
    """Yield (path, tone, [(label, anchor)]) for docs pages that need a section menu."""
    import glob
    import re
    pages = [os.path.join(ROOT, "README.md")] + sorted(glob.glob(os.path.join(ROOT, "docs", "**", "*.md"), recursive=True))
    for path in pages:
        rel = os.path.relpath(path, ROOT).replace("\\", "/")
        if rel.startswith(("docs/research/reviews/", "docs/agents/")):
            continue
        text = open(path, encoding="utf-8").read()
        items = [(re.sub(r"^[^\w(]+", "", title).strip(), anchor)
                 for anchor, title in re.findall(r'<a id="([^"]+)"></a>\s*\n## \d+\. (.+)$', text, re.M)]
        if len(items) < 3:
            continue
        tone = "use" if rel == "README.md" else next((t for k, t in CATEGORY_TONE.items() if f"› {k} ›" in text), "ref")
        yield path, tone, items


def sync_menus():
    """Generate the pills and rewrite each page's menu line."""
    for path, tone, items in page_menus():
        key = os.path.splitext(os.path.relpath(path, os.path.join(ROOT, "docs")))[0].replace("\\", "-").replace("/", "-")
        key = {"README": "index", "..-README": "readme"}.get(key, key)
        for i, (label, _) in enumerate(items, 1):
            pill(f"menu-{key}-{i}", i, label, tone)
        rel = os.path.relpath(OUT, os.path.dirname(path)).replace("\\", "/")
        line = links(f"menu-{key}", items, rel) + " " + MENU_MARK
        lines = open(path, encoding="utf-8").read().split("\n")
        idx = [n for n, l in enumerate(lines) if l.endswith(MENU_MARK) or l.startswith(OLD_MENU)
               or (l.startswith('<a href="#') and "/menu-" in l)]
        if not idx:
            print(f"no menu line: {os.path.relpath(path, ROOT)}")
            continue
        lines[idx[0]] = line
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(lines))
        print(f"menu {key}: {len(items)} sections")
# Step strips: strip key -> (tone, [(label, anchor), ...]); pills joined by chevrons.
STEPS = {
    "use": ("use", [("Power on", "power-on"), ("Join the Wi-Fi", "join-wifi"),
                    ("Open the status page", "open-status"), ("Connect OpenSoar", "connect-opensoar")]),
    "build": ("build", [("Parts", "parts"), ("Housing", "housing"), ("Instrument plug", "plug"),
                        ("Harness", "harness"), ("Firmware", "firmware"), ("Bench check", "bench-check")]),
}


def picture(name, alt, rel, height=None, width=None):
    """<picture> markup for a generated graphic; rel = path from the page to docs/images/nav."""
    size = f' height="{height}"' if height else f' width="{width}"' if width else ""
    return (f'<picture><source media="(prefers-color-scheme: dark)" srcset="{rel}/{name}-dark.svg">'
            f'<img src="{rel}/{name}.svg" alt="{escape(alt)}"{size}></picture>')


def links(prefix, items, rel):
    return " ".join(f'<a href="#{a}">{picture(f"{prefix}-{i}", f"{i} · {l}", rel, height=30)}</a>'
                    for i, (l, a) in enumerate(items, 1))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    # README: three user paths, then three developer cards
    cards = [card("card-build", "chip", "build", "Build one", "Parts to bench check"),
             card("card-setup", "wifi", "use", "Set it up", "Wi-Fi and OpenSoar in 4 steps"),
             card("card-use", "book", "use", "Use and fix", "Pages, behaviour, troubleshooting"),
             card("card-dev-roadmap", "map", "ref", "Roadmap and status", "Current focus, next steps"),
             card("card-dev-docs", "list", "ref", "All documentation", "Design, research, sources"),
             card("card-dev-firmware", "code", "ref", "Firmware and tools", "Build, upload, bench tests")]
    features = [feature_card(n, k, tone, title, sub, badge) for n, k, tone, title, sub, badge, _, _ in FEATURES]
    for old in os.listdir(OUT):  # menus are regenerated from the pages; drop stale pills
        if old.startswith("menu-"):
            os.remove(os.path.join(OUT, old))
    sync_menus()
    strips = {k: [pill(f"step-{k}-{i}", i, l, tone, chevron=(i < len(items))) for i, (l, _) in enumerate(items, 1)]
              for k, (tone, items) in STEPS.items()}
    states = [wifi_startup(), settings_trial()]
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1],
                [("cards", cards), ("features", features)] + [(k, v) for k, v in strips.items()]
                + [("wifi", states[:1]), ("trial", states[1:])])
    if "--snippets" in sys.argv:  # markup to paste: README feature grid, step strips for pages in docs/<folder>/
        print(f"features (README):\n{feature_grid()}\n")
        rel = "../images/nav"
        for k, (_, items) in STEPS.items():
            print(f"steps {k}:\n{links(f'step-{k}', items, rel)}\n")
