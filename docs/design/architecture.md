<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🏗️ Architecture

How the bridge is split up, which hardware is selected, and the decisions behind it.

> [!NOTE]
> **Status:** hardware design (ADR-04), update path (ADR-05) and schematic role (ADR-06) selected; radio path (ADR-01), bridge firmware baseline (ADR-02), supply-voltage report (ADR-07) and Bluetooth mode (ADR-08) selected. Building and testing are tracked in the [roadmap](../project/roadmap.md).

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
| Firmware | Yuri ESP-Serial-Bridge 130f731 as baseline ([ADR-02](#adr-02)), built in the steps of the [firmware plan](../project/roadmap.md#firmware-plan) |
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
| [ADR-08](#adr-08) | Bluetooth mode: NAV over BLE, RADIO over Classic on the original ESP32 | ✅ Selected |

<a id="adr-00"></a>

### 3.1 ADR-00 — repository as project record

One work queue: the [roadmap](../project/roadmap.md). Requirements live in [requirements](requirements.md), missing information in [open items](../project/open-items.md), evidence in [sources](../research/sources.md), design in this page and the hardware pages.

<a id="adr-01"></a>

### 3.2 ADR-01 — separate transparent radio path

**Selected** with the approved [firmware plan](../project/roadmap.md#firmware-plan). The radio gets its own bidirectional TCP endpoint (port 4352, as in today's OpenSoar entry) with a single owning client; all protocol and state handling stays in OpenSoar, and the bridge only forwards bytes.

<a id="adr-02"></a>

### 3.3 ADR-02 — firmware and reuse baseline

> [!TIP]
> **Selected:**
> - Base the bridge firmware on Yuri's ESP serial bridge 130f731 (MIT) and keep its license notice.
> - Keep the upstream features except UDP (removed, not implemented); removing another needs the owner's answer first.
> - Add the OTA loader's start-up, exclusive radio ownership, counted writes and a read-only status page.

Reviews: [adoption review](../research/reviews/2026-11-16-yuri-adoption.md), [first review](../research/reviews/2026-11-08-yuri-bridge.md). Steps and feature selections: [firmware plan](../project/roadmap.md#firmware-plan). WP4 uses the [built-in OpenSoar driver](../research/becker-driver.md#consequences).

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
> - Partition scheme **Minimal SPIFFS (1.9MB APP with OTA)**, `min_spiffs.csv`: two app slots of about 1.9 MB each (S94). OTA cannot change the partition table, so every later build uses the same scheme until the update-loader layout of [ADR-08](#adr-08) is flashed over USB.
> - Wi-Fi start-up ([R12](requirements.md#requirements)): join the configured network; if that fails, open the bridge's own password-protected hotspot. OTA works in both modes.
> - Every firmware image keeps an OTA receiver. The bridge firmware ([ADR-02](#adr-02)) uses ArduinoOTA with the same password and partition scheme.

| Item | Rule |
| --- | --- |
| Loader | [`firmware/ota-loader`](../../firmware/ota-loader/README.md), ArduinoOTA (S94). Tries the configured network for 15 s, then opens hotspot `WiFi-BridgeTom` at 192.168.4.1 (S96) |
| Bridge firmware | Same start-up and hotspot name; hotspot address 10.10.10.10, as on today's bridge ([configuration](../project/existing-installation.md#configuration)) |
| Availability | Wi-Fi mode: hotspot and OTA stay available as long as the bridge is powered. Bluetooth mode: only in the start window after a power-on ([ADR-08](#adr-08)) |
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

Steps and checks: [supply voltage](../project/roadmap.md#supply-voltage).

<a id="adr-08"></a>

### 3.9 ADR-08 — Bluetooth mode on the original ESP32

> [!TIP]
> **Selected:** option B of the [Bluetooth board options](../research/bluetooth-board.md#options).
> - **Links:** NAV (Zander, FLARM, supply voltage) over BLE with the Nordic UART service; RADIO (Becker) over the Classic Bluetooth serial port (SPP). One Bluedroid host on the original ESP32, both on its public address. Stock OpenSoar keeps a BLE and a Classic entry with the same address (S271) and receives both streams at once (S272).
> - **One radio per boot:** after a power-on the bridge opens a 30 s Wi-Fi window (settings page, OTA), then restarts into a Bluetooth-only boot that never starts Wi-Fi. Any other restart (software, watchdog, brown-out, crash) goes straight to Bluetooth.
> - **Flash layout with an update loader:** a small Wi-Fi update loader next to one large bridge slot, instead of two equal OTA slots, because the bridge image with Bluetooth fills 99.6 % of a Minimal SPIFFS slot (S275). The new layout needs one USB flash; sizes and the switch between loader and bridge follow in [package M](../project/roadmap.md#bluetooth-decision).
> - **Later route:** option D (one BLE link carrying both streams) needs an OpenSoar change (S271) and stays possible on a BLE-only board.

| Item | Reason |
| --- | --- |
| Restart between Wi-Fi and Bluetooth | Classic Bluetooth started after Wi-Fi in the same boot fails with page timeouts (S272); OTA uploads fail while Bluetooth runs (S272); with both radios on, free heap fell to 8 kB (S274) |
| NAV subscribe check | After a bridge restart OpenSoar may connect NAV without subscribing; the bridge closes such a link after 15 s, and both links return by themselves (S274) |
| Self-healing | Bluedroid crashed at start-up in 3 of 10 resets and came back after its own restart (S274); [self-healing per mode](../project/roadmap.md#bluetooth-decision) keeps this bounded |
| Toolchain | BluetoothSerial is deprecated in arduino-esp32 4.0 (S272): stay on 3.3.x |
| Version 2 board | The ESP32-C6 migration is parked; the C6 has no Classic Bluetooth ([migration](../project/roadmap.md#v2-migration)) |

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
