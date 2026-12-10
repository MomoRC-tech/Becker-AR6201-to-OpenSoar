<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🗺️ Roadmap

The single work queue: which work package comes next and what finishes it.

> [!NOTE]
> **Status:** WP3 bench hardware is complete (S175). WP6 bridge firmware is complete: step 5 bench acceptance and step 6, the [RAM trim](firmware-plan.md#ram-trim) in 0.5.33, accepted by the owner, 2026-12-07. **Current focus:** WP12 firmware cleanup, all [review candidates](work-packages.md#engineering-skills) done (2 in firmware 0.5.34, 1 in 0.5.35, 4 in 0.5.36, 3 in 0.5.37–0.5.39) and the closing 30-minute run with network-mode dialling passed on 0.5.39 (S301); still open in WP12: verify the plugin in Codex. Next: WP11 telemetry. The bridge firmware is completed before the aircraft: WP12, then WP11 telemetry, then the WP4 bench check, then WP14, the [aircraft ground test](aircraft-ground-test.md) (bench dry run done, S289) on the final firmware (owner, 2026-12-08). Exception: a shortened [first session](aircraft-ground-test.md#first-session) in the trailer on 0.5.47, with level-1 FLARM logging, on 2026-12-11 (owner, 2026-12-09). The 0.5.29 hotspot phone reconnect, Becker loop and one-hour forwarding checks passed (S233–S236); on 0.5.30 stalled clients are closed (S254) and the bench PC recovers in network mode (S255). The original ESP32 design is frozen in the release [`esp32-original-final`](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/releases/tag/esp32-original-final). Bluetooth mode and the ESP32-C6 board are [parked](bluetooth-parked.md).

<a href="#overview"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-1-dark.svg"><img src="../images/nav/menu-project-roadmap-1.svg" alt="1 · Overview" height="30"></picture></a> <a href="#work-packages"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-2-dark.svg"><img src="../images/nav/menu-project-roadmap-2.svg" alt="2 · Work packages" height="30"></picture></a> <a href="#milestones"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-roadmap-3-dark.svg"><img src="../images/nav/menu-project-roadmap-3.svg" alt="3 · Milestones" height="30"></picture></a> <!-- page-menu -->

Related: 📋 [Planned work packages](work-packages.md) · 💻 [Firmware plan](firmware-plan.md) · ✅ [Test strategy](testing.md) · ❓ [Open items](open-items.md) · 🎯 [Requirements](../design/requirements.md)

---

<a id="overview"></a>

## 1. 🧭 Overview

Done, now, open and later, top to bottom: each milestone with the work packages that reach it. Details: [work packages](#work-packages), [milestones](#milestones).

| | Milestone | Work packages |
| :-: | --- | --- |
| ✅ | M3 OTA updates | OTA loader |
| ✅ | M4 Software verified | WP6 Bridge firmware ✅ · WP0 Documentation ✅ |
| ▶️ | **Firmware complete (before M5)** | WP12 Cleanup 🟡 · WP11 Telemetry ⬜ · WP4 bench check 🟡 |
| ⬜ | M5 Aircraft ground test | WP14 Ground test 🟡 · WP8 Airworthiness 🟡 |
| 🟡 | M2 Hardware and driver | WP3 Hardware ✅ · WP4 OpenSoar driver 🟡 · WP5 Host tests 🟡 |
| ⬜ | M1 Installation known | WP1 Installed equipment 🟡 · WP2 Interfaces ⏸️ · WP9 Device presets 🟡 |

Bluetooth mode and the ESP32-C6 board (WP10, WP13) are [parked](bluetooth-parked.md).

---

<a id="work-packages"></a>

## 2. 📦 Work packages

| Package | Status | Next step | Done when |
| --- | --- | --- | --- |
| WP6 Bridge firmware | ✅ Done: all [plan steps](firmware-plan.md) accepted. Follow-ups in [software and acceptance](open-items.md#software-and-acceptance) | — | Automatic recovery and simultaneous wired forwarding are verified in the required modes |
| WP11 Persistent telemetry and diagnostics | 🟡 Data set and FLARM traffic debrief selected ([ADR-13](../design/architecture.md#adr-13)); increments 1–3, the record stream, minutes, radio channels, FLARM values and CSV, passed a synthetic FLARM feed, forwarding, power cuts and segment rotation on the bench bridge (S309–S312); increment 4, the viewer page `/flightlog`, is in 0.5.44 on the bench bridge (S313); the one-hour wired run with CSV downloads passed on 0.5.44 (S314); the phone check found the saved page dead (S315), fixed in 0.5.45 and checked offline on the Pixel 4a (S316); increment 5, level-1 FLARM warnings, ships in 0.5.46 and passed its synthetic checks on the bench bridge (S318); the one-hour wired run is postponed by the owner (2026-12-09) and still open before WP11 closes | Confirm Classic FLARM output; run the postponed one-hour wired run on 0.5.46 or later ([work package](work-packages.md#persistent-telemetry)) | Retained data is readable on the bridge and offline, and logging and export pass the forwarding and power-cut checks |
| WP14 Aircraft ground test | 🟡 [Session tools](aircraft-ground-test.md#tools) dry-run on the bench (S289); [first session](aircraft-ground-test.md#first-session) set for 2026-12-11 on 0.5.47, ahead of the rest of WP11 and the WP4 bench check (owner, 2026-12-09) | Bench preparation for the first session; afterwards the remaining cards on the final firmware | All cards run in the aircraft, the report and redacted findings are recorded and the answered open items are updated |
| WP12 Matt Pocock engineering skills | 🟡 Firmware review done; ESP8266 and classic Bluetooth code removed (candidate 5); feature build switches removed (candidate 6); per-app NMEA queue module in 0.5.34 (candidate 2); app session module in 0.5.35 (candidate 1); planned-restart handshake module in 0.5.36 (candidate 4); `.h/.cpp` modules in 0.5.37–0.5.39 (candidate 3); closing 30-minute run and network-mode dialling passed on 0.5.39 (S301) | Verify the plugin in Codex | Both agents load the skills and follow Becker’s project rules. The review identifies any changes worth proposing in a roadmap package |
| WP10, WP13 Bluetooth mode and ESP32-C6 board | ⏸️ Parked by the owner, 2026-12-07 | Resume from the [parking record](bluetooth-parked.md) | — |
| WP1 Installed equipment | 🟡 Photos and equipment report reviewed ([review](../research/reviews/2026-11-09-installation-claims.md)) | Get the [installed-equipment facts](open-items.md#installed-equipment) from Tom | Inventory, connector map and navigation baseline complete |
| WP0 Documentation | ✅ Done — [user manual](../manual/user-manual.md), [build guide](../hardware/build-guide.md) and [documentation index](../README.md) with generated navigation graphics (`tools/nav_graphics.py`) | — | — |
| WP3 Hardware | ✅ Done — replacement roof-grille hood CAD and slice checked (S205), [physical comparison pending](open-items.md#housing). Original [housing](../hardware/housing.md) accepted for the bench prototype (S93, S156); bench bridge built and all [bench checks](../hardware/wiring.md#bring-up) 1–13 passed or closed by the owner (S141–S161, S175) | — | Wiring design complete, bench bridge built and all bench checks passed |
| WP2 Interfaces and protocol | ⏸️ Tandem operation documented (S163). [Standby tuning](../design/requirements.md#requirements) deferred pending protocol evidence | See [protocol evidence](open-items.md#software-and-acceptance) | Matching settings, framing and reply rules confirmed |
| WP4 OpenSoar integration | 🟡 [Built-in Becker AR62xx driver](../research/becker-driver.md#consequences) selected; driver follow-ups in [#5](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/5) | Check the stock Android app over TCP with navigation connected, on the bench before WP14, using a build with the binary-write fix (S295). Independent of it: await the maintainer on the write-error recovery fix, [OpenSoar PR 64](https://github.com/OpenSoaring/OpenSoar/pull/64) ([#5](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/5) section B) | Radio behaviour checked on the Becker front panel, local controls and navigation work |
| WP5 Host tests | Stock driver send behaviour characterised with synthetic frames (S12) | Compare against captures from the installed app during WP4 | Frame length and bytes checked against independent protocol evidence |
| WP8 Aircraft integration and airworthiness assessment | 🟡 Draft requirements recorded | Apply the [assessment matrix](../design/requirements.md#aircraft-assessment-matrix) during development while preparing the aircraft brief for the inspector. [Assessment plan](work-packages.md#aircraft-assessment) | Verification evidence is accepted and the applicable aircraft records and release to service are complete |
| WP9 Device profiles | 🟡 [Profiles](work-packages.md#device-profiles) and optional [navigation detection](work-packages.md#navigation-detection) in firmware 0.5.7 (S115, S154) | Replace the candidate preset values once the [installed settings](open-items.md#installed-equipment) are known; check them on the wired bridge | Presets and manual settings work on compatible ports, survive restart and OTA, and preserve existing configurations |

### 2.1 Work loop

For each step: read the current state → choose one small change → do it → check it → update the page that owns it → commit and push, then start again.

---

<a id="milestones"></a>

## 3. 🏁 Milestones

| Milestone | Reached when | Status |
| --- | --- | --- |
| M1 | Installed equipment and interfaces are understood | ⬜ Open |
| M2 | Hardware design and driver plan are selected | 🟡 Housing and wiring validated on the bench (WP3). Fuse and F1 holder are [open](open-items.md#bench-hardware) |
| M3 | Bench ESP32 updatable over Wi-Fi: OTA loader flashed over USB, joins the configured network or opens its hotspot, and accepts an OTA upload in both modes ([ADR-05](../design/architecture.md#adr-05), [bring-up](../hardware/wiring.md#bring-up) step 3) | ✅ Done (S97–S99); hotspot OTA accepted on the fallback test and a phone join, without an upload over the hotspot |
| M4 | Software verified | ✅ Wi-Fi bridge accepted in WP6 step 5 by the owner, 2026-12-07. Later checks: [software and acceptance](open-items.md#software-and-acceptance) |
| M5 | Aircraft ground test passed: all [ground-test](aircraft-ground-test.md) cards run in the aircraft and the report is recorded; WP8 assessment evidence collected alongside | ⬜ After the firmware is complete (WP12, WP11, WP4 bench check); preparation open, [WP14](#work-packages) |

---

<a href="work-packages.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/foot-next-docs-project-work-packages-dark.svg"><img src="../images/nav/foot-next-docs-project-work-packages.svg" alt="Next: Planned work packages" width="49%"></picture></a> <!-- page-footer -->

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
