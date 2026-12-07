<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 💻 Bridge firmware plan

How the bridge firmware (WP6) was built step by step, and the proposals that follow from it.

> [!NOTE]
> **Status:** WP6 is complete; its state is in the [roadmap](roadmap.md#work-packages). [Chip temperature calibration](#temperature-calibration) is a proposal only.

<a href="#target"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-firmware-plan-1-dark.svg"><img src="../images/nav/menu-project-firmware-plan-1.svg" alt="1 · Target" height="30"></picture></a> <a href="#upstream-features"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-firmware-plan-2-dark.svg"><img src="../images/nav/menu-project-firmware-plan-2.svg" alt="2 · Upstream features" height="30"></picture></a> <a href="#steps"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-firmware-plan-3-dark.svg"><img src="../images/nav/menu-project-firmware-plan-3.svg" alt="3 · Steps" height="30"></picture></a> <a href="#firmware-reference"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-firmware-plan-4-dark.svg"><img src="../images/nav/menu-project-firmware-plan-4.svg" alt="4 · Firmware reference" height="30"></picture></a> <a href="#temperature-calibration"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-firmware-plan-5-dark.svg"><img src="../images/nav/menu-project-firmware-plan-5.svg" alt="5 · Proposed chip temperature calibration" height="30"></picture></a> <a href="#ram-trim"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-firmware-plan-6-dark.svg"><img src="../images/nav/menu-project-firmware-plan-6.svg" alt="6 · RAM trim (step 6)" height="30"></picture></a> <!-- page-menu -->

---

> [!TIP]
> **Selected:** build the bridge firmware (WP6) from Yuri's ESP-Serial-Bridge 130f731 ([ADR-02](../design/architecture.md#adr-02), [review](../research/reviews/2026-11-16-yuri-adoption.md)), in small steps.

<a id="target"></a>

## 1. 🎯 Target

One Arduino sketch in `firmware/bridge/`, built like the [OTA loader](../../firmware/ota-loader/README.md): same toolchain, partition scheme and OTA upload; public default logins in `config.h`.

| From | Link | To |
| --- | --- | --- |
| 📈 Zander | UART0, return line not wired | 🧠 Bridge firmware |
| 📡 FLARM | UART1, return line not wired | 🧠 Bridge firmware |
| 📻 Becker | UART2 both ways, RS-422 | 🧠 Bridge firmware |
| 🔋 12 V supply | Divider, GPIO34 | 🧠 Bridge firmware |
| 🧠 Bridge firmware | TCP: navigation to several clients, radio to one owner, supply voltage | 📱 OpenSoar |
| 🧠 Bridge firmware | HTTP status page | 🌐 Browser |

| Part | Plan |
| --- | --- |
| Zander, FLARM | Both directions stay in the firmware, as upstream: several TCP clients. The transmit direction uses GPIO33 (Zander) and GPIO27 (FLARM), the pins [signal wiring](../hardware/wiring.md#overview) leaves free. No return line is wired today; one can be added later without a firmware change |
| Board | The bench ESP32, updated over Wi-Fi; no second board |
| Hotspot address | 10.10.10.10, as on today's bridge, so the OpenSoar device entries fit both bridges ([ADR-05](../design/architecture.md#adr-05)) |
| TCP ports | Today's ports, so the OpenSoar device entries stay the same: Zander 10110, FLARM 2000, Becker 4352 ([configuration](existing-installation.md#configuration)). Supply voltage 4353, new ([step 3d](#supply-voltage)) |
| Becker (RS-422) | Both ways on UART2 ↔ its own TCP port ([ADR-01](../design/architecture.md#adr-01)). TCP only. One client owns the radio. The bridge closes the radio owner's socket when it sees that phone leave the hotspot. Short TCP keepalive applies to every app port (S191). On write overflow or a stall, the bridge closes the radio session to preserve frame integrity |
| Bridge dials the app | The bridge connects to OpenSoar's *TCP port* entries so the app can replace a stale session after a power cut or Wi-Fi gap (S200, S204). [Setup](../manual/user-manual.md#connect-opensoar) · [Dial targets and retries](../../firmware/bridge/README.md#project-settings) |
| Slow apps | Navigation apps skip data under backpressure and disconnect after 60 s without progress. Becker closes the session on overflow to preserve frame integrity. [Forwarding behavior](../../firmware/bridge/README.md#project-settings) |
| Status page | Read-only page on port 80 plus `/api/status` as JSON ([R14](../design/requirements.md#requirements)): firmware version, uptime, Wi-Fi mode and phone signal ([R10](../design/requirements.md#requirements)), and per device the baud rate, bytes, time since last data, clients and errors. Served from its own low-priority task, so it cannot hold up forwarding. Open to everyone on the bridge's Wi-Fi while it is read-only |
| Wi-Fi and OTA | The loader's start-up (network, then hotspot) is the only Wi-Fi mode; OTA gets its password ([ADR-05](../design/architecture.md#adr-05)) |
| Log output | Upstream `DEBUG` serial output removed (owner, 2026-12-08), because UART0 serves the Zander. Log lines and the ESP32 system messages go to the [web log](#web-log) instead, never to a UART |
| Kept from upstream | Everything except UDP, the single-mode Wi-Fi, ESP8266 support and classic Bluetooth, which the owner removed. Every further removal needs the owner's answer first; [selections](#upstream-features) below |
| Kept simple | Arduino-ESP32 core libraries only. Settings stored on the ESP32, saved warnings in LittleFS. Forwarded instrument data stays separate from the bridge voltage report ([ADR-07](../design/architecture.md#adr-07)) |

---

<a id="upstream-features"></a>

## 2. 🧩 Upstream features

> [!TIP]
> **Selected:** keep the upstream features except those removed below. Ask the owner before removing any other.

| Upstream feature | Selection |
| --- | --- |
| Transmit direction on the RS-232 ports | Keep for Zander and FLARM |
| Network only / hotspot only (`MODE_STA`, `MODE_AP`) | Removed by the owner, 2026-12-05; the bridge always joins the network, then opens the hotspot ([ADR-05](../design/architecture.md#adr-05)) |
| UDP | Not implemented: removed by the owner, 2026-11-17. OpenSoar connects by TCP; broadcast over Wi-Fi lost single datagrams on the bench (S112) |
| Classic Bluetooth serial (`BLUETOOTH`) | Removed by the owner, 2026-12-07: it was off and never ran on this firmware. Bluetooth mode is [parked](bluetooth-parked.md) and does not use it |
| ESP8266 support | Removed by the owner, 2026-12-07: it could no longer be built since `MODE_STA_AP` became the only mode. The firmware is ESP32 only; the upstream branches remain in [Yuri's project](https://github.com/yuri-rage/ESP-Serial-Bridge) |
| `BATTERY_SAVER` | Removed by the owner, 2026-12-08, with the other build switches (WP12 candidate 6). Transmit-power measurements: S284 |

---

<a id="steps"></a>

## 3. 🪜 Steps

Each step: build, upload over Wi-Fi, check, update the owning pages, commit.

| # | Step | Needs | Done when |
| :-: | --- | --- | --- |
| 1 | ✅ **Baseline.** Import the upstream sketch unchanged with its MIT license; set the project pins, ports and hotspot address; add a build script | PC only | Done: [`firmware/bridge/`](../../firmware/bridge/README.md) builds with the pinned toolchain (S104). Not uploaded: the upstream start-up has no hotspot fallback and no OTA password ([R13](../design/requirements.md#requirements)) |
| 2 | ✅ **Project settings.** Pins, baud rates and ports; add the loader's Wi-Fi start-up and the OTA password; log output off; fix `BATTERY_SAVER` | Bench ESP32, one jumper wire or a USB RS-232 adapter | First upload. Test data arrives byte for byte on the receiving port: looped from the Zander output pin to the FLARM input and back the other way, or fed in at the DE-9. OTA works in both Wi-Fi modes, with the hotspot at its new address. Done (S105, S106): accepted by the owner without OTA over the hotspot, which the bench PC cannot reach; OTA over the network passed |
| 3 | ✅ **Status page.** Read-only page and JSON | Bench ESP32, phone | The page shows live counters on the phone; the step 2 check passes with the page open. Done (S107) |
| 3a | ✅ **Settings page.** [Settings and automatic rollback](#settings-page) | Bench ESP32, phone | Settings survive restart and OTA, temporary port changes revert, and reset restores defaults (S109–S111, S162). Firmware 0.5.8 stores the active and rollback settings together and reports failed writes. See [power-loss check](open-items.md#software-and-acceptance) |
| 3b | ✅ **Data monitor.** Live view of the bytes from and to each device on its own page `/monitor`, [design](#data-monitor) | Bench ESP32, phone, PC | Looped test data appears on the monitor in the right port and direction, NMEA as readable lines and radio bytes as hex; Pause and Download work; the loop test passes with the monitor open; nothing is collected while no one watches. Done (S112): byte-exact with the monitor open. Pause and Download still to try on a phone |
| 3c | ✅ **Web log.** Event log page `/log` with level and source filters, Copy and Save, kept across a restart, [design](#web-log) | Bench ESP32, phone, PC | Start-up, Wi-Fi, app, radio and settings events appear with the right level and source; the filters, Copy and Save work on the phone; lines from before a restart stay readable with the reset reason; the loop test passes with the log open; nothing reaches a UART. Done (S116–S118); Copy and Save still to try on a phone |
| 3d | ✅ **Supply voltage.** Measure the 12 V input and send it to OpenSoar on its own port, with a chart, [design](#supply-voltage). Wired bridge: XCSoar display, chart retention, sensor switch and screenshots checked (S158). Calibration survived OTA (S142). The XT30 meter check covers 12 V (S142). Bench step 13 used the supply display up to 18 V (S148) and was accepted by the owner without the meter comparison (S175). A voltage client stayed connected during the wired FLARM feed and radio loop (S159) | Standalone ESP32 with the divider on a breadboard, bench supply, multimeter, phone with XCSoar or OpenSoar (same OpenVario voltage parsing, S155) | Readings match the meter at 7, 12, 14.6 and 20 V within about ±0.1 V after calibration (error table recorded); the OpenVario device on port 4353 shows the voltage in XCSoar or OpenSoar; the chart shows the minutes since start and survives a restart; with the sensor switched off nothing is sent; calibration survives a restart and an OTA update; the loop test passes with the voltage port connected; new page screenshots |
| 3e | **Chip temperature.** Show the ESP32's own temperature on the status page and in the web log; no shutdown, [firmware](../../firmware/bridge/README.md#chip-temperature). Standalone reading, log and loop checked (S132). The wired bridge completed a [two-hour FLARM load and cold-start reference](../../firmware/bridge/README.md#thermal-bench) (S167–S169). Pre-Wi-Fi reading and startup series verified on 0.5.9 (S170). [Per-board calibration proposal](#temperature-calibration) | Standalone ESP32, phone; wired bridge for the heat check | The page and `/api/status` show a value or *no reading*; the log has the first reading; the loop test passes; new page screenshots. In the [heat check](open-items.md#housing) the chip reading is logged next to the measured temperatures. Warning level 100 °C by owner decision, firmware 0.5.6 (S142) |
| 3f | **Lifetime record** survives power cuts. [Firmware reference](../../firmware/bridge/README.md#lifetime-record) | Bench ESP32 | Start count and record persistence checked with the write load (S134) |
| 3g | **Saved log** keeps warnings, errors and starts through power cuts. [Firmware reference](../../firmware/bridge/README.md#saved-log) | Bench ESP32 | Save, clear and persistence checked with the write load (S135) |
| 3h | ✅ **Restart from the web.** The settings page restarts with stored settings. A restart during a trial counts as a start without *Keep*. | Bench ESP32, PC | Settings preserved and start count advanced (S178). The owner later removed the settings login (S191) |
| 4 | ✅ **Radio port.** Single owner with dead-owner check, counted writes. Standalone TCP ownership, clean close and byte-exact loopback checked (S114) | Wired bench bridge; [bus-level test](../hardware/wiring.md#bus-test): DE-9 breakout with the radio loop, RS-232 source; serial-feed mode in the test script | Through the radio loop every byte value, bursts and split writes return unchanged; the Zander and FLARM inputs pass the RS-232 feed; nothing arrives after a restart; a second client is refused; after the owner's Wi-Fi is cut, a new client gets the radio port within 45 s; navigation data keeps flowing. Done: radio loop, ownership, restart and dead-owner takeover (S150); RS-232 feed on both inputs, also while an app holds the radio port (S153) |
| 4a | ✅ **Bridge dials the app.** Automatic phone learning, dial status and reconnect are implemented. Hotspot reconnect passed on 0.5.29 with stock OpenSoar (S233–S234). | Bench bridge, stock OpenSoar | Fresh data returns automatically on the phone |
| 5 | ✅ **Bench acceptance.** Accepted by the owner, 2026-12-07. On 0.5.29, hotspot phone reconnect and Becker DE-9 handover passed, as did one hour of forwarding with both navigation inputs, the Becker loop and supply telemetry at 160 MHz (S233–S235). 0.5.30 turns mDNS back on (S252). On 0.5.30 the 60 s stall rule closed a stalled Linux client while the normal readers stayed byte-exact; Windows and silent clients are closed earlier by TCP (S236, S254). In network mode the bench PC got fresh data back by itself after a web restart and after the app was closed (S255). On 0.5.32 the phone had web access over mobile data while OpenSoar received fresh GPS on the hotspot (S285). | Finished bridge, bench PC, two serial sources | The PC recovers automatically in network mode. Normal readers get every expected byte under load and the bridge stays up. [Acceptance checklist](open-items.md#software-and-acceptance) |
| 6 | ✅ **RAM trim.** Smaller bridge buffers, longer history in the browser, [details](#ram-trim). Accepted by the owner, 2026-12-07, on 0.5.33; the slow radio echoes, also on 0.5.32, came from the test phone's [Bluetooth retries](../manual/user-manual.md#troubleshooting) (S286–S288) | Bench bridge, bench PC, phone | About 13 kB more free heap at idle; the 30-minute acceptance run, monitor and log tests pass; browser history survives a reload; new page screenshots |

> [!WARNING]
> Use the jumper loop only while GPIO16, GPIO26 and GPIO32 are not yet soldered to the MAX490 or the RS-232 modules. Once they are, the module output and the jumper would drive the same pin against each other: use the [bus-level test](../hardware/wiring.md#bus-test) at the DE-9 instead.

Later, each needing its own approval: firmware upload from the browser, contributing general fixes back to [Yuri's project](https://github.com/yuri-rage/ESP-Serial-Bridge) (for example the Arduino-ESP32 3.x `accept()` rename). Keep each such fix in its own commit so it can be offered upstream.

---

<a id="firmware-reference"></a>

## 4. 📚 Firmware reference

| Feature | Reference |
| --- | --- |
| <a id="settings-page"></a> Settings and automatic rollback | [Settings](../../firmware/bridge/README.md#settings-page) |
| <a id="data-monitor"></a> Data monitor | [Monitor](../../firmware/bridge/README.md#data-monitor) |
| <a id="web-log"></a> Web log | [Logging and export](../../firmware/bridge/README.md#web-log) |
| <a id="supply-voltage"></a> Supply voltage | [Voltage report](../../firmware/bridge/README.md#supply-voltage), [circuit](../hardware/power.md#voltage-sense), [bench step 13](../hardware/wiring.md#bring-up) |

---

<a id="temperature-calibration"></a>

## 5. 🌡️ Proposed chip temperature calibration

| Step | Planned behaviour |
| --- | --- |
| Prepare | Leave the bridge unpowered until it reaches the local air temperature. Measure beside the bridge, or mark the reference as an estimate. A unit warmed by an earlier run or direct sun needs a fresh soak. |
| Review | In authenticated Settings, show this boot’s pre-Wi-Fi reading, its capture time and the subsequent 10 s readings through 120 s. The later samples show warm-up and scatter. Use the first valid **pre-Wi-Fi** sample as the reference. A missing pre-Wi-Fi value or a software restart requires a new cold power-on. |
| Calibrate | Enter the local temperature in °C, identify it as measured or estimated and confirm the unit was cold. Preview the signed offset: **reference air °C − raw pre-Wi-Fi °C**. Bind the preview to this boot and recheck it on save. |
| Apply | On explicit save, store one optional `chip_offset_c` for this board in the existing settings store, with its reference and source. Show **estimated chip °C = raw chip °C + offset** alongside the raw reading. Preserve raw history, lifetime records and the existing raw warning thresholds. Offer clear/recalibrate and keep existing boards uncalibrated until saved. |
| Verify | Repeat cold starts at a measured room temperature and check repeatability. Try both offset signs, an estimated reference, missing samples, warm reboot, reboot between preview and save, persistence through restart/OTA and clear. An independent second temperature reference checks how well one offset holds across temperatures. |

Planning only. No additional hardware cost to use the existing sensor.

---

<a id="ram-trim"></a>

## 6. 🧠 RAM trim (step 6)

Most RAM goes to the Wi-Fi and TCP stack; its packet buffers cause the short heap dips (S199). The bridge's own fixed buffers can shrink because the browser keeps the longer history while a page is open. Static RAM per buffer: S186; 0.5.31 already shares the status task's scratch buffers (about 3.7 kB); the monitor slots are taken only while the page is watched since 0.5.21.

| Part | Bridge RAM | Browser |
| --- | --- | --- |
| UART receive buffer | 4 kB → one second of data per port, at least 2 kB and at most 4 kB: saves 6 kB of heap at up to 19200 baud | — |
| Web log | Error, Warning and Info 96 → 64 lines, Debug 48 → 16: saves about 7.4 kB of `.noinit` RAM. Keep 64 lines: they are the only history from before the page was opened and across a restart | Keep up to 10,000 lines |
| Data monitor | 64 → 32 slots while watched (14.6 → 7.3 kB), reads up to 5 ms apart share a slot, poll every 0.5 s instead of 1 s | Keep up to 5,000 lines |
| Both pages | — | Store the collected lines in the browser's local storage so a reload or closed tab keeps them; ask before leaving only if storing failed; **Clear** empties the stored copy |

Checks: lowest free heap from `/api/heapdiag` before and after, the [wired acceptance run](../../firmware/bridge/README.md#slow-app-check) with zero UART errors, `tools/monitor_test.py` and `tools/log_test.py`, a reload on the phone with the history kept, and new page screenshots.

> [!TIP]
> Acceptance runs are 30 minutes until the bridge is final; extended runs follow at the end of development.

Results: memory and pages S286, forwarding and radio delay S287, figures per build in the [resource table](../../firmware/bridge/README.md#build).

---

<a href="work-packages.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/foot-prev-docs-project-work-packages-dark.svg"><img src="../images/nav/foot-prev-docs-project-work-packages.svg" alt="Previous: Planned work packages" width="49%"></picture></a> <a href="testing.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/foot-next-docs-project-testing-dark.svg"><img src="../images/nav/foot-next-docs-project-testing.svg" alt="Next: Test strategy" width="49%"></picture></a> <!-- page-footer -->

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
