<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 📋 Planned work packages

What each planned or ongoing work package covers; the [roadmap](roadmap.md#work-packages) holds their status and order.

> [!NOTE]
> **Status:** plans only; the current status of each package is in the [roadmap](roadmap.md#work-packages).

<a href="#aircraft-assessment"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-work-packages-1-dark.svg"><img src="../images/nav/menu-project-work-packages-1.svg" alt="1 · Aircraft integration and airworthiness assessment (WP8)" height="30"></picture></a> <a href="#device-profiles"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-work-packages-2-dark.svg"><img src="../images/nav/menu-project-work-packages-2.svg" alt="2 · Device profiles and navigation detection (WP9)" height="30"></picture></a> <a href="#persistent-telemetry"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-work-packages-3-dark.svg"><img src="../images/nav/menu-project-work-packages-3.svg" alt="3 · Persistent telemetry and diagnostics (WP11)" height="30"></picture></a> <a href="#engineering-skills"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-work-packages-4-dark.svg"><img src="../images/nav/menu-project-work-packages-4.svg" alt="4 · Engineering skills pilot (WP12)" height="30"></picture></a> <!-- page-menu -->

---

<a id="aircraft-assessment"></a>

## 1. ✈️ Aircraft integration and airworthiness assessment (WP8)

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

<a id="device-profiles"></a>

## 2. 🎛️ Device profiles and navigation detection (WP9)

### 2.1 Device profiles

- Choose an instrument preset per port on the [settings page](firmware-plan.md#settings-page) to fill in its baud rate and serial frame. Use **Custom** for manual values. Keep the TCP port editable independently so the OpenSoar connection can stay the same.
- First presets: Zander ZS1, Classic FLARM and Becker AR6201, with the candidate values from `config.h` until the installed settings are verified. The page shows each port's wiring and offers presets only where wiring and direction fit ([firmware](../../firmware/bridge/README.md#settings-page)). Candidate additions are LXNAV S80/S100, PowerFLARM Fusion, TQ KRT2 and f.u.n.k.e. ATR833, subject to model and interface checks.
- Keep device protocol handling in OpenSoar and retain [one writer on the dedicated radio port](../design/architecture.md#adr-01).

<a id="navigation-detection"></a>

### 2.2 Navigation baud and protocol detection

Firmware 0.5.7 adds **Detect** to the two RS-232 inputs on the [settings page](../../firmware/bridge/README.md#settings-page). The radio uses its existing preset or manual settings.

| Check | Coverage |
| --- | --- |
| Recognition | Three matching sentences at one setting. Zander, FLARM, both protocols, generic NMEA, undecodable activity or silence (S22–S24, S154). |
| Settings | The scan restores the original UART before review. The user can copy the suggestion into the form, adjust it or discard it. TCP ports and other edits stay independent. |
| Bench acceptance | [Wired scan checks](../../tools/nav_scan_test.py) and remaining instrument checks in S154 and [installed equipment](open-items.md#installed-equipment). |

---

<a id="persistent-telemetry"></a>

## 3. 📈 Persistent telemetry and diagnostics (WP11)

For the Wi-Fi bridge on the original ESP32. Start after WP6 step 5 and the [RAM trim](firmware-plan.md#ram-trim). What the log keeps, including GPS points, radio frequency changes and the FLARM traffic debrief: [ADR-13](../design/architecture.md#adr-13).

| Step | Work | Done when |
| --- | --- | --- |
| 1. Capture and retain | Save one minute summary of 12 V input min/mean/max and time below threshold, chip temperature, Wi-Fi link quality, per-port forwarding and UART errors, and heap headroom. Keep critical events as timestamped records. Use bounded rotating storage in the LittleFS partition ([ADR-05](../design/architecture.md#adr-05), [ADR-13](../design/architecture.md#adr-13)). | Known bench inputs produce matching records. Power cuts during append and rotation preserve previously committed records in the retained range. OTA preserves the logs. |
| 2. Observe FLARM and set log time | Passively read the wired Classic FLARM stream. Use valid `$GPRMC` UTC as the sole wall-clock source. Record level 1–3 `$PFLAU` alarms (aircraft and obstacle alarms when they begin or rise, traffic advisories at most once per 10 s, an Alert Zone visit as one event), persistent FLARM status faults and severity 2–3 `$PFLAE` faults. Keep elapsed time from power-on and show inferred flight intervals when FLARM supplies reliable ground/airborne status. | Confirm sentence availability on the installed Classic FLARM configuration and replay valid, malformed and missing frames. Forwarded bytes stay identical. When no valid UTC arrives, show elapsed time. Mark earlier times inferred from a later fix as estimates. |
| 3. Read and visualize | Add a local diagnostics timeline with FLARM event markers, a structured report and CSV export, and a standalone offline viewer on the bridge's web pages (viewer page `/flightlog` in 0.5.44, [ADR-13](../design/architecture.md#adr-13)). | On the supported Android phone, export and open the data offline. A slow or interrupted export does not disturb forwarding. The viewer's **FLARM warnings** headline counts levels 2–3; level 1 shows separately as early warnings, advisories and Alert Zone visits, in amber. |
| 4. Check forwarding under load | Extend the [one-hour wired acceptance run](../../firmware/bridge/README.md#slow-app-check) with minute commits, forced rotation and downloads. Exercise all three serial paths over Wi-Fi. | Forwarding is byte-exact, with no unexplained overruns or routing errors. Record RAM headroom and compare reconnect timing to the baseline. |

---

<a id="engineering-skills"></a>

## 4. 🧪 Engineering skills pilot (WP12)

1. [Matt Pocock plugin](https://github.com/mattpocock/skills#installation-30-second-setup) v1.3.2 installed in Codex and Claude Code as of 2026-12-07.
2. ✅ `improve-codebase-architecture` review of `firmware/bridge/`, 2026-12-07. Candidates, each a separate package needing the owner's approval:

   | # | Candidate | Regression check | State |
   | :-: | --- | --- | --- |
   | 1 | One app session module for the dialler, the socket budget, the supply-voltage port and the last phone; it can take over the supply port's stall timer (`supply.h`) | Host test of the dial schedule; acceptance run | ✅ Done in 0.5.35 ([ADR-10](../design/architecture.md#adr-10), S296; [issue #7](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/7)) |
   | 2 | NMEA queue per app without sockets, host-tested like `tools/host_settings` | Host test of line resync; acceptance run | ✅ Done in 0.5.34 ([ADR-09](../design/architecture.md#adr-09), S294) |
   | 3 | `.h/.cpp` modules instead of include-order rules, alongside 1, 2 and 4 | Build of both variants | ✅ Done in 0.5.37–0.5.39 ([ADR-12](../design/architecture.md#adr-12), S298–S300; [issue #9](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/9)) |
   | 4 | One module for the planned-restart handshake between the tasks | Settings-restart and OTA checks | ✅ Done in 0.5.36 ([ADR-11](../design/architecture.md#adr-11), S297; [issue #8](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/8)) |
   | 5 | Remove the code of builds that cannot be compiled (ESP8266, classic Bluetooth) | Preprocessed sketch unchanged in both variants | ✅ Done, owner approved 2026-12-07 |
   | 6 | Make the always-on project switches (`STATUS_PAGE`, `WEB_LOG`, `SUPPLY_SENSE` …) permanent | Preprocessed sketch unchanged | ✅ Done, owner approved 2026-12-08; `DEBUG` and `BATTERY_SAVER` removed too |

3. Consider broader refactors after WP6 step 5, and verify byte-exact forwarding. Use `tdd` for one agreed firmware behavior at a time in WP11.

---

<a href="roadmap.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/foot-prev-docs-project-roadmap-dark.svg"><img src="../images/nav/foot-prev-docs-project-roadmap.svg" alt="Previous: Roadmap" width="49%"></picture></a> <a href="firmware-plan.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/foot-next-docs-project-firmware-plan-dark.svg"><img src="../images/nav/foot-next-docs-project-firmware-plan.svg" alt="Next: Bridge firmware plan" width="49%"></picture></a> <!-- page-footer -->

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
