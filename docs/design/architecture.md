<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🏗️ Architecture

How the bridge is split up, which hardware is selected, and the decisions behind it.

> [!NOTE]
> **Status:** hardware design (ADR-04), update path (ADR-05) and schematic role (ADR-06) selected; radio path (ADR-01), bridge firmware baseline (ADR-02) and supply-voltage report (ADR-07) selected; per-app NMEA queue module (ADR-09) in firmware 0.5.34 (S294). Building and testing are tracked in the [roadmap](../project/roadmap.md).

<a href="#responsibilities"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-design-architecture-1-dark.svg"><img src="../images/nav/menu-design-architecture-1.svg" alt="1 · Who does what" height="30"></picture></a> <a href="#hardware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-design-architecture-2-dark.svg"><img src="../images/nav/menu-design-architecture-2.svg" alt="2 · Hardware — one ESP32" height="30"></picture></a> <a href="#decisions"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-design-architecture-3-dark.svg"><img src="../images/nav/menu-design-architecture-3.svg" alt="3 · Decisions" height="30"></picture></a> <!-- page-menu -->

Related: 🔌 [Signal wiring](../hardware/wiring.md) · ⚡ [Power and grounding](../hardware/power.md) · 🧱 [Modules and parts](../hardware/modules.md) · 🎯 [Requirements](requirements.md)

---

<a id="responsibilities"></a>

## 1. 🧩 Who does what

