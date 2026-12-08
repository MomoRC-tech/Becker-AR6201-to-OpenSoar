<a id="top"></a>

# ✈️ Wi-Fi Bridge: Glider Avionics to OpenSoar

<!-- ai-usage-badges:start -->
<a href="#ai-development-usage"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/ai-usage/badges-dark.svg"><img src="docs/images/ai-usage/badges.svg" alt="AI tokens: 5.23B · Est. API cost: $1,982 · AI sessions: ≥547 · Est. active AI time: &gt;75 h · Bench test target: &gt;6 h"></picture></a>
<!-- ai-usage-badges:end -->

<p align="center">
  <a href="docs/images/product-teaser.png"><img src="docs/images/product-teaser.png" width="100%" alt="Your glider instruments. On your phone. Illustrated glider cockpit with a compact Wi-Fi Bridge tucked behind the instrument panel and a clearly labelled enlarged product view. Wi-Fi connects it to OpenSoar on a phone. Features: Classic FLARM traffic and position, Zander ZS1 flight and navigation data, planned Becker AR6201 radio standby tuning, and browser setup and monitoring."></a>
</p>

A small box behind the instrument panel reads the glider's instruments and sends their data over Wi-Fi to OpenSoar on a phone or tablet. No cable runs to the phone.

<a href="#features"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/menu-readme-1-dark.svg"><img src="docs/images/nav/menu-readme-1.svg" alt="1 · Features" height="30"></picture></a> <a href="#get-started"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/menu-readme-2-dark.svg"><img src="docs/images/nav/menu-readme-2.svg" alt="2 · Get started" height="30"></picture></a> <a href="#developers"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/menu-readme-3-dark.svg"><img src="docs/images/nav/menu-readme-3.svg" alt="3 · For developers" height="30"></picture></a> <!-- page-menu -->

---

<a id="features"></a>

## 1. ✨ Features

<p align="center">
<a href="docs/manual/user-manual.md#connect-opensoar" title="Flight and navigation data from the Zander ZS1 and traffic from the Classic FLARM, shown in stock OpenSoar over Wi-Fi."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-instruments-dark.svg"><img src="docs/images/nav/feature-instruments.svg" alt="Instruments on your phone: Flight and navigation data from the Zander ZS1 and traffic from the Classic FLARM, shown in stock OpenSoar over Wi-Fi." width="24%"></picture></a>
<a href="docs/manual/user-manual.md#connect-opensoar" title="The Becker AR6201 gets its own port; OpenSoar controls it with its built-in AR62xx driver."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-radio-dark.svg"><img src="docs/images/nav/feature-radio.svg" alt="Radio from OpenSoar: The Becker AR6201 gets its own port; OpenSoar controls it with its built-in AR62xx driver." width="24%"></picture></a>
<a href="docs/manual/user-manual.md#join-wifi" title="The bridge connects to OpenSoar by itself, so the phone keeps mobile internet for weather and live tracking."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-internet-dark.svg"><img src="docs/images/nav/feature-internet.svg" alt="Phone keeps its internet: The bridge connects to OpenSoar by itself, so the phone keeps mobile internet for weather and live tracking." width="24%"></picture></a>
<a href="docs/manual/user-manual.md#behaviour" title="After a power cut, a restart or a Wi-Fi gap the data returns in OpenSoar without touching the phone."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-reconnect-dark.svg"><img src="docs/images/nav/feature-reconnect.svg" alt="Reconnects by itself: After a power cut, a restart or a Wi-Fi gap the data returns in OpenSoar without touching the phone." width="24%"></picture></a>
</p>
<p align="center">
<a href="docs/manual/user-manual.md#restart" title="Self-checks restart a hung bridge, stuck apps are dropped, and new settings roll back unless you press Keep."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-recovery-dark.svg"><img src="docs/images/nav/feature-recovery.svg" alt="Recovers from faults: Self-checks restart a hung bridge, stuck apps are dropped, and new settings roll back unless you press Keep." width="24%"></picture></a>
<a href="docs/manual/user-manual.md#web-pages" title="Live status per instrument, settings, a data monitor and a log in the phone's browser; Detect finds the baud rate."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-browser-dark.svg"><img src="docs/images/nav/feature-browser.svg" alt="Setup in the browser: Live status per instrument, settings, a data monitor and a log in the phone's browser; Detect finds the baud rate." width="24%"></picture></a>
<a href="docs/manual/user-manual.md#web-pages" title="Supply voltage in OpenSoar, a 12-hour voltage chart, chip temperature and a lifetime record of hours and extremes."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-health-dark.svg"><img src="docs/images/nav/feature-health.svg" alt="Health at a glance: Supply voltage in OpenSoar, a 12-hour voltage chart, chip temperature and a lifetime record of hours and extremes." width="24%"></picture></a>
</p>

