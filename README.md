<a id="top"></a>

<p align="center">
  <a href="https://github.com/MomoRC-tech"><img src="docs/images/momorc-brand.png" width="72" alt="MomoRC"></a>
</p>

<h1 align="center"><img src="docs/images/mosoarconnect-emblem.svg" width="36" alt=""> MoSoarConnect</h1>

<p align="center">Wi-Fi avionics bridge for OpenSoar</p>

<p align="center">
  <a href="docs/images/product-teaser.png"><img src="docs/images/product-teaser.png" width="100%" alt="Glider cockpit with MoSoarConnect behind the panel and OpenSoar on a phone. The bridge relays Classic FLARM traffic and position and Zander ZS1 flight and navigation data. Browser setup is available. Becker AR6201 standby tuning is planned."></a>
</p>

<a id="get-started"></a>

## 1. Get started

<p align="center">
<a href="docs/hardware/build-guide.md"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-build-dark.svg"><img src="docs/images/nav/card-build.svg" alt="Build one: parts to bench check" width="48%"></picture></a>
<a href="docs/manual/user-manual.md#quick-start"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-setup-dark.svg"><img src="docs/images/nav/card-setup.svg" alt="Set it up: Wi-Fi and OpenSoar in four steps" width="48%"></picture></a>
</p>
<p align="center">
<a href="docs/manual/user-manual.md#troubleshooting"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-use-dark.svg"><img src="docs/images/nav/card-use.svg" alt="Troubleshoot: connection and data problems" width="48%"></picture></a>
</p>

