<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🗺️ Roadmap

The single work queue: which work package comes next and what finishes it.

> [!NOTE]
> **Status:** WP3 bench hardware is complete (S175). **Current focus:** gate V2 of the [version 2 migration](#v2-migration): on the C6 the second Bluetooth link to one phone stayed down for 25 min to over 2 h in three of five tries, even with a delay accepted (S267, S269, S270); RADIO pairing works with both Android prompts accepted (S270); option B (NAV over BLE, RADIO over Classic on the original ESP32) works on the bench (S272); the owner chooses a fallback ([open item 15](open-items.md#software-and-acceptance)); WP6 step 5 (mobile-internet check on the hotspot) finishes on the original bridge. The 0.5.29 hotspot phone reconnect, Becker loop and one-hour forwarding checks passed (S233–S236); on 0.5.30 stalled clients are closed (S254) and the bench PC recovers in network mode (S255). The original ESP32 design is frozen in the release [`esp32-original-final`](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/releases/tag/esp32-original-final); the second iteration (ESP32-C6, [Bluetooth mode](#bluetooth-decision)) runs on `main`.

<a href="#work-packages"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-1-dark.svg"><img src="../images/nav/menu-project-roadmap-1.svg" alt="1 · Work packages" height="30"></picture></a> <a href="#firmware-plan"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-2-dark.svg"><img src="../images/nav/menu-project-roadmap-2.svg" alt="2 · Bridge firmware plan" height="30"></picture></a> <a href="#milestones"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-3-dark.svg"><img src="../images/nav/menu-project-roadmap-3.svg" alt="3 · Milestones" height="30"></picture></a> <a href="#v2-migration"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-4-dark.svg"><img src="../images/nav/menu-project-roadmap-4.svg" alt="4 · Version 2 migration (ESP32-C6)" height="30"></picture></a> <a href="#test-coverage"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-5-dark.svg"><img src="../images/nav/menu-project-roadmap-5.svg" alt="5 · Test coverage for the software phase" height="30"></picture></a> <!-- page-menu -->

Related: ❓ [Open items](open-items.md) · 🎯 [Requirements](../design/requirements.md)

---

<a id="work-packages"></a>

## 1. 📦 Work packages

| Package | Status | Next step | Done when |
| --- | --- | --- | --- |
| **WP10 Version 2 board** | 🟡 **Current focus** | Gate V2 not passed: second link to one phone not bounded (S270); RADIO pairing works (S270); option B works on the bench (S272). Owner decision in [open item 15](open-items.md#software-and-acceptance); see [migration](#v2-migration) | [V10](#v2-migration) release published |
| WP11 Persistent telemetry and diagnostics | ⬜ Planned | After the C6 Wi-Fi and RAM baselines (V5–V6), confirm Classic FLARM output and the OTA partition budget. [Work package](#persistent-telemetry) | Retained data is readable on the bridge and offline, and logging and export pass the forwarding, power-cut and BLE startup-window checks |
| WP12 Matt Pocock engineering skills | ⬜ Planned | Verify the plugin in Codex and Claude Code, then run a read-only firmware review. [Work package](#engineering-skills) | Both agents load the skills and follow Becker’s project rules. The review identifies any changes worth proposing in a roadmap package |
| WP6 Bridge firmware | 🟡 Open | Check mobile internet on the hotspot. See [step 5](#firmware-plan) | Automatic recovery and simultaneous wired forwarding are verified in the required modes |
| WP1 Installed equipment | 🟡 Photos and equipment report reviewed ([review](../research/reviews/2026-11-09-installation-claims.md)) | Get the [installed-equipment facts](open-items.md#installed-equipment) from Tom | Inventory, connector map and navigation baseline complete |
| WP0 Documentation | ✅ Done — [user manual](../manual/user-manual.md), [build guide](../hardware/build-guide.md) and [documentation index](../README.md) with generated navigation graphics (`tools/nav_graphics.py`) | — | — |
| WP3 Hardware | ✅ Done — replacement roof-grille hood CAD and slice checked (S205), [physical comparison pending](open-items.md#housing). Original [housing](../hardware/housing.md) accepted for the bench prototype (S93, S156); bench bridge built and all [bench checks](../hardware/wiring.md#bring-up) 1–13 passed or closed by the owner (S141–S161, S175) | — | Wiring design complete, bench bridge built and all bench checks passed |
| WP2 Interfaces and protocol | ⏸️ Tandem operation documented (S163). [Standby tuning](../design/requirements.md#requirements) deferred pending protocol evidence | See [protocol evidence](open-items.md#software-and-acceptance) | Matching settings, framing and reply rules confirmed |
| WP4 OpenSoar integration | 🟡 [Built-in Becker AR62xx driver](../research/becker-driver.md#consequences) selected | Check the stock Android app over TCP with navigation connected | Radio behaviour checked on the Becker front panel, local controls and navigation work |
| WP5 Host tests | Stock driver send behaviour characterised with synthetic frames (S12) | Compare against captures from the installed app during WP4 | Frame length and bytes checked against independent protocol evidence |
| WP8 Aircraft integration | ⬜ Later | Needs separate approval and the [installation items](open-items.md#bench-hardware) | Installation, protection and approval requirements met |
| WP9 Device profiles | 🟡 [Profiles](#device-profiles) and optional [navigation detection](#navigation-detection) in firmware 0.5.7 (S115, S154) | Replace the candidate preset values once the [installed settings](open-items.md#installed-equipment) are known; check them on the wired bridge | Presets and manual settings work on compatible ports, survive restart and OTA, and preserve existing configurations |

### 1.1 Work loop

For each step:

```mermaid
flowchart LR
    A[Read the current state] --> B[Choose one small change]
    B --> C[Do it]
    C --> D[Check it]
    D --> E[Update the page that owns it]
    E --> F[Commit and push]
    F -.-> A
```

<a id="device-profiles"></a>

### 1.2 Device profiles (WP9)

- Choose an instrument preset per port on the [settings page](#settings-page) to fill in its baud rate and serial frame. Use **Custom** for manual values. Keep the TCP port editable independently so the OpenSoar connection can stay the same.
- First presets: Zander ZS1, Classic FLARM and Becker AR6201, with the candidate values from `config.h` until the installed settings are verified. The page shows each port's wiring and offers presets only where wiring and direction fit ([firmware](../../firmware/bridge/README.md#settings-page)). Candidate additions are LXNAV S80/S100, PowerFLARM Fusion, TQ KRT2 and f.u.n.k.e. ATR833, subject to model and interface checks.
- Keep device protocol handling in OpenSoar and retain [one writer on the dedicated radio port](../design/architecture.md#adr-01).

<a id="navigation-detection"></a>

### 1.3 Navigation baud and protocol detection (WP9)

Firmware 0.5.7 adds **Detect** to the two RS-232 inputs on the [settings page](../../firmware/bridge/README.md#settings-page). The radio uses its existing preset or manual settings.

| Check | Coverage |
| --- | --- |
| Recognition | Three matching sentences at one setting. Zander, FLARM, both protocols, generic NMEA, undecodable activity or silence (S22–S24, S154). |
| Settings | The scan restores the original UART before review. The user can copy the suggestion into the form, adjust it or discard it. TCP ports and other edits stay independent. |
| Bench acceptance | [Wired scan checks](../../tools/nav_scan_test.py) and remaining instrument checks in S154 and [installed equipment](open-items.md#installed-equipment). |

<a id="engineering-skills"></a>

### 1.4 Engineering skills pilot (WP12)

1. Install the [Matt Pocock plugin](https://github.com/mattpocock/skills#installation-30-second-setup) in the working Codex and Claude Code environments. Open a fresh Becker session in each and verify skill discovery and the existing [project rules](../../AGENTS.md) and [domain configuration](../agents/domain.md).
2. Run `improve-codebase-architecture` as a read-only review of `firmware/bridge/`. Limit the review to three candidates. For each, identify the concrete problem, smallest proposed change, and regression check. Discuss findings before editing any tracked file or creating a GitHub issue.
3. Keep the C6 migration on its planned sequence. Consider a local board-specific extraction during V5 if the port needs it, and verify both board builds and byte-exact forwarding. Consider broader refactors after the V5–V6 baselines. Use `tdd` for one agreed firmware behavior at a time in WP11.

---

<a id="firmware-plan"></a>

## 2. 💻 Bridge firmware plan

> [!TIP]
> **Selected:** build the bridge firmware (WP6) from Yuri's ESP-Serial-Bridge 130f731 ([ADR-02](../design/architecture.md#adr-02), [review](../research/reviews/2026-11-16-yuri-adoption.md)), in small steps.

### 2.1 Target

One Arduino sketch in `firmware/bridge/`, built like the [OTA loader](../../firmware/ota-loader/README.md): same toolchain, partition scheme and OTA upload; public default logins in `config.h`.

```mermaid
flowchart LR
    Z[📈 Zander] -->|UART0, return line not wired| B
    F[📡 FLARM] -->|UART1, return line not wired| B
    R[📻 Becker] <-->|UART2 both ways, RS-422| B
    B[🧠 Bridge firmware] <-->|TCP, several clients| O[📱 OpenSoar]
    B <-->|TCP, one owner| O
    V[🔋 12 V supply] -->|divider, GPIO34| B
    B -->|TCP, voltage| O
    B -->|HTTP status page| W[🌐 Browser]
```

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
| Log output | Upstream `DEBUG` switch off, because UART0 serves the Zander. Log lines and the ESP32 system messages go to the [web log](#web-log) instead, never to a UART |
| Kept from upstream | Everything except UDP, which the owner removed. Every further removal needs the owner's answer first; [selections](#upstream-features) below |
| Kept simple | Arduino-ESP32 core libraries only. Settings stored on the ESP32, saved warnings in LittleFS. Forwarded instrument data stays separate from the bridge voltage report ([ADR-07](../design/architecture.md#adr-07)) |

<a id="upstream-features"></a>

### 2.2 Upstream features

> [!TIP]
> **Selected:** keep the upstream features except UDP. Ask the owner before removing any other.

| Upstream feature | Selection |
| --- | --- |
| Transmit direction on the RS-232 ports | Keep for Zander and FLARM |
| Network only / hotspot only (`MODE_STA`, `MODE_AP`) | Removed by the owner, 2026-12-05; the bridge always joins the network, then opens the hotspot ([ADR-05](../design/architecture.md#adr-05)) |
| UDP | Not implemented: removed by the owner, 2026-11-17. OpenSoar connects by TCP; broadcast over Wi-Fi lost single datagrams on the bench (S112) |
| Bluetooth | Classic Bluetooth stays disabled. The build refuses the radio port as its target. See the [BLE operating mode decision](#bluetooth-decision) |
| ESP8266 support | Keep the upstream branches unchanged. Project additions (radio port rules, status page) are ESP32 only; the ESP8266 build is not tested |
| `BATTERY_SAVER` | Keep, and fix it so the switch really lowers the Wi-Fi transmit power; off by default |

### 2.3 Steps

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
| 5 | 🟡 **Bench acceptance.** On 0.5.29, hotspot phone reconnect and Becker DE-9 handover passed, as did one hour of forwarding with both navigation inputs, the Becker loop and supply telemetry at 160 MHz (S233–S235). 0.5.30 turns mDNS back on (S252). On 0.5.30 the 60 s stall rule closed a stalled Linux client while the normal readers stayed byte-exact; Windows and silent clients are closed earlier by TCP (S236, S254). In network mode the bench PC got fresh data back by itself after a web restart and after the app was closed (S255). Mobile internet on the hotspot is next. | Finished bridge, bench PC, two serial sources | The PC recovers automatically in network mode. Normal readers get every expected byte under load and the bridge stays up. [Acceptance checklist](open-items.md#software-and-acceptance) |
| 6 | ⬜ **RAM trim.** Smaller bridge buffers, longer history in the browser, [plan](#ram-trim) | Bench bridge, bench PC, phone | About 13 kB more free heap at idle; the one-hour acceptance run, monitor and log tests pass; browser history survives a reload; new page screenshots |

> [!WARNING]
> Use the jumper loop only while GPIO16, GPIO26 and GPIO32 are not yet soldered to the MAX490 or the RS-232 modules. Once they are, the module output and the jumper would drive the same pin against each other: use the [bus-level test](../hardware/wiring.md#bus-test) at the DE-9 instead.

Later, each needing its own approval: firmware upload from the browser, contributing general fixes back to [Yuri's project](https://github.com/yuri-rage/ESP-Serial-Bridge) (for example `BATTERY_SAVER` and the Arduino-ESP32 3.x `accept()` rename). Keep each such fix in its own commit so it can be offered upstream.

### 2.4 Firmware reference

| Feature | Reference |
| --- | --- |
| <a id="settings-page"></a> Settings and automatic rollback | [Settings](../../firmware/bridge/README.md#settings-page) |
| <a id="data-monitor"></a> Data monitor | [Monitor](../../firmware/bridge/README.md#data-monitor) |
| <a id="web-log"></a> Web log | [Logging and export](../../firmware/bridge/README.md#web-log) |
| <a id="supply-voltage"></a> Supply voltage | [Voltage report](../../firmware/bridge/README.md#supply-voltage), [circuit](../hardware/power.md#voltage-sense), [bench step 13](../hardware/wiring.md#bring-up) |

---

<a id="temperature-calibration"></a>

### 2.5 Proposed chip temperature calibration

| Step | Planned behaviour |
| --- | --- |
| Prepare | Leave the bridge unpowered until it reaches the local air temperature. Measure beside the bridge, or mark the reference as an estimate. A unit warmed by an earlier run or direct sun needs a fresh soak. |
| Review | In authenticated Settings, show this boot’s pre-Wi-Fi reading, its capture time and the subsequent 10 s readings through 120 s. The later samples show warm-up and scatter. Use the first valid **pre-Wi-Fi** sample as the reference. A missing pre-Wi-Fi value or a software restart requires a new cold power-on. |
| Calibrate | Enter the local temperature in °C, identify it as measured or estimated and confirm the unit was cold. Preview the signed offset: **reference air °C − raw pre-Wi-Fi °C**. Bind the preview to this boot and recheck it on save. |
| Apply | On explicit save, store one optional `chip_offset_c` for this board in the existing settings store, with its reference and source. Show **estimated chip °C = raw chip °C + offset** alongside the raw reading. Preserve raw history, lifetime records and the existing raw warning thresholds. Offer clear/recalibrate and keep existing boards uncalibrated until saved. |
| Verify | Repeat cold starts at a measured room temperature and check repeatability. Try both offset signs, an estimated reference, missing samples, warm reboot, reboot between preview and save, persistence through restart/OTA and clear. An independent second temperature reference checks how well one offset holds across temperatures. |

Planning only. No additional hardware cost to use the existing sensor.

<a id="ram-trim"></a>

### 2.6 Planned RAM trim (step 6)

Most RAM goes to the Wi-Fi and TCP stack; its packet buffers cause the short heap dips (S199). The bridge's own fixed buffers can shrink because the browser keeps the longer history while a page is open. Static RAM per buffer: S186; 0.5.31 already shares the status task's scratch buffers (about 3.7 kB); the monitor slots are taken only while the page is watched since 0.5.21.

| Part | Bridge RAM | Browser |
| --- | --- | --- |
| UART receive buffer | 4 kB → 2 kB per port, still about 1 s at 19200 baud: saves 6 kB of heap | — |
| Web log | Error, Warning and Info 96 → 64 lines, Debug 48 → 16: saves about 7.4 kB of `.noinit` RAM. Keep 64 lines: they are the only history from before the page was opened and across a restart | Keep up to 10,000 lines (today 1,500) |
| Data monitor | 64 → 32 slots while watched (14.6 → 7.3 kB) and poll every 0.5 s instead of 1 s, so a poll interval plus a short stall still fits | Keep up to 5,000 lines (today 600) |
| Both pages | — | Store the collected lines in the browser's local storage so a reload or closed tab keeps them; ask before leaving with unsaved lines (not reliable on phone browsers); **Clear** empties the stored copy |

Checks: lowest free heap from `/api/heapdiag` before and after, the [one-hour wired acceptance run](../../firmware/bridge/README.md#slow-app-check) with zero UART errors, `tools/monitor_test.py` and `tools/log_test.py`, a reload on the phone with the history kept, and new page screenshots.

Planning only: implement after the owner releases the step.

---

<a id="milestones"></a>

## 3. 🏁 Milestones

| Milestone | Reached when | Status |
| --- | --- | --- |
| M1 | Installed equipment and interfaces are understood | ⬜ Open |
| M2 | Hardware design and driver plan are selected | 🟡 Housing and wiring validated on the bench (WP3). Fuse and F1 holder are [open](open-items.md#bench-hardware) |
| M3 | Bench ESP32 updatable over Wi-Fi: OTA loader flashed over USB, joins the configured network or opens its hotspot, and accepts an OTA upload in both modes ([ADR-05](../design/architecture.md#adr-05), [bring-up](../hardware/wiring.md#bring-up) step 3) | ✅ Done (S97–S99); hotspot OTA accepted on the fallback test and a phone join, without an upload over the hotspot |
| M4 | Software verified | ⬜ Open. Closes with the Wi-Fi bridge accepted in WP6 step 5. |

<a id="bluetooth-decision"></a>

### 3.1 Bluetooth or Wi-Fi mode

**Goal:** one firmware that runs either as the pure Wi-Fi bridge or as a Bluetooth LE bridge with Wi-Fi off, chosen by a stored setting without flashing. OTA and the settings page stay available in both modes. Purpose: lower energy use at the 12 V input in Bluetooth mode.

> [!TIP]
> **Selected design:**
> - **One image with both radios.** The mode is chosen at start-up, and only one radio runs. In Wi-Fi mode Bluetooth is never started, and its memory is released.
> - **Setting "Data link: Wi-Fi / Bluetooth"** on the settings page. Saving restarts the bridge into the new mode, as every settings save does today. The mode setting is not on trial. A save that changes the mode and Wi-Fi settings together is refused.
> - **Start window in Bluetooth mode, after a power-on only.** The bridge opens its hotspot at its fixed address, without joining a network. The settings page and OTA stay available for 120 s, counted from the moment both are ready. An accepted upload gets a grace period to finish. Then Wi-Fi goes off and Bluetooth starts. After a software, watchdog or brown-out restart, the bridge goes straight to Bluetooth. Way back to Wi-Fi: power on and choose Wi-Fi in the window. No Bluetooth command and no button.
> - **Self-healing per mode.** Checks that need Wi-Fi run only in Wi-Fi mode. Bluetooth mode gets its own heartbeat and a bounded restart. If Bluetooth fails to start, or several starts fail in a row, the bridge stays in Wi-Fi mode until the next power-on and logs it.
> - **Two Bluetooth identities in Bluetooth mode.** **NAV**, a public address, carries Zander, FLARM and LK8EX1 voltage. **RADIO**, a bonded random static address, carries Becker AR62xx ([link design](../research/bridge-firmware.md#ble-all-data), S248). Needs a Bluetooth 5 board with two advertising sets ([Bluetooth board](../research/bluetooth-board.md), S257). RADIO accepts writes only over the encrypted link of the bonded phone. Without bonding, a random address does not reconnect after a phone reboot (S251).

**Order:** the two cheap risk checks E0 and S come before any firmware integration. Stage S failed on the original ESP32 (S257); the stages continue on the Waveshare ESP32-C6 dev board in the order of the [version 2 migration](#v2-migration). The [stage details](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/6) are in issue #6. M4 can close with Wi-Fi only.

| Stage | Work | Exit check |
| --- | --- | --- |
| ✅ **0. Build fit** | NimBLE-Arduino 2.5.2 next to the Wi-Fi bridge (S250) | 72.3 % of the OTA slot, IRAM 91.5 % |
| ✅ **1a. Random address** | Test image with OTA window on the assembled bridge, Pixel 4a, stock OpenSoar (S251) | Reconnect after a phone reboot passes when bonded and with a public address, fails when unbonded |
| ✅ **E0. Energy spot check** | Bridge input current on the lab supply: 0.5.30 in the hotspot with the phone connected, against the stage 1a test image connected over Bluetooth (S256) | About 79 mA in the hotspot, about 40 mA over Bluetooth at 12 V: about 0.47 W (49 %) less. The owner selected the integration |
| ❌ **S. Two identities** | Test image with OTA window: NAV and RADIO with synthetic data on one controller. Advertise both in turn while neither is connected, then only the missing one | Not passed on the original ESP32 (S257) or the ESP32-C6 dev board (S267, S269, S270): with one link up, the controller ignores the phone's connection to the second identity; it came up after an address change in two tries, but stayed down for 25 min to over 2 h in three (S270); two links from two different clients work at once. RADIO pairing works once both Android prompts are accepted (S270). Owner decision in [open item 15](open-items.md#software-and-acceptance) |
| ⬜ **R. RAM baseline** | See [RAM in Bluetooth mode](#ble-ram) | Numeric limits per mode recorded |
| ⬜ **M. Mode framework** | In separate increments on `main`, each with its own check: (1) mode setting and switch; (2) start window per the design above; (3) Wi-Fi off and Bluetooth on, releasing the unused radio's memory; (4) self-healing per mode; (5) settings, status and log pages, with the four page screenshots. Bluetooth still sends test data | Switching both ways without flashing. OTA in the window, also with an upload started near the deadline and one interrupted. A software restart goes straight to Bluetooth. Wi-Fi mode passes its regression checks unchanged. Within the RAM limits |
| ⬜ **1b. Real data** | NAV and RADIO with real data. OpenSoar shows GPS, traffic, a changing Zander value and supply voltage. NAV rejects writes | Reconnect by itself after phone reboot, bridge power-on, software restart, app restart, Bluetooth off/on and range loss. Times measured from restored availability (target 30 s) and, separately, the data gap from power-on. Bonding: first pairing, re-pairing, bond loss on either side, phone replacement. The phone does not stay on the start window hotspot |
| ⬜ **2. Wired bench** | Both serial sources and the Becker DE-9 loop for one hour, at MTU 23 and the negotiated MTU (two 19,200-baud feeds need about 190 notifications per second at 20 bytes). Sequence gaps, back-pressure, a slow subscriber, RADIO disconnect mid-frame. Radio safety: no corrupt, incomplete, misrouted or stale frame reaches the radio UART | As stage 1b, under load, within the RAM limits. The radio check on the loop is byte-exact; tuning the real radio is a separate acceptance, after the OpenSoar AR62xx fix (S253) |
| ⬜ **3. Energy check** | Short [energy check](#ble-energy) with real data | Bluetooth value and the saving against Wi-Fi on the power page |
| ⬜ **4. Adoption** | User manual for both modes, including OpenSoar setup and pairing. The owner approves Bluetooth mode as an addition to the transparent TCP path of [ADR-01](../design/architecture.md#adr-01) | Owner approves the release |

<a id="ble-ram"></a>

**RAM in Bluetooth mode (stage R, repeated after M, 1b and 2).** Internal RAM limits this design. IRAM is 91.5 % used, and only 11 kB are left (S250); code linked into IRAM cannot be freed at run time. Wi-Fi packet buffers already cause heap dips (S199).

| Step | Work |
| --- | --- |
| Measure | Static DRAM and IRAM per build (0.5.30, Bluetooth build). At run time, in each mode, idle and under load: lowest free byte-addressable internal heap and largest free block (S186 method), allocation failures, stack high-water marks of the Bluetooth host and bridge tasks. With Wi-Fi off, `/api/heapdiag` is unavailable, so the values are kept through a restart and read in the next start window. Measure separately what releasing the unused radio, the web server, mDNS and OTA returns |
| Find consumers | Bluetooth controller and host, NimBLE settings (connections, bonds, MTU, attribute table), Wi-Fi buffers, bridge buffers, web pages, IRAM contents (map file) |
| Options | For each, the expected saving, effort and risk. Candidates: release Bluetooth memory in Wi-Fi mode; tighter NimBLE limits (2 connections, few bonds); the planned [RAM trim](#ram-trim); moving code out of IRAM. Last resort: an ESP-IDF build with a custom configuration, an owner decision |
| Limits | Numbers per case (Wi-Fi under load, start window with OTA, handoff, two Bluetooth links under load): minimum free heap and largest block, derived from the observed dips and above the 16 kB app guard; an IRAM floor; the 85 % slot limit |
| Act | Owner selects actions; re-measure after each |

<a id="ble-energy"></a>

**Energy check (stages E0 and 3).** Whole-bridge input current at 12 V read from the WPS305H display, with the same phone and serial replay. E0 measured about 79 mA on the hotspot and about 40 mA connected over Bluetooth (S256).

| Case | Measure |
| --- | --- |
| Stage 3 | Bluetooth mode with NAV and RADIO connected and the stage 2 serial load, about 5 min: min, max and typical value |
| Comparison | Against the E0 hotspot value; measure the hotspot again only if the setup changed |
| Result | mA and W, saving in mA, W and percent, Wh for a five-hour flight, on the power page |

---

<a id="v2-migration"></a>

## 4. 🔁 Version 2 migration (ESP32-C6)

> [!TIP]
> **Selected:** the Waveshare ESP32-C6-DEV-KIT-N8 replaces the original ESP32 ([Bluetooth board](../research/bluetooth-board.md#candidates)). It goes into the printed housing on a glued-in mounting adapter; clipping off the old ESP32 holders is the second choice. Version 1 stays restorable from [`esp32-original-final`](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/releases/tag/esp32-original-final).

Two tracks. The software track starts now on a bare C6 board over USB, with radio and aircraft equipment disconnected. The mechanical track starts now in Fusion with the Waveshare board model; the printed housing is the final unit for the aircraft. The gates V2 and V3 decide whether the C6 stays the board; on a failure the owner chooses the fallback ([S3 boards](../research/bluetooth-board.md#candidates) or a UART expander).

```mermaid
flowchart LR
    V1[✅ V1 Board package] --> V2[V2 Two identities] --> V3[V3 Third serial port]
    V3 --> V4[V4 Pin plan] --> V5[V5 Wi-Fi bridge on the C6] --> V6[V6 RAM baseline]
    V7[V7 Mounting adapter] --> V8[V8 Rebuild the bridge]
    V6 --> V8
    V8 --> V9[V9 Bluetooth stages M to 3] --> V10[V10 Adoption]
```

| # | Step | Needs | Done when |
| :-: | --- | --- | --- |
| 0 | ✅ **Version 1 back on the bridge.** The assembled bridge stays on the original ESP32 until V8 and runs bridge 0.5.31 (uploaded over the air). WP6 step 5 finishes on this bridge, independent of the migration | Assembled bridge, PC | Done: the status page shows 0.5.31 |
| V1 | ✅ **Board package.** Arduino-ESP32 3.3.13, stay on 3.x (S261). Supports the C6 (RISC-V compiler from the same package) | PC | Done: the ESP32 builds, and the C6 compiles with the FQBN in the [build environment](../../firmware/bridge/README.md#build) (S262) |
| V2 | **Gate: two identities on the C6** (stage S of [Bluetooth mode](#bluetooth-decision)). Adapt `firmware/ble_two_id_test` to two advertising sets running at the same time (it alternates one advertiser, as the original ESP32 needs), build for the C6, flash over USB. The two-set mode compiles for the C6 with the build flags in the sketch header (S262) | C6 dev board, Pixel 4a, stock OpenSoar | Not passed (S267, S269, S270): the second link to one phone stayed down for 25 min to over 2 h in three of five tries, so even an accepted delay is not met; RADIO pairing works with both Android prompts accepted. Owner decides: fix pairing and measure the delay, or a fallback |
| V3 | **Gate: third serial port.** The low-power UART sits on fixed GPIO4/5, which are strapping and JTAG pins (S260). The Zander ZS1 goes there: it only receives, so only GPIO4 (RX) is wired and GPIO5 stays unused; FLARM and the Becker loop keep the two full UARTs. Test sketch with all three UARTs at the installed baud rates: two navigation inputs at once ([Uno fixture](../../firmware/uno_bench/README.md) plus a raw feed) and the Becker loop both ways, with flash writes and Bluetooth activity running | C6 dev board, Uno fixture, USB–RS-232 adapter, PC | Byte counts exact on all three ports for 10 min; the Becker transmit line stays idle through power-up, reset and USB download (scope on DI); normal boot and USB recovery work with the Zander input connected; the Becker receive level at GPIO11 reaches 2.48 V (S263); result in sources.md |
| V4 | ✅ **Pin plan.** Map the three serial ports, the Becker transmit enable if any, and the supply voltage divider to C6 pins: the low-power UART pins from V3, otherwise off strapping, USB and flash pins (C6 datasheet). Divider on an ADC1 pin with a checked attenuation range; a changed divider circuit is a separate owner decision ([voltage sense](../hardware/power.md#voltage-sense)). Owner decides the plan; record it in [modules](../hardware/modules.md#esp32-pinout) and [signal wiring](../hardware/wiring.md#overview) | Board drawing, datasheet | Done: [C6 pin plan](../hardware/modules.md#c6-pinout) approved after a Codex review; divider unchanged (S263) |
| V5 | **Wi-Fi bridge on the C6.** Port the bridge firmware so one source builds for both boards: board option in `tools/build_bridge.py`, pins per board in `config.h`, the low-power UART, ADC and temperature sensor, a partition layout for 8 MB flash with two OTA slots, 160 MHz, a board suffix in the version. Keep a USB recovery image. Port items from the compile check (S262): `UART_NUM_2` becomes the low-power UART, `temprature_sens_read` becomes `temperatureRead()`. Flash over USB once, then OTA. Bluetooth stays off. The original ESP32 build keeps building | C6 dev board on a breadboard with the divider, Uno fixture, PC, phone | WP6 regression on the C6: loop and feed tests byte-exact, OTA in both Wi-Fi modes, settings survive restart and OTA, voltage at the [step 3d](#firmware-plan) meter points after calibration, new page screenshots. The ESP32 build still passes |
| V6 | **RAM baseline on the C6** (stage R, [RAM in Bluetooth mode](#ble-ram)) with a test image that runs Bluetooth with both links streaming and the Wi-Fi start window; input current at 80 and 160 MHz ([bench test](../research/bluetooth-board.md#bench-test)) | As V5, phone | Numeric limits per mode recorded for the C6; current values recorded. Last gate before the adapter is glued into the housing |
| V7 | **Mounting adapter.** CAD done: the [glued sled](../../cad/housing/c6-adapter/README.md) on three M2 screws, the old antenna-end frame cut to its pad and a USB-C pocket in the RS-232 clamp (S265); the fit print waits for the board. Glued-in adapter that holds the C6 board by its mounting holes (check them on the delivered board) and keeps the antenna end clear; USB-C is not needed with the clamp fitted. Replaces what the old ESP32 USB socket and shield carry today: the support of the removable USB clamp with both RS-232 boards. Clipping off old holders only with the owner's approval. Waveshare 3D model as a local board reference in the Fusion design; no licence stated, so the model file stays out of the repository (S264). Follow the [housing rules](../hardware/housing.md#rules) and the Fusion skill | Fusion, printer | Fit print checked on the printed base: board, clamp, hood clearance over the header wires. Owner accepts the adapter; [housing](../hardware/housing.md) updated |
| V8 | **Rebuild the bridge on the C6.** Owner decides: rebuild the assembled bridge or build a second unit. Rewire to the V4 pin plan, then the [bench checks](../hardware/wiring.md#bring-up) for the changed parts | Adapter, wired modules, bench supply | Bench checks passed on the C6 bridge; WP6 regression repeated in the housing; heat check logged |
| V9 | **Bluetooth stages M, 1b, 2 and 3** of [Bluetooth mode](#bluetooth-decision) on the C6 bridge | C6 bridge, phone, bench PC | Exit checks of those stages |
| V10 | **Adoption** (stage 4). Owner adopts the C6 as version 2. Update user manual, build guide, modules, wiring, power and housing; README; release with image and [toolchain record](../../firmware/bridge/README.md#build). Owner decides whether the original ESP32 build is kept | — | Release published; docs show version 2 |

Owner decisions on the way, each asked separately with a recommendation: rebuild or second unit (V8), fallback if a gate fails, original ESP32 build after adoption (V10).

<a id="persistent-telemetry"></a>

### 4.1 Persistent telemetry and diagnostics (WP11)

Build on the C6 Wi-Fi bring-up and RAM baselines (V5–V6). Run final BLE acceptance when NAV and RADIO are available under V9.

| Step | Work | Done when |
| --- | --- | --- |
| 1. Capture and retain | Save one minute summary of 12 V input min/mean/max and time below threshold, chip temperature, Wi-Fi and BLE NAV/RADIO link quality, per-port forwarding and UART errors, and heap headroom. Keep critical events as timestamped records. Use bounded rotating LittleFS storage within the C6 layout, keeping both OTA slots. | Known bench inputs produce matching records. Power cuts during append and rotation preserve previously committed records in the retained range. OTA preserves the logs. |
| 2. Observe FLARM and set log time | Passively read the wired Classic FLARM stream. Use valid `$GPRMC` UTC as the sole wall-clock source. Record level 2–3 `$PFLAU` alarms, persistent FLARM status faults and severity 2–3 `$PFLAE` faults. Keep elapsed time from power-on and show inferred flight intervals when FLARM supplies reliable ground/airborne status. | Confirm sentence availability on the installed Classic FLARM configuration and replay valid, malformed and missing frames. Forwarded bytes stay identical. When no valid UTC arrives, show elapsed time. Mark earlier times inferred from a later fix as estimates. |
| 3. Read and visualize | Add a local diagnostics timeline with FLARM event markers, a structured report and CSV export, and a standalone offline viewer. In BLE mode, retrieve the retained history during the existing 120 s Wi-Fi startup window. | On the supported Android phone, export and open the data offline. A slow or interrupted export leaves the BLE startup deadline intact. |
| 4. Check forwarding under load | Extend the V3 and V9 fixtures with minute commits, forced rotation and downloads where Wi-Fi is active. Exercise all three serial paths and the applicable Wi-Fi or BLE links. | Forwarding is byte-exact, with no unexplained overruns or routing errors. Record RAM headroom and compare reconnect timing to the baseline. |

---

<a id="test-coverage"></a>

## 5. ✅ Test coverage for the software phase

| Layer | Tests |
| --- | --- |
| Driver and protocol | Independent framing, CRC and channel vectors; zero and A5 bytes; short or invalid frames; unknown or stale state; local tuning; two instances; reconnect; documented replies |
| Bridge | Exact bytes and order; split and merged reads; bursts; slow clients; partial writes; disconnects; single writer; boot and debug output kept away from devices; navigation in parallel |

Radio acceptance and reply bytes are checked on the real radio, not inferred from a successful write.

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
