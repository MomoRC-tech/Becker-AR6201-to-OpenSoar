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

<a id="what-it-does"></a>

## 1. 🎯 What it does

| Device | What you get in OpenSoar |
| --- | --- |
| 📈 Glider computer: Zander ZS1 | Flight and navigation data |
| 📡 Collision warning: Classic FLARM | Traffic and position |
| 📻 Radio: Becker AR6201 | Dedicated TCP port, verified with a bench loop. The stock OpenSoar driver is selected for the [remaining radio checks](docs/project/open-items.md#software-and-acceptance) |

<a href="docs/manual/user-manual.md#web-pages"><img src="docs/images/status-start.png" width="220" align="right" alt="Status page on a phone: Zander, FLARM and Becker receiving, one app connected to each"></a>

Check and set it up from the phone's browser: live status per device, settings, a data monitor and a log ([web pages](docs/manual/user-manual.md#web-pages)).

<br clear="right">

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
