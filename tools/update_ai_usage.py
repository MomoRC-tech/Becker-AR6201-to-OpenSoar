"""Refresh the README's aggregate CodeBurn badges from local Windows session data."""

import json
import math
from datetime import date
from html import escape
from pathlib import Path
import re
import subprocess

from nav_graphics import THEMES, svg, text_width, tint, txt


ROOT = Path(__file__).resolve().parents[1]
ASSETS = "docs/images/ai-usage"
# Historical estimates documented in README.md. Refreshing CodeBurn totals leaves them fixed.
TIME_ESTIMATES = [("Est. active AI time", ">75 h"), ("Timed bench tests", ">3 h")]


def run(*args, cwd=None):
    result = subprocess.run(args, cwd=cwd, capture_output=True, check=True)
    return result.stdout.decode("utf-8-sig")


def codeburn_reports():
    install = run(
        "powershell.exe", "-NoProfile", "-Command",
        "(Get-AppxPackage -Name 'Codeburn.CodeBurn').InstallLocation",
    ).strip()
    cli = Path(install) / "app/resources/cli/dist/cli.js"
    if not install or not cli.is_file():
        raise ValueError("CodeBurn's Microsoft Store installation was not found.")

    worktrees = [
        Path(entry.removeprefix("worktree "))
        for entry in run("git", "worktree", "list", "--porcelain", "-z", cwd=ROOT).split("\0")
        if entry.startswith("worktree ")
    ]
    main = worktrees[0]
    paths = [main, *(path for path in worktrees[1:] if not path.is_relative_to(main))]
    filters = [item for path in paths for item in ("--project", str(path))]
    return [
        json.loads(run("node", str(cli), "report", "--format", "json", "-p", "lifetime",
                       "--provider", provider, *filters))
        for provider in ("codex", "claude")
    ]


def snapshot(reports):
    totals = [report["overview"] for report in reports]
    if any(report["periodKey"] != "lifetime" or report["currency"] != "USD" for report in reports):
        raise ValueError("Expected lifetime reports in USD. Set the CodeBurn currency to USD.")
    if any(total["calls"] <= 0 or not report["projects"] for total, report in zip(totals, reports)):
        raise ValueError("No project usage was returned for one or both agents.")

    tokens = sum(total["tokens"][key] for total in totals
                 for key in ("input", "output", "cacheRead", "cacheWrite"))
    cost = sum(total["cost"] for total in totals)
    sessions = sum(total["sessions"] for total in totals)
    if tokens <= 0 or sessions <= 0 or not math.isfinite(cost) or cost < 0:
        raise ValueError("CodeBurn returned invalid aggregate usage.")

    days = [date.fromisoformat(row["date"]) for report in reports for row in report["daily"]]
    prefix = "≥" if any(total["sessionCountBasis"] != "identity" for total in totals) else ""
    metrics = [("AI tokens", compact_tokens(tokens)), ("Est. API cost", f"${cost:,.0f}"),
               ("AI sessions", f"{prefix}{sessions:,}")]
    coverage = f"Recorded activity {min(days)} to {max(days)} · Snapshot {date.today()}."
    if any(report["unpricedModels"] for report in reports):
        coverage += " The estimate excludes unpriced usage."
    return metrics, coverage


def compact_tokens(tokens):
    for divisor, suffix in ((1_000_000_000, "B"), (1_000_000, "M"), (1_000, "K")):
        if tokens >= divisor:
            return f"{tokens / divisor:.2f}".rstrip("0").rstrip(".") + suffix
    return str(tokens)


def badge_row(metrics, theme):
    colors = THEMES[theme]
    body = []
    width = 0
    rows = (metrics[:3], metrics[3:]) if len(metrics) > 3 else (metrics,)
    tones = (("busy", "good", "ref"), ("use", "build"))
    for row_index, (row, row_tones) in enumerate(zip(rows, tones)):
        x, y = 0, row_index * 32
        for (label, value), tone in zip(row, row_tones):
            accent, fill = tint(tone, theme)
            label_width = math.ceil(text_width(label, 12)) + 19
            pill_width = label_width + math.ceil(text_width(value, 12, bold=True)) + 17
            body.extend([
                f'<rect x="{x + .5}" y="{y + .5}" width="{pill_width - 1}" height="25" rx="8" '
                f'fill="{fill}" stroke="{accent}" stroke-opacity=".55"/>',
                f'<circle cx="{x + 9}" cy="{y + 13}" r="2.5" fill="{accent}"/>',
                txt(x + 15, y + 17, label, 12, colors["ink"]),
                txt(x + label_width + 1, y + 17, value, 12, colors["ink"], bold=True),
            ])
            x += pill_width + 6
        width = max(width, x - 6)
    return svg(width, len(rows) * 32 - 6, body, alt_text(metrics), theme)


def alt_text(metrics):
    return " · ".join(f"{label}: {value}" for label, value in metrics)


def replace_block(readme, name, content, newline):
    start = f"<!-- {name}:start -->"
    end = f"<!-- {name}:end -->"
    block = newline.join((start, content, end))
    updated, count = re.subn(f"{start}.*?{end}", lambda _: block, readme, flags=re.DOTALL)
    if count != 1:
        raise ValueError(f"Expected one README block named {name}.")
    return updated


def main():
    try:
        metrics, coverage = snapshot(codeburn_reports())
        metrics.extend(TIME_ESTIMATES)
        path = ROOT / "README.md"
        readme = path.read_bytes().decode("utf-8")
        newline = "\r\n" if "\r\n" in readme else "\n"
        markup = (
            '<a href="#ai-development-usage"><picture>'
            f'<source media="(prefers-color-scheme: dark)" srcset="{ASSETS}/badges-dark.svg">'
            f'<img src="{ASSETS}/badges.svg" alt="{escape(alt_text(metrics))}"></picture></a>'
        )
        updated = replace_block(readme, "ai-usage-badges", markup, newline)
        updated = replace_block(updated, "ai-usage-coverage", coverage, newline)
        assets = ROOT / ASSETS
        assets.mkdir(parents=True, exist_ok=True)
        (assets / "badges.svg").write_text(badge_row(metrics, "light"), encoding="utf-8", newline="\n")
        (assets / "badges-dark.svg").write_text(badge_row(metrics, "dark"), encoding="utf-8", newline="\n")
        path.write_bytes(updated.encode("utf-8"))
    except subprocess.CalledProcessError as error:
        raise SystemExit(f"A local command failed with exit code {error.returncode}.") from None
    except (OSError, ValueError, KeyError) as error:
        raise SystemExit(str(error)) from None


if __name__ == "__main__":
    main()
