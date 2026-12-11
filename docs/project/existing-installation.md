<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🛩️ Existing installation

What is already in the glider (a DG200): Zander and FLARM → an ESP32 Wi-Fi bridge → OpenSoar. The Becker radio is not connected to it. Keep the existing bridge electronics, firmware and configuration as a backup ([ADR-03](../design/architecture.md#adr-03)); reuse the existing Becker and Zander harnesses for the new bridge.

> [!NOTE]
> **Status:** based on Tom's report (S21), four photos (S13) and the owner's harness clarification (S36); nothing measured. Missing facts: [installed equipment](open-items.md#installed-equipment). Full assessment: [2026-11-09 review](../research/reviews/2026-11-09-installation-claims.md).

<a href="#equipment"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-existing-installation-1-dark.svg"><img src="../images/nav/menu-project-existing-installation-1.svg" alt="1 · Equipment" height="30"></picture></a> <a href="#configuration"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-existing-installation-2-dark.svg"><img src="../images/nav/menu-project-existing-installation-2.svg" alt="2 · OpenSoar configuration" height="30"></picture></a> <a href="#photos"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-existing-installation-3-dark.svg"><img src="../images/nav/menu-project-existing-installation-3.svg" alt="3 · Photos" height="30"></picture></a> <!-- page-menu -->

> [!WARNING]
> Keep logs, device identifiers, credentials and configuration backups out of this public repository.

---

<a id="equipment"></a>

## 1. 🧰 Equipment

| Item | What is known | Source |
| --- | --- | --- |
| 📻 Radio | Becker AR6201-(022), ETSO-2C37e/2C38e; matches the Issue 06 manual | S21, S10 |
| 📈 Zander | ZS1; its FLARM input is unused. Output at **4800 baud** in the glider: captured with 0 checksum errors on 2026-12-11 after the owner changed the bridge setting from the 19200 default | S21, S325 |
| 📡 FLARM | Classic FLARM, IGC series 6 | S21, S23 |
| 🧠 ESP32 | WROOM-family board with micro-USB and BOOT/RST buttons | S13 |
| 🔁 Converter | Blue "RS422 TO TTL" board with Y/Z/B/A terminals (not connected to the radio) | S13 |
| 🔋 Power | 12 V → Hobbywing UBEC 3A → ESP32; FLARM and Zander have their own supplies | S21 |
| 🔌 Wiring | Partly visible in the photos; two unmatched wiring sketches (S25). Whether there is an RS-232 converter is not known | S13, S25 |
| 🔌 Becker and Zander harness ends | Existing harnesses are to be reused. The owner reports twisted-pair wires and GND wires ending loose at the bridge, with no bridge-side connectors | S36 |
| 📶 Navigation | Zander and FLARM data reach OpenSoar | S21 |

---

<a id="configuration"></a>

## 2. 🌐 OpenSoar configuration

As reported by Tom (S21, S213):

| Device | TCP endpoint | OpenSoar driver |
| --- | --- | --- |
| 📈 Zander | `10.10.10.10:10110` | `Zander / SDI` |
| 📡 FLARM | `10.10.10.10:2000` | `FLARM` |
| 📻 Becker | `10.10.10.10:4352` | `AR62xx` — entry only, the radio is not connected |

All three are *TCP client* entries; the Becker entry is disabled. The phone has no internet while it is on the bridge's Wi-Fi (S213).

S24 lists the Zander fields used by the review baseline, OpenSoar 7.46.26 (S09).

---

<a id="photos"></a>

## 3. 📷 Photos

Four private photos from Tom (S13). They show what is visible only — no wiring can be traced end to end.

| Photo | What is visible | What it tells us |
| --- | --- | --- |
| P1 | Blue "RS422 TO TTL" board, screw terminals Y/Z/B/A, VCC/GND at the header; chip marking unreadable | A full-duplex RS-422 module; how it is wired to the radio or ESP32 cannot be seen |
| P2 | HOBBYWING UBEC with "3A" marking, blue jumper, stripboard, soldered wires | Probably the bridge's regulator; jumper setting and output voltage unknown |
| P3 | ESP32 board, module marked ESP-WROOM-32, micro-USB, BOOT/RST, pin labels, wiring | A classic ESP32-WROOM board; exact board type and pin use unknown |
| P4 | Wider view: board, green enclosure, partly covered cable assembly | Assembly context only; covered joints hide the wiring |

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
