<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🗺️ Roadmap

The single work queue: which work package comes next and what finishes it.

> [!NOTE]
> **Status:** WP3 bench hardware is complete (S175). WP6 bridge firmware is complete: step 5 bench acceptance and step 6, the [RAM trim](#ram-trim) in 0.5.33, accepted by the owner, 2026-12-07. **Current focus:** WP14, the [aircraft ground test](aircraft-ground-test.md): bench dry run done (S289), preparation open. The 0.5.29 hotspot phone reconnect, Becker loop and one-hour forwarding checks passed (S233–S236); on 0.5.30 stalled clients are closed (S254) and the bench PC recovers in network mode (S255). The original ESP32 design is frozen in the release [`esp32-original-final`](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/releases/tag/esp32-original-final). Bluetooth mode and the ESP32-C6 board are [parked](bluetooth-parked.md).

<a href="#work-packages"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-1-dark.svg"><img src="../images/nav/menu-project-roadmap-1.svg" alt="1 · Work packages" height="30"></picture></a> <a href="#firmware-plan"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-2-dark.svg"><img src="../images/nav/menu-project-roadmap-2.svg" alt="2 · Bridge firmware plan" height="30"></picture></a> <a href="#milestones"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-3-dark.svg"><img src="../images/nav/menu-project-roadmap-3.svg" alt="3 · Milestones" height="30"></picture></a> <a href="#persistent-telemetry"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-4-dark.svg"><img src="../images/nav/menu-project-roadmap-4.svg" alt="4 · Persistent telemetry and diagnostics (WP11)" height="30"></picture></a> <a href="#test-coverage"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-5-dark.svg"><img src="../images/nav/menu-project-roadmap-5.svg" alt="5 · Test coverage for the software phase" height="30"></picture></a> <!-- page-menu -->

Related: ❓ [Open items](open-items.md) · 🎯 [Requirements](../design/requirements.md)

---

<a id="work-packages"></a>

## 1. 📦 Work packages

| Package | Status | Next step | Done when |
| --- | --- | --- | --- |
| WP6 Bridge firmware | ✅ Done: all [plan steps](#firmware-plan) accepted. Follow-ups in [software and acceptance](open-items.md#software-and-acceptance) | — | Automatic recovery and simultaneous wired forwarding are verified in the required modes |
| WP11 Persistent telemetry and diagnostics | ⬜ Planned | After WP6 step 5 and the RAM trim, confirm Classic FLARM output. [Work package](#persistent-telemetry) | Retained data is readable on the bridge and offline, and logging and export pass the forwarding and power-cut checks |
| WP14 Aircraft ground test | 🟡 [Session tools](aircraft-ground-test.md#tools) dry-run on the bench (S289) | Finish the [preparation](aircraft-ground-test.md#preparation): phone-rejoin item, aircraft firmware, fuse | All cards run in the aircraft, the report and redacted findings are recorded and the answered open items are updated |
| WP12 Matt Pocock engineering skills | ⬜ Planned | Verify the plugin in Codex and Claude Code, then run a read-only firmware review. [Work package](#engineering-skills) | Both agents load the skills and follow Becker’s project rules. The review identifies any changes worth proposing in a roadmap package |
| WP10, WP13 Bluetooth mode and ESP32-C6 board | ⏸️ Parked by the owner, 2026-12-07 | Resume from the [parking record](bluetooth-parked.md) | — |
| WP1 Installed equipment | 🟡 Photos and equipment report reviewed ([review](../research/reviews/2026-11-09-installation-claims.md)) | Get the [installed-equipment facts](open-items.md#installed-equipment) from Tom | Inventory, connector map and navigation baseline complete |
| WP0 Documentation | ✅ Done — [user manual](../manual/user-manual.md), [build guide](../hardware/build-guide.md) and [documentation index](../README.md) with generated navigation graphics (`tools/nav_graphics.py`) | — | — |
| WP3 Hardware | ✅ Done — replacement roof-grille hood CAD and slice checked (S205), [physical comparison pending](open-items.md#housing). Original [housing](../hardware/housing.md) accepted for the bench prototype (S93, S156); bench bridge built and all [bench checks](../hardware/wiring.md#bring-up) 1–13 passed or closed by the owner (S141–S161, S175) | — | Wiring design complete, bench bridge built and all bench checks passed |
| WP2 Interfaces and protocol | ⏸️ Tandem operation documented (S163). [Standby tuning](../design/requirements.md#requirements) deferred pending protocol evidence | See [protocol evidence](open-items.md#software-and-acceptance) | Matching settings, framing and reply rules confirmed |
| WP4 OpenSoar integration | 🟡 [Built-in Becker AR62xx driver](../research/becker-driver.md#consequences) selected | Check the stock Android app over TCP with navigation connected | Radio behaviour checked on the Becker front panel, local controls and navigation work |
| WP5 Host tests | Stock driver send behaviour characterised with synthetic frames (S12) | Compare against captures from the installed app during WP4 | Frame length and bytes checked against independent protocol evidence |
| WP8 Aircraft integration and airworthiness assessment | 🟡 Draft requirements recorded | Apply the [assessment matrix](../design/requirements.md#aircraft-assessment-matrix) during development while preparing the aircraft brief for the inspector. [Assessment plan](#aircraft-assessment) | Verification evidence is accepted and the applicable aircraft records and release to service are complete |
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
3. Consider broader refactors after WP6 step 5, and verify byte-exact forwarding. Use `tdd` for one agreed firmware behavior at a time in WP11.

<a id="aircraft-assessment"></a>

### 1.5 Aircraft integration and airworthiness assessment (WP8)

**Proposed first assessment scope:** one identified aircraft, Wi-Fi/TCP to stock OpenSoar, read-only Zander and FLARM data, and the Becker interface physically disconnected. Preserve the installed FLARM warning path and radio controls through bridge faults and power loss. Agree the scope with the aircraft owner and inspector. Assess Becker standby tuning separately using the [matching-radio evidence and acceptance checks](open-items.md#software-and-acceptance).

Run steps 1 and 2 in parallel. Use the draft matrix to review design changes and collect development evidence now. Agree applicability, formal pass limits and witness points before freezing the assessment build or starting formal acceptance tests.

For the next WP6 phone checks, capture first fresh instrument data and the OpenSoar indication during loss of the feed alongside the existing hotspot acceptance evidence (AR-09 and AR-10).

| Step | Work and owner | Done when |
| :-: | --- | --- |
| 1 | **Inspector scoping.** The project owner prepares a two-page brief and before/after wiring diagram with the aircraft owner. Use the [installed-equipment record](existing-installation.md#equipment) and resolve the [aircraft details](open-items.md#installed-equipment). Identify the exact aircraft, manuals, existing modifications, equipment revisions, mounting location and interfaces. | The inspector records the applicable approval route, scope, parts and manufacturer evidence, who can approve the design and release the installation, acceptable test methods and witnesses, and whether a check flight is needed. Engage a design organisation if the agreed route requires one. |
| 2 | **Requirements and test plan.** The project team maintains the [draft assessment matrix](../design/requirements.md#aircraft-assessment-matrix) alongside development. Review affected rows when changing firmware, power, wiring, enclosure or configuration. Start test cards and bench evidence collection from those rows. | Every applicable requirement has an ID, source and revision, applicability decision, pass criterion, verification method, owner and evidence reference. The inspector agrees the criteria and witness points before formal testing. Required manufacturer statements and parts evidence are tracked. |
| 3 | **Freeze and verify the bench candidate.** Record the unit ID, parts, wiring, fuse, enclosure, antenna, firmware binary hash, settings, phone and app versions. Run the approved bench test cards with the [Uno fixture](https://github.com/MomoRC-tech/test-equipment--arduino-uno-esp32/blob/main/docs/manual.md), acceptance tools and matching instruments as required. | Results identify the build, setup, limits and raw evidence. Close or disposition the [remaining bench findings](open-items.md#software-and-acceptance), including the S235/S255 memory findings for the intended mode. Review any candidate change and rerun affected checks. |
| 4 | **Aircraft acceptance.** The authorised installer records the aircraft baseline, embodies the agreed configuration, inspects it as built and runs the agreed ground tests with the required witnesses. Arrange any required check flight under the agreed route after ground acceptance, with a briefing and abort criteria. | Signed results cover installation, isolation, normal functions and non-interference. Deviations are closed or accepted with documented limitations. |
| 5 | **Assessment and handover.** Submit a report referencing the completed matrix, as-built drawings and photos, build record, fault analysis, test sheets and evidence index. Include pilot procedures, limitations, continuing-airworthiness instructions and retest triggers. | The inspector or other authorised party completes the applicable assessment and release. File the aircraft records, including Form 123 and the logbook entry if applicable. Keep aircraft identifiers and private evidence in the controlled aircraft records and use sanitised references in this public repository. |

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
| Bluetooth | Classic Bluetooth stays disabled. The build refuses the radio port as its target. Bluetooth mode is [parked](bluetooth-parked.md) |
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
| 5 | ✅ **Bench acceptance.** Accepted by the owner, 2026-12-07. On 0.5.29, hotspot phone reconnect and Becker DE-9 handover passed, as did one hour of forwarding with both navigation inputs, the Becker loop and supply telemetry at 160 MHz (S233–S235). 0.5.30 turns mDNS back on (S252). On 0.5.30 the 60 s stall rule closed a stalled Linux client while the normal readers stayed byte-exact; Windows and silent clients are closed earlier by TCP (S236, S254). In network mode the bench PC got fresh data back by itself after a web restart and after the app was closed (S255). On 0.5.32 the phone had web access over mobile data while OpenSoar received fresh GPS on the hotspot (S285). | Finished bridge, bench PC, two serial sources | The PC recovers automatically in network mode. Normal readers get every expected byte under load and the bridge stays up. [Acceptance checklist](open-items.md#software-and-acceptance) |
| 6 | ✅ **RAM trim.** Smaller bridge buffers, longer history in the browser, [details](#ram-trim). Accepted by the owner, 2026-12-07, on 0.5.33; the slow radio echoes, also on 0.5.32, came from the test phone's [Bluetooth retries](../manual/user-manual.md#troubleshooting) (S286–S288) | Bench bridge, bench PC, phone | About 13 kB more free heap at idle; the 30-minute acceptance run, monitor and log tests pass; browser history survives a reload; new page screenshots |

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

### 2.6 RAM trim (step 6)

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

<a id="milestones"></a>

## 3. 🏁 Milestones

| Milestone | Reached when | Status |
| --- | --- | --- |
| M1 | Installed equipment and interfaces are understood | ⬜ Open |
| M2 | Hardware design and driver plan are selected | 🟡 Housing and wiring validated on the bench (WP3). Fuse and F1 holder are [open](open-items.md#bench-hardware) |
| M3 | Bench ESP32 updatable over Wi-Fi: OTA loader flashed over USB, joins the configured network or opens its hotspot, and accepts an OTA upload in both modes ([ADR-05](../design/architecture.md#adr-05), [bring-up](../hardware/wiring.md#bring-up) step 3) | ✅ Done (S97–S99); hotspot OTA accepted on the fallback test and a phone join, without an upload over the hotspot |
| M4 | Software verified | ✅ Wi-Fi bridge accepted in WP6 step 5 by the owner, 2026-12-07. Later checks: [software and acceptance](open-items.md#software-and-acceptance) |

---

<a id="persistent-telemetry"></a>

## 4. 📈 Persistent telemetry and diagnostics (WP11)

For the Wi-Fi bridge on the original ESP32. Start after WP6 step 5 and the [RAM trim](#ram-trim).

| Step | Work | Done when |
| --- | --- | --- |
| 1. Capture and retain | Save one minute summary of 12 V input min/mean/max and time below threshold, chip temperature, Wi-Fi link quality, per-port forwarding and UART errors, and heap headroom. Keep critical events as timestamped records. Use bounded rotating storage in the existing LittleFS partition of the Minimal SPIFFS layout ([ADR-05](../design/architecture.md#adr-05)). | Known bench inputs produce matching records. Power cuts during append and rotation preserve previously committed records in the retained range. OTA preserves the logs. |
| 2. Observe FLARM and set log time | Passively read the wired Classic FLARM stream. Use valid `$GPRMC` UTC as the sole wall-clock source. Record level 2–3 `$PFLAU` alarms, persistent FLARM status faults and severity 2–3 `$PFLAE` faults. Keep elapsed time from power-on and show inferred flight intervals when FLARM supplies reliable ground/airborne status. | Confirm sentence availability on the installed Classic FLARM configuration and replay valid, malformed and missing frames. Forwarded bytes stay identical. When no valid UTC arrives, show elapsed time. Mark earlier times inferred from a later fix as estimates. |
| 3. Read and visualize | Add a local diagnostics timeline with FLARM event markers, a structured report and CSV export, and a standalone offline viewer on the bridge's web pages. | On the supported Android phone, export and open the data offline. A slow or interrupted export does not disturb forwarding. |
| 4. Check forwarding under load | Extend the [one-hour wired acceptance run](../../firmware/bridge/README.md#slow-app-check) with minute commits, forced rotation and downloads. Exercise all three serial paths over Wi-Fi. | Forwarding is byte-exact, with no unexplained overruns or routing errors. Record RAM headroom and compare reconnect timing to the baseline. |

---

<a id="test-coverage"></a>

## 5. ✅ Test coverage for the software phase

| Layer | Tests |
| --- | --- |
| Driver and protocol | Independent framing, CRC and channel vectors; zero and A5 bytes; short or invalid frames; unknown or stale state; local tuning; two instances; reconnect; documented replies |
| Bridge | Exact bytes and order; split and merged reads; bursts; slow clients; partial writes; disconnects; single writer; boot and debug output kept away from devices; navigation in parallel |

Radio acceptance and reply bytes are checked on the real radio, not inferred from a successful write.

### 5.1 Checks to repeat after a change

Not every change needs every test: repeat the rows of each area the change touches.

- **GitHub, every push:** the [CI workflow](../../.github/workflows/ci.yml) runs the Python tool tests, the host settings test and the docs check (`check_docs.py`: relative links and anchors).
- **GitHub, firmware changes:** it also builds the normal and bench-open images with the recorded toolchain.
- **Bench:** the rows below, on the assembled bench bridge (commands in the [firmware README](../../firmware/bridge/README.md)). Wi-Fi, phones, power cuts and serial timing need the hardware; the ESP32 emulators have no Wi-Fi.
- **Moving checks to GitHub:** firmware logic that runs without the ESP32 gets a host test like [`settings_test.cpp`](../../tools/host_settings/settings_test.cpp), then CI runs it on every push.
- **One rule at a time:** when a change touches an area anyway, move that area's decision rule out of the ESP32 calls into a small function with its inputs as arguments (time, station list, socket result) and add a host test for it. No refactor for its own sake. Candidates, most changed first: dial schedule, app buffer and stall close, radio ownership, supply sentence, log ring.

| Change | Repeat |
| --- | --- |
| Any firmware change | CI green; [loop check](../../firmware/bridge/README.md#loop-check) `bridge_loop_test.py --radio-loop`; new row in the [resource table](../../firmware/bridge/README.md#build) |
| Status, settings, monitor or log page | `monitor_test.py`, `log_test.py`; new screenshots with `status_screenshot.py` |
| Forwarding, buffers, RAM, CPU clock | 30 min [`bridge_acceptance_test.py`](../../firmware/bridge/README.md#slow-app-check) with both feeds, radio loop and voltage port |
| Wi-Fi, hotspot, dial, startup order | Phone reconnect: [card T9](aircraft-ground-test.md#test-cards) with `--cut-wait 180`, read with `power_cut_timing.py`; random power cuts with `power_cut_stress.py` |
| Settings, lifetime record, saved log, any flash write | `records_test.py`; `settings_test.py` on a spare bridge (it ends with a factory reset); `power_cut_stress.py` |
| Voltage or chip temperature | `supply_test.py`; the chip temperature on the status page |
| Radio port | `radio_robustness_test.py`; the real-radio checks of [open items](open-items.md#software-and-acceptance) |
| Toolchain or core upgrade | All rows above |
| Python tools only | CI green |
| Documentation only | Links, anchors and `git diff --check`; no build or device test |

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
