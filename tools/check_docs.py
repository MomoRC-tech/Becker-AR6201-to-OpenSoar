#!/usr/bin/env python3
"""Check relative links and anchors in tracked Markdown files.

Usage: python tools/check_docs.py [--changed]
Prints `file:line: message` per problem; exit 1 if any, else 0.
"""
import re
import subprocess
import sys
import urllib.parse
from pathlib import Path

SKIP_PREFIXES = ("docs/research/reviews/", ".claude/")

MD_LINK = re.compile(r"!?\[[^\]]*\]\(\s*<?([^)\s>]+)>?(?:\s+\"[^\"]*\")?\s*\)")
HTML_ATTR = re.compile(r"""\b(?:href|src|srcset)\s*=\s*["']([^"']+)["']""", re.I)
ANCHOR_ID = re.compile(r"""<a\s+[^>]*?\b(?:id|name)\s*=\s*["']([^"']+)["']""", re.I)
HEADING = re.compile(r"^ {0,3}(#{1,6})\s+(.*?)\s*#*\s*$")
FENCE = re.compile(r"^ {0,3}(```+|~~~+)")
INLINE_CODE = re.compile(r"(`+)(.+?)\1")


def run_git(root, *args):
    r = subprocess.run(["git", *args], cwd=root, capture_output=True,
                       text=True, encoding="utf-8")
    return r.stdout.splitlines() if r.returncode == 0 else []


def slugify(text):
    text = re.sub(r"<[^>]+>", "", text)
    text = re.sub(r"!?\[([^\]]*)\]\([^)]*\)", r"\1", text)
    text = text.replace("`", "").replace("*", "")
    out = []
    for ch in text.lower():
        if ch.isalnum() or ch in "-_":
            out.append(ch)
        elif ch in " \t":
            out.append("-")
        # everything else (punctuation, emoji, variation selectors) dropped
    return "".join(out)


def body_lines(text):
    """Yield (lineno, line) with fenced code blocks removed."""
    fence = None
    for n, line in enumerate(text.splitlines(), 1):
        m = FENCE.match(line)
        if m:
            marker = m.group(1)[0]
            if fence is None:
                fence = marker
            elif fence == marker:
                fence = None
            continue
        if fence is None:
            yield n, line


def collect_anchors(path, cache={}):
    key = str(path)
    if key in cache:
        return cache[key]
    anchors = set()
    try:
        text = path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        cache[key] = anchors
        return anchors
    seen = {}
    for _, line in body_lines(text):
        for m in ANCHOR_ID.finditer(line):
            anchors.add(m.group(1))
        m = HEADING.match(line)
        if m:
            slug = slugify(m.group(2))
            if slug in seen:
                seen[slug] += 1
                anchors.add(f"{slug}-{seen[slug]}")
            else:
                seen[slug] = 0
                anchors.add(slug)
    cache[key] = anchors
    return anchors


def extract_targets(text):
    for n, line in body_lines(text):
        stripped = INLINE_CODE.sub(lambda m: " " * len(m.group(0)), line)
        for m in MD_LINK.finditer(stripped):
            yield n, m.group(1)
        for m in HTML_ATTR.finditer(stripped):
            val = m.group(1)
            if "," in val and " " in val.strip():  # srcset list
                for part in val.split(","):
                    part = part.strip().split(" ")[0]
                    if part:
                        yield n, part
            else:
                yield n, val


def check_file(root, rel, counts):
    path = root / rel
    problems = []
    text = path.read_text(encoding="utf-8", errors="replace")
    for n, target in extract_targets(text):
        if re.match(r"^[a-zA-Z][a-zA-Z0-9+.-]*:", target) or target.startswith("//"):
            continue
        counts["links"] += 1
        target = target.split("?", 1)[0] if not target.startswith("#") else target
        base, _, anchor = target.partition("#")
        base = urllib.parse.unquote(base)
        anchor = urllib.parse.unquote(anchor)
        if base:
            dest = (path.parent / base).resolve()
            if not dest.exists():
                problems.append(f"{rel}:{n}: missing target '{base}'")
                continue
        else:
            dest = path
        if anchor and anchor != "top" or (anchor == "top" and not base):
            if dest.is_file() and dest.suffix.lower() == ".md":
                counts["anchors"] += 1
                if anchor not in collect_anchors(dest):
                    problems.append(f"{rel}:{n}: missing anchor '#{anchor}' in "
                                    f"{base or rel}")
    return problems


def tracked_md(root, changed):
    files = set(run_git(root, "ls-files", "*.md"))
    if changed:
        c = set(run_git(root, "diff", "--name-only", "origin/main...HEAD"))
        c |= set(run_git(root, "diff", "--name-only", "HEAD"))
        files &= c
    return sorted(f for f in files
                  if not f.startswith(SKIP_PREFIXES) and (root / f).is_file())


def main(argv=None, root=None):
    argv = sys.argv[1:] if argv is None else argv
    if root is None:
        out = run_git(Path(__file__).resolve().parent, "rev-parse", "--show-toplevel")
        root = Path(out[0]) if out else Path.cwd()
    files = tracked_md(root, "--changed" in argv)
    counts = {"links": 0, "anchors": 0}
    problems = []
    for f in files:
        problems += check_file(root, f, counts)
    for p in problems:
        print(p)
    if problems:
        print(f"{len(problems)} problem(s) in {len(files)} file(s)")
        return 1
    print(f"OK: {len(files)} Markdown files, {counts['links']} links, "
          f"{counts['anchors']} anchors checked")
    return 0


if __name__ == "__main__":
    sys.exit(main())