| Component | Responsibility |
| --- | --- |
| 📱 OpenSoar | Understands the radio protocol: builds frames, converts channels, tracks radio state and replies |
| 🧠 ESP32 bridge | Forwards bytes unchanged; keeps radio, navigation and diagnostic traffic on separate paths; reports its own supply voltage on a separate port ([ADR-07](#adr-07)) |
| 📡📈 Navigation | FLARM and Zander send data to the bridge; no return lines to either instrument |
| 📻 Radio interface | ESP32 UART ↔ 5 V MAX490 RS-422 board ([details](../hardware/modules.md#rs422-board)) |

---

<a id="hardware"></a>

## 2. 🔧 Hardware — one ESP32

| Item | Selection |
| --- | --- |
| Board | AZ-Delivery ESP32 WROOM dev module |
| Zander, FLARM | 2 × Hailege H-1-0290 RS-232 modules at 3.3 V |
| Becker | 5 V MAX490 RS-422 board; receiver output to the ESP32 through a 2.2 kΩ / 3.3 kΩ divider |
| UARTs | UART0 (remapped) Zander, UART1 FLARM, UART2 Becker |
| Supply | 12 V battery → supply fuse → Hobbywing UBEC at 5 V → ESP32 and MAX490; ESP32 3.3 V → RS-232 modules |
| Supply voltage sense | 100 kΩ / 10 kΩ divider from the 12 V input to GPIO34 (ADC1) ([circuit](../hardware/power.md#voltage-sense)) |
| Firmware | Yuri ESP-Serial-Bridge 130f731 as baseline ([ADR-02](#adr-02)), built in the steps of the [firmware plan](../project/firmware-plan.md) |
| OpenSoar review baseline | 7.46.26, `b2e745cfddfe0150f6ed7db467ac18c321b38d01` (S09) |

Pin-by-pin details: [signal wiring](../hardware/wiring.md) and [power and grounding](../hardware/power.md). Today's installation: [existing installation](../project/existing-installation.md).

---

<a id="decisions"></a>

## 3. 📝 Decisions

| ADR | Decision | State |
| --- | --- | --- |
| [ADR-00](#adr-00) | The repository is the project record | ✅ Selected |
| [ADR-01](#adr-01) | Separate, transparent radio path | ✅ Selected |
| [ADR-02](#adr-02) | Firmware and reuse baseline | ✅ Selected |
| [ADR-03](#adr-03) | New hardware; existing setup kept as backup | ✅ Selected |
| [ADR-04](#adr-04) | Bench hardware and power path | ✅ Selected |
| [ADR-05](#adr-05) | Update path and Wi-Fi start-up | ✅ Selected |
| [ADR-06](#adr-06) | KiCad schematic as a derived view of the pin tables | ✅ Selected |
| [ADR-07](#adr-07) | Supply voltage as OpenVario data on its own port | ✅ Selected |
| ADR-08 | Reserved for the parked Bluetooth decision ([parked work](../project/bluetooth-parked.md)) | 🧊 Parked |
| [ADR-09](#adr-09) | Per-app NMEA queue as a socket-free module | ✅ Selected; in 0.5.34 (S294) |

<a id="adr-00"></a>

### 3.1 ADR-00 — repository as project record

One work queue: the [roadmap](../project/roadmap.md). Requirements live in [requirements](requirements.md), missing information in [open items](../project/open-items.md), evidence in [sources](../research/sources.md), design in this page and the hardware pages.

<a id="adr-01"></a>

### 3.2 ADR-01 — separate transparent radio path

**Selected** with the approved [firmware plan](../project/firmware-plan.md). The radio gets its own bidirectional TCP endpoint (port 4352, as in today's OpenSoar entry) with a single owning client; all protocol and state handling stays in OpenSoar, and the bridge only forwards bytes.

<a id="adr-02"></a>

### 3.3 ADR-02 — firmware and reuse baseline

> [!TIP]
> **Selected:**
> - Base the bridge firmware on Yuri's ESP serial bridge 130f731 (MIT) and keep its license notice.
> - Keep the upstream features except UDP (removed, not implemented); removing another needs the owner's answer first.
> - Add the OTA loader's start-up, exclusive radio ownership, counted writes and a read-only status page.

Reviews: [adoption review](../research/reviews/2026-11-16-yuri-adoption.md), [first review](../research/reviews/2026-11-08-yuri-bridge.md). Steps and feature selections: [firmware plan](../project/firmware-plan.md). WP4 uses the [built-in OpenSoar driver](../research/becker-driver.md#consequences).

<a id="adr-03"></a>

### 3.4 ADR-03 — new hardware, existing setup as backup

**Selected.** One new ESP32 with its own interfaces, power and internal wiring. Reuse the existing Becker and Zander harnesses from their [loose bridge-side ends](../project/existing-installation.md#equipment). Preserve the existing bridge electronics, firmware and configuration as a backup.

<a id="adr-04"></a>

### 3.5 ADR-04 — bench hardware and power path

> [!TIP]
> **Selected:**
> - ESP32, two Hailege RS-232 modules and the Hobbywing UBEC at 5 V.
> - Becker: 5 V MAX490 board; receiver output to GPIO16 through a 2.2 kΩ / 3.3 kΩ divider; J1-21 bonded directly (no resistor) to the board ground by a separate wire; bridge supply ground to the radio's supply ground point; cable shield to J1-11 at the radio end only; GPIO17 drives DI directly. The measured QYF-998 board holds DI high during reset (S145).
> - UART plan: UART0 (remapped) Zander, UART1 FLARM, UART2 Becker.
> - Power protection: supply fuse plus the UBEC's reverse-input protection; [fuse selection](../project/open-items.md#bench-hardware).

Parts: [parts list](../hardware/modules.md#parts-list).

<a id="adr-05"></a>

### 3.6 ADR-05 — update path and Wi-Fi start-up

> [!TIP]
> **Selected:**
> - Flash an OTA loader once over USB on the bench; all later firmware goes over Wi-Fi ([R13](requirements.md#requirements)). Built with Arduino-ESP32, like both firmware candidates, which include ArduinoOTA (S95).
> - Partition scheme **Minimal SPIFFS (1.9MB APP with OTA)**, `min_spiffs.csv`: two app slots of about 1.9 MB each (S94). OTA cannot change the partition table, so every later build uses the same scheme.
> - Wi-Fi start-up ([R12](requirements.md#requirements)): join the configured network; if that fails, open the bridge's own password-protected hotspot. OTA works in both modes.
> - Every firmware image keeps an OTA receiver. The bridge firmware ([ADR-02](#adr-02)) uses ArduinoOTA with the same password and partition scheme.

| Item | Rule |
| --- | --- |
| Loader | [`firmware/ota-loader`](../../firmware/ota-loader/README.md), ArduinoOTA (S94). Tries the configured network for 15 s, then opens hotspot `WiFi-BridgeTom` at 192.168.4.1 (S96) |
| Bridge firmware | Same start-up and hotspot name; hotspot address 10.10.10.10, as on today's bridge ([configuration](../project/existing-installation.md#configuration)) |
| Availability | Hotspot and OTA stay available as long as the bridge is powered |
| Board setting | ESP32 Dev Module, partition scheme as above; PlatformIO: `board_build.partitions = min_spiffs.csv` |
| Credentials | Bridge firmware: one set of public default logins in `config.h`, the same in every build ([default logins](../manual/user-manual.md#logins)); no network built in, it is set on the settings page and stored on the ESP32. The hotspot password is changeable there; a different OTA password needs a local build. The OTA loader's [hotspot-only build](../../firmware/ota-loader/README.md#variants) uses the same defaults. The bench-only build `bench-open` drops the OTA password ([firmware](../../firmware/bridge/README.md#build)) |
| Recovery | An image without OTA, or one that fails at boot, needs USB: hood and USB cap off ([power rules](../hardware/power.md#supply)) |

Bench step: [bring-up](../hardware/wiring.md#bring-up) step 3.

<a id="adr-06"></a>

### 3.7 ADR-06 — KiCad schematic as a derived view

> [!TIP]
> **Selected:**
> - The pin tables in [signal wiring](../hardware/wiring.md) and [power and grounding](../hardware/power.md) own every connection. The KiCad schematic is a derived view; on a mismatch the tables win and the schematic is fixed.
> - KiCad project in `electronics/schematic/`, next to `cad/`. Wiring only: no footprints, no PCB.
> - The [schematic page](../hardware/schematic.md) shows the exported sheet and points to the two pin-table pages; it holds no pin tables of its own.
> - The images generated by `tools/diagrams.py` stay, including supply and ground.

| Item | Rule |
| --- | --- |
| Layout | One sheet with all boards; every connection drawn as a visible wire |
| Net names | As written in the pin tables (for example `5V-J`, `GND-J`) |
| Module symbols | One project library; pin names as on the delivered boards' silkscreen ([modules](../hardware/modules.md)) |
| Check after each change | ERC with zero errors; export the netlist and compare it with the tables, net by net, using a checklist per sheet. A comparison script only if manual checks become a burden |
| Not committed | KiCad local files: `.kicad_prl`, `*-backups/`, `fp-info-cache`, `*.lck` |

<a id="adr-07"></a>

### 3.8 ADR-07 — supply voltage as OpenVario data on its own port

> [!TIP]
> **Selected:**
> - The ESP32 measures its 12 V input with its own ADC through a divider ([circuit](../hardware/power.md#voltage-sense)); no extra module.
> - The bridge sends the value as an OpenVario sentence, `$POV,V,<volts>*<checksum>`, once per second on a fourth TCP port. OpenSoar reads it with its existing OpenVario driver (S122); no OpenSoar change.
> - The forwarded Zander, FLARM and Becker ports stay byte-exact and free of protocol handling ([R03](requirements.md#requirements)). Generated data never goes into a forwarded stream.

| Item | Rule |
| --- | --- |
| Fields | `V` only. Fields the Zander supplies (pressure, airspeed, vario) are never sent, so no source competes with it |
| Port | Default 4353, editable on the settings page like the other ports; several clients |
| From OpenSoar | The OpenVario driver sends MacCready, ballast, bugs and polar (S122). The bridge reads and discards them |
| No reading | No sentence while the sensor is switched off or the value is implausible, so OpenSoar shows no value instead of a wrong one |
| Later sensors | Further measured values use the same port and the same rules, each with its own approval |

Steps and checks: [supply voltage](../project/firmware-plan.md#supply-voltage).

<a id="adr-09"></a>

### 3.9 ADR-09 — per-app NMEA queue as a socket-free module

> [!TIP]
> **Selected:**
> - The per-app queue and its rules (plain cut, line resync and skip, stall and memory-guard timing) move out of `bridge.ino` into a header-only module, `firmware/bridge/app_queue.h`, with no sockets, globals or `millis()` inside.
> - The loop task keeps the socket work: sending, `client.stop()` and the log lines.
> - Forwarding stays byte-exact ([R03](requirements.md#requirements)); the move changes no behaviour.

| Item | Rule |
| --- | --- |
| Interface | A queue object that owns its buffer: `push` (plain cut, Becker), `pushNav` (line resync and skip, Zander and FLARM), `data`/`len` and `consume` for the socket side, `stalled(now, ms)` and `idle(now, ms)` with the time and limit as arguments |
| Stall close | The module decides that an app is stalled; the loop closes the socket and logs it |
| Memory | One queue per connected app from the heap, as now; an app is refused when there is no room. The slots become typed `AppQueue*` pointers instead of `void*` and the `queueOf` macro |
| Host test | `tools/host_app_queue/app_queue_test.cpp`, built like the [settings test](../../tools/host_settings/settings_test.cpp) and run in CI. One case per rule: plain cut, skip to the next line end, give up after `NAV_RESYNC_MAX`, data without line ends, stall close, memory-guard idle |
| Current behaviour | The test pins today's behaviour, including the resync give-up that queues data from mid-line and `skipped` set to 1 after a cut. Any change to these is a separate increment |
| Out of scope | The supply-voltage port's own stall timer (`supply.h`) stays; it can move with the app session module (WP12 candidate 1) |
| Release | New firmware version; CI build of both variants, [loop check](../../firmware/bridge/README.md#loop-check), resource-table row and a 5-minute bench acceptance run ([test plan](../project/testing.md)) |
| Implemented | Firmware 0.5.34, 2026-12-08: host test in CI, loop check and 5-minute acceptance run the same as 0.5.33 (S294) |

Steps and checks: [WP12](../project/work-packages.md#engineering-skills).

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