> [!NOTE]
> **Status:** The bridge has been bench-tested. The aircraft ground test is pending. See the [roadmap](docs/project/roadmap.md#work-packages) for current status.

> [!WARNING]
> Keep aircraft equipment disconnected during bench checks. Connecting the bridge in the aircraft needs separate approval and a check of the installed wiring and radio revision. Leave the existing installation in place as a backup.

<a href="#get-started"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/menu-readme-1-dark.svg"><img src="docs/images/nav/menu-readme-1.svg" alt="1 · Get started" height="30"></picture></a> <a href="#features"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/menu-readme-2-dark.svg"><img src="docs/images/nav/menu-readme-2.svg" alt="2 · Features" height="30"></picture></a> <a href="#developers"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/menu-readme-3-dark.svg"><img src="docs/images/nav/menu-readme-3.svg" alt="3 · For developers" height="30"></picture></a> <!-- page-menu -->

---

<a id="features"></a>

## 2. Features

<p align="center">
<a href="docs/manual/user-manual.md#connect-opensoar" title="Flight and navigation data from the Zander ZS1 and traffic from the Classic FLARM, shown in stock OpenSoar over Wi-Fi."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-instruments-dark.svg"><img src="docs/images/nav/feature-instruments.svg" alt="Instruments on your phone: Flight and navigation data from the Zander ZS1 and traffic from the Classic FLARM, shown in stock OpenSoar over Wi-Fi." width="48%"></picture></a>
<a href="docs/manual/user-manual.md#connect-opensoar" title="Coming soon: Becker AR6201 standby tuning from OpenSoar through its built-in AR62xx driver."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-radio-dark.svg"><img src="docs/images/nav/feature-radio.svg" alt="Radio from OpenSoar: Coming soon: Becker AR6201 standby tuning from OpenSoar through its built-in AR62xx driver." width="48%"></picture></a>
</p>
<p align="center">
<a href="docs/manual/user-manual.md#join-wifi" title="The bridge connects to OpenSoar by itself, so the phone keeps mobile internet for weather and live tracking."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-internet-dark.svg"><img src="docs/images/nav/feature-internet.svg" alt="Phone keeps its internet: The bridge connects to OpenSoar by itself, so the phone keeps mobile internet for weather and live tracking." width="48%"></picture></a>
<a href="docs/manual/user-manual.md#behaviour" title="After a power cut, a restart or a Wi-Fi gap the data returns in OpenSoar without touching the phone."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-reconnect-dark.svg"><img src="docs/images/nav/feature-reconnect.svg" alt="Reconnects by itself: After a power cut, a restart or a Wi-Fi gap the data returns in OpenSoar without touching the phone." width="48%"></picture></a>
</p>
<p align="center">
<a href="docs/manual/user-manual.md#restart" title="Self-checks restart a hung bridge, stuck apps are dropped, and new settings roll back unless you press Keep."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-recovery-dark.svg"><img src="docs/images/nav/feature-recovery.svg" alt="Recovers from faults: Self-checks restart a hung bridge, stuck apps are dropped, and new settings roll back unless you press Keep." width="48%"></picture></a>
<a href="docs/manual/user-manual.md#web-pages" title="Live status per instrument, settings, a data monitor and a log in the phone's browser; Detect finds the baud rate."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-browser-dark.svg"><img src="docs/images/nav/feature-browser.svg" alt="Setup in the browser: Live status per instrument, settings, a data monitor and a log in the phone's browser; Detect finds the baud rate." width="48%"></picture></a>
</p>
<p align="center">
<a href="docs/manual/user-manual.md#web-pages" title="Supply voltage in OpenSoar, a 12-hour voltage chart, chip temperature and a lifetime record of hours and extremes."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-health-dark.svg"><img src="docs/images/nav/feature-health.svg" alt="Health at a glance: Supply voltage in OpenSoar, a 12-hour voltage chart, chip temperature and a lifetime record of hours and extremes." width="48%"></picture></a>
</p>

---

<a id="developers"></a>

## 3. For developers

<p align="center">
<a href="docs/project/roadmap.md#work-packages"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-dev-roadmap-dark.svg"><img src="docs/images/nav/card-dev-roadmap.svg" alt="Roadmap and status" width="48%"></picture></a>
<a href="docs/README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-dev-docs-dark.svg"><img src="docs/images/nav/card-dev-docs.svg" alt="All documentation" width="48%"></picture></a>
</p>
<p align="center">
<a href="firmware/bridge/README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-dev-firmware-dark.svg"><img src="docs/images/nav/card-dev-firmware.svg" alt="Firmware and tools" width="48%"></picture></a>
</p>

Contributing? Start with the [work instructions](AGENTS.md). Earlier snapshots are in [GitHub Releases](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/releases).

<a id="ai-development-usage"></a>

### AI development usage

<!-- ai-usage-badges:start -->
<a href="#ai-development-usage"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/ai-usage/badges-dark.svg"><img src="docs/images/ai-usage/badges.svg" alt="AI tokens: 5.23B · Est. API cost: $1,982 · AI sessions: ≥547 · Est. active AI time: &gt;75 h · Bench test target: &gt;6 h"></picture></a>
<!-- ai-usage-badges:end -->

The usage totals summarize locally recorded Codex and Claude Code sessions attributed to this repository and its Git worktrees. Tokens include cache reads and writes. The estimated cost uses CodeBurn's API list prices in USD. Subscription billing is separate. Older logs and cloud-only sessions may be missing, so the snapshot can undercount usage.

<!-- ai-usage-coverage:start -->
Recorded activity 2025-12-19 to 2026-12-08 · Snapshot 2026-12-08.
<!-- ai-usage-coverage:end -->

The hour badges show an AI activity estimate through 2026-12-08 and a bench-testing target.

- **Active AI time** uses gaps between recorded events within Codex turns and Claude Code prompt-response activity, plus matched test-command intervals. Overlapping sessions count once. Ignoring gaps longer than 1–5 minutes gave roughly 80–95 elapsed hours. The estimate can include short waits.
- **Bench test target** is more than 6 h of cumulative testing, including upcoming runs.
- **Timed bench tests** counts about 3 h 18 min of distinct runs with explicit durations. It includes the heap soak, forwarding acceptance, and power-cut tests. Some tests ran unattended or overlapped with AI activity. [Source register entries S199, S235, S287, S291, S292, S294, S296, S300 and S301](docs/research/sources.md#source-register).

To refresh the usage totals, run `python -B tools/update_ai_usage.py` on the Windows PC with CodeBurn installed and review the README and SVG diff. The generator publishes aggregate values and dates only.

---

<kbd>[⬆️ Back to top](#top)</kbd>