<p align="center"><sub>Hover a card for details, click it for the manual.</sub></p>

---

<a id="get-started"></a>

## 2. 🚀 Get started

<p align="center"><a href="docs/hardware/build-guide.md"><img src="docs/images/becker-bridge-exploded.gif" width="420" alt="Exploded-view loop of the bridge housing: the hood lifts off, then the RS-232 boards, ESP32, UBEC converter and MAX490 board rise out of the base tray and settle back"></a></p>

<p align="center">
<a href="docs/hardware/build-guide.md"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-build-dark.svg"><img src="docs/images/nav/card-build.svg" alt="Build one: parts to bench check" width="32%"></picture></a>
<a href="docs/manual/user-manual.md#quick-start"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-setup-dark.svg"><img src="docs/images/nav/card-setup.svg" alt="Set it up: Wi-Fi and OpenSoar in 4 steps" width="32%"></picture></a>
<a href="docs/manual/user-manual.md#behaviour"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-use-dark.svg"><img src="docs/images/nav/card-use.svg" alt="Use and fix: pages, behaviour, troubleshooting" width="32%"></picture></a>
</p>

> [!TIP]
> **Version 1** (ESP32, Wi-Fi) is complete and ready to build, with its own documentation and firmware:
>
> 📘 [Version 1 documentation](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/esp32-original-final/README.md) · 📖 [User manual](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/esp32-original-final/docs/manual/user-manual.md) · 🔧 [Build guide](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/esp32-original-final/docs/hardware/build-guide.md) · 📦 [Firmware image, build environment and release notes](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/releases/tag/esp32-original-final)

> [!WARNING]
> Keep aircraft equipment disconnected during bench checks. Connecting the bridge in the aircraft needs separate approval and a check of the installed wiring and radio revision. Leave the existing installation in place as a backup.

---

<a id="developers"></a>

## 3. 🧭 For developers

<p align="center">
<a href="docs/project/roadmap.md#work-packages"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-dev-roadmap-dark.svg"><img src="docs/images/nav/card-dev-roadmap.svg" alt="Roadmap and status: current focus, next steps" width="32%"></picture></a>
<a href="docs/README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-dev-docs-dark.svg"><img src="docs/images/nav/card-dev-docs.svg" alt="All documentation: design, research, sources" width="32%"></picture></a>
<a href="firmware/bridge/README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-dev-firmware-dark.svg"><img src="docs/images/nav/card-dev-firmware.svg" alt="Firmware and tools: build, upload, bench tests" width="32%"></picture></a>
</p>

> [!NOTE]
> **Status:** version 1 is frozen; the Wi-Fi bridge continues in bench acceptance, and Bluetooth mode is [parked](docs/project/bluetooth-parked.md). Current focus and remaining checks: [roadmap](docs/project/roadmap.md#work-packages).

Contributing, or working as a coding agent? Start with the [work instructions](AGENTS.md).

<a id="ai-development-usage"></a>

### AI development usage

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
