<a id="top"></a>

# ✈️ Wi-Fi Bridge: Glider Avionics to OpenSoar

<p align="center">
  <a href="docs/images/product-teaser.png"><img src="docs/images/product-teaser.png" width="100%" alt="Your glider instruments. On your phone. Illustrated glider cockpit with a compact Wi-Fi Bridge tucked behind the instrument panel and a clearly labelled enlarged product view. Wi-Fi connects it to OpenSoar on a phone. Features: Classic FLARM traffic and position, Zander ZS1 flight and navigation data, planned Becker AR6201 radio standby tuning, and browser setup and monitoring."></a>
</p>

A small ESP32 box in the glider collects data from the cockpit instruments and sends it over Wi-Fi to OpenSoar on a phone or tablet. No cables run to the phone.

<a id="versions"></a>

> [!IMPORTANT]
> **Version 1: ESP32 Wi-Fi bridge (firmware 0.5.30, housing v19)** is finished and frozen with its own documentation and software. Use these links to build or run it:
>
> 📘 [Version 1 documentation](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/esp32-original-final/README.md) · 📖 [User manual](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/esp32-original-final/docs/manual/user-manual.md) · 🔧 [Build guide](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/esp32-original-final/docs/hardware/build-guide.md) · 📦 [Firmware image, build environment and release notes](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/releases/tag/esp32-original-final)
>
> This page and `main` describe **version 2** in development: an ESP32-C6 board with Bluetooth.

<p align="center">
<a href="docs/manual/user-manual.md"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-use-dark.svg"><img src="docs/images/nav/card-use.svg" alt="Use the bridge: connect, pages, behaviour" width="32%"></picture></a>
<a href="docs/hardware/build-guide.md"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-build-dark.svg"><img src="docs/images/nav/card-build.svg" alt="Build one: parts to bench check" width="32%"></picture></a>
<a href="docs/README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/card-reference-dark.svg"><img src="docs/images/nav/card-reference.svg" alt="Reference: design, project, research" width="32%"></picture></a>
</p>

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
<a href="docs/project/roadmap.md#bluetooth-decision" title="Version 2 on an ESP32-C6: Bluetooth LE instead of Wi-Fi, about 40 mA instead of 79 mA at 12 V."><picture><source media="(prefers-color-scheme: dark)" srcset="docs/images/nav/feature-bluetooth-dark.svg"><img src="docs/images/nav/feature-bluetooth.svg" alt="Bluetooth mode: Version 2 on an ESP32-C6: Bluetooth LE instead of Wi-Fi, about 40 mA instead of 79 mA at 12 V." width="24%"></picture></a>
</p>

<p align="center"><sub>Hover a card for details, click it for the manual.</sub></p>

---

<a id="status"></a>

## 2. 🚦 Status

> [!NOTE]
> **Status:** bench hardware bring-up is complete. Firmware 0.5.29 passed the hotspot phone reconnect, Becker loop and one-hour forwarding checks. Version 1 is frozen ([links](#versions)); version 2 with an ESP32-C6 board and Bluetooth runs on `main`. [Remaining bench checks](docs/project/roadmap.md#firmware-plan)

---

<a id="safety"></a>

## 3. ⚠️ Safety

> [!WARNING]
> Keep aircraft equipment disconnected during bench checks. Aircraft connection requires separate approval and verification of the installed wiring and radio revision. The existing installation stays untouched as a backup.

Working on the repository? Read the [work instructions](AGENTS.md) first.

---

<kbd>[⬆️ Back to top](#top)</kbd>
