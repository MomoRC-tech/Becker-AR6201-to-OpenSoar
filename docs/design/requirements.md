<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🎯 Requirements

What the bridge must do, what the plan assumes, and what could go wrong.

> [!NOTE]
> **Status:** Bench evidence covers hardware bring-up and portions of software acceptance. The [aircraft assessment matrix](#aircraft-assessment-matrix) is a draft for development and inspector review. The [roadmap](../project/roadmap.md#work-packages) tracks remaining checks. P0 = must have, P1 = should have.

<a href="#requirements"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-design-requirements-1-dark.svg"><img src="../images/nav/menu-design-requirements-1.svg" alt="1 · Requirements" height="30"></picture></a> <a href="#assumptions"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-design-requirements-2-dark.svg"><img src="../images/nav/menu-design-requirements-2.svg" alt="2 · Assumptions" height="30"></picture></a> <a href="#risks"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-design-requirements-3-dark.svg"><img src="../images/nav/menu-design-requirements-3.svg" alt="3 · Risks" height="30"></picture></a> <!-- page-menu -->

Related: 🏗️ [Architecture](architecture.md) · ❓ [Open items](../project/open-items.md) · 🗺️ [Roadmap](../project/roadmap.md)

---

<a id="requirements"></a>

## 1. ✅ Requirements

| ID | Prio | The bridge must… | How it is checked |
| --- | :-: | --- | --- |
| R01 | P0 | Put the selected airfield frequency into standby and never change the active frequency. Deferred pending [protocol evidence](../project/open-items.md#software-and-acceptance). | Readback from the real radio |
| R02 | P0 | Keep Zander and FLARM data reaching OpenSoar. | Compare with today's installation, then test both together with the radio path (WP6) |
| R03 | P0 | Pass radio bytes both ways exactly — no truncation, conversion, filtering or mixing with other data. | Byte-exact tests including zero/A5 bytes, split and bursty traffic, slow readers (WP5/WP6) |
| R04 | P0 | For future standby tuning, distinguish sending, radio acceptance and confirmed state, and report failures or unknown state. | Tests for valid, missing, late and malformed replies and disconnects |
| R05 | P0 | Leave the radio's own controls working when the bridge disconnects or loses power. | Test on the real radio |
| R06 | P0 | Match the electrical interface and serial settings of the installed equipment. | Matching manual, connector view and settings; no incompatible signal levels on ESP32 pins |
| R07 | P1 | Be reproducible and reuse existing work where possible. | Recorded versions and configuration; license check before reuse |
| R08 | P1 | Read radio state where supported and show what OpenSoar can display. | Driver and UI review (WP2/WP4) |
| R09 | P0 | Use a full-duplex RS-422 board for the Becker, with a safe signal level at the ESP32. | [Becker wiring](../hardware/wiring.md#becker) and bench check |
| R10 | P1 | Monitor the quality and stability of the Wi-Fi link to the phone from the ESP32 without interrupting bridge traffic. | In WP6, assess which metrics the firmware can observe (S55), how to report them and what counts as a useful reading. Verify on the bench with the phone during normal traffic and a deliberate disconnect and reconnect. |
| R11 | P0 | Restrain long internal wire runs against lifting, lateral motion and rubbing under vibration. Support branches near connectors, solder joints and the ferrite, with enough service slack to unload the terminations (S80). | Check the assembled harness with the actual wire and retainers for movement, pinch points, chafing and load at the terminations. Inspect and check continuity after a representative vibration test before aircraft integration ([housing item 20](../project/open-items.md#housing)) |
| R12 | P1 | Join the configured Wi-Fi network at start-up; if that fails, open its own password-protected hotspot ([ADR-05](architecture.md#adr-05)). | On the bench: start with the network available, then with it switched off; the bridge must be reachable in both cases |
| R13 | P1 | Accept firmware updates over Wi-Fi, so the housing stays closed. Every firmware image keeps this ability and the selected partition scheme ([ADR-05](architecture.md#adr-05)). | One OTA upload in each Wi-Fi mode of R12; repeat for every new firmware image |
| R14 | P1 | Show bridge, Wi-Fi and per-device status on a web page, without disturbing bridge traffic. | Open the page on the phone during the byte-exact tests of R03; the results must not change ([firmware plan](../project/firmware-plan.md)) |
| R15 | P1 | Let the owner change serial, Wi-Fi, hotspot and port settings on the settings page without rebuilding the firmware (no login; owner decision, S191). Stored settings survive restarts and OTA updates; a Wi-Fi, hotspot or port change that is not confirmed reverts by itself ([settings page](../project/firmware-plan.md#settings-page)). | Step 3a bench checks: change, restart, OTA update, unconfirmed change, power loss during a save, reset |
| R16 | P1 | Show the data passing each device in readable form (text or hex, both directions), without disturbing bridge traffic. | Step 3b: looped data appears in the right port and direction; loop test passes with the monitor open ([data monitor](../project/firmware-plan.md#data-monitor)) |
| R17 | P1 | Show what the bridge does (start-up and restart reason, Wi-Fi, app connections, radio ownership, settings, updates, errors) on a web page, readable by kind and importance, exportable as text, and kept across a restart; never sent to a device port. | Step 3c: each kind of event appears with the right level and source; filters, Copy and Save work on the phone; the lines before a restart stay readable; loop test passes with the log open ([web log](../project/firmware-plan.md#web-log)) |
| R18 | P1 | Measure the bridge's 12 V supply and report it to OpenSoar and on the status page, with a chart of the minute values (mean, lowest, highest) over the time the bridge is on, up to 12 hours, without touching the forwarded device data ([ADR-07](architecture.md#adr-07)). | Step 3d: readings against a multimeter from 7 to 20 V; OpenSoar shows the value; the chart covers the time since start; loop test passes with the sensor port connected ([supply voltage](../project/firmware-plan.md#supply-voltage)) |
| R19 | P1 | Get data back to OpenSoar by itself after a bridge power cut or restart and after a Wi-Fi gap, with nothing to press in OpenSoar ([step 4a](../project/firmware-plan.md)). | Phone with stock OpenSoar, never pressing *Reconnect*: time to the bridge socket and to the first fresh sentence per port ([acceptance](../project/open-items.md#software-and-acceptance)) |
| R20 | P1 | Let the phone keep mobile internet while it is on the bridge's hotspot; a one-time setup step or a short workaround is acceptable (Tom, owner, 2026-11-25: not first priority, S213). | Phone on the hotspot with mobile data on: a public web page loads and OpenSoar shows fresh data |

**Not planned:** active tuning, frequency swap, volume and squelch, Larus, general XCSoar support. Aircraft installation comes later. The repository license is still to be chosen.

<a id="aircraft-assessment-matrix"></a>

### 1.1 Aircraft assessment requirements (WP8)

Use this matrix during development for the [proposed Wi-Fi-only installation](../project/work-packages.md#aircraft-assessment). Review affected rows before changing the power, wiring, enclosure, firmware, network configuration or phone behavior. Use the resulting design constraints in the work package and capture relevant bench evidence as it becomes available.

**Basis:** regulatory and spectrum rules apply within their stated scope. CS-STAN references are candidate means for the inspector to review. Manufacturer documents must match the installed revisions. Project criteria govern development and go to the inspector for agreement where used for formal acceptance. **Bench** in the evidence column indicates partial evidence from an earlier build or test setup. Record the approved limit, as-tested configuration and evidence reference when closing a row. See the [source register](../research/sources.md#source-register) and [open items](../project/open-items.md).

| ID | Basis and scope | Requirement | Verification and pass criterion | Evidence and owner |
| --- | --- | --- | --- | --- |
| AR-01 | Regulatory, route to confirm (S277–S278) | Identify the airframe, applicable design basis, manuals, existing modifications, equipment revisions and complete before/after installation. Agree the route and who may approve, install, witness and release. | Review the aircraft records and drawings. Record a disposition for each candidate clause and any required manufacturer compatibility or parts evidence. | S21 is a reported baseline. Aircraft owner and inspector to confirm the records and route. |
| AR-02 | Manufacturer and project, first scope (S22–S23, S279, S282, R02/R05/R06) | Use the Zander and FLARM data outputs only. Keep the primary FLARM warning path and existing avionics independent of the bridge. Leave Becker physically disconnected in the proposed first configuration. | Inspect the documented pinout against the installed revisions and as-built wiring. Demonstrate the existing warnings and local controls with the bridge operating, disconnected and restarting. Verify there is no bridge transmit path to the instruments in this configuration. | Bench serial evidence S154/S235. Installer to verify matching hardware and aircraft function. |
| AR-03 | Manufacturer and project, first scope (S14/S22/S23, R06, K01) | Prevent an unpowered or faulty bridge interface from backfeeding or loading instrument outputs enough to disturb existing functions. Check signal grounds, shields and shared return paths. | Review the schematic and interface ratings. On a protected fixture, measure affected signal levels and currents with the bridge off and under agreed faults. Retain normal instrument operation within the agreed electrical limits. | [Power and ground analysis](../hardware/power.md#ground). Hardware lead verifies on the fixture and installer confirms the aircraft wiring. |
| AR-04 | Manufacturer and project, CS-STAN candidate (S14/S31/S279) | Protect the bridge supply branch, select wire and fuse from the measured load and fault analysis, and keep the existing avionics supply available if the bridge branch fails. | Record wire, run, fuse location and rating, inrush and worst steady load. Review fuse time-current and interrupt ratings. On the bench verify recovery from agreed voltage dips and interruption, and that prescribed branch faults are contained. | S147 covers bench load. Hardware lead measures inrush and substantiates protection. Installer confirms aircraft load and supply details. |
| AR-05 | Project and applicable aircraft data, first scope (S278–S279, R11) | Secure the enclosure and harness with adequate clearances, connector retention and strain relief. Account for added mass and arm. | Inspect against the agreed mounting drawing and aircraft data. Check full control clearance, cable routing and retention after agreed vibration. Record the mass-and-balance effect and update records if required. | [Housing checks](../project/open-items.md#housing). Hardware lead and installer verify the installed location. |
| AR-06 | Project and CS-STAN candidate (S14/S279) | Establish the expected operating and storage conditions at the installation location for the complete assembly. | Compare measured or substantiated temperatures and moisture at the location with assembly and parts limits. Test the final assembly under agreed hot, cold, moisture and vibration conditions. Check operation, wiring continuity and retention after exposure. | [Housing and environmental checks](../project/open-items.md#housing). Hardware lead and inspector agree conditions and evidence. |
| AR-07 | Regulatory for the phone, project for the bridge (S280, K08) | Establish that the phone and installed bridge do not interfere with aircraft avionics. Include the converter, harness and Wi-Fi transmissions. | Compare aircraft baseline against bridge off, idle, transmitting under load and rebooting, with the intended phone in use. Check Becker transmit and weak-signal receive, FLARM, Zander, and other relevant equipment to agreed limits. No bridge-attributable degradation is acceptable. | [Aircraft radio noise check](../project/open-items.md#bench-hardware). Installer and inspector agree the checks and record ground results. |
| AR-08 | Spectrum, first scope in Germany (S281) | Substantiate the exact 2.4 GHz module, antenna and configured transmit power against the applicable frequency, EIRP and other radio conditions. | Review equipment documents, firmware country and power settings, antenna gain and EIRP for the as-built configuration. Measure if the available documentation cannot substantiate the selected configuration. | Hardware and firmware leads record the configuration and evidence. |
| AR-09 | Project, first scope (R02/R10/R19) | Keep supplementary data fresh in OpenSoar. Make stale or missing streams apparent to the pilot and recover automatically after a link interruption. | On the target Android and OpenSoar versions, time the longest fresh-data gap and first fresh update after Wi-Fi loss, power cut, app restart and screen lock. Test an upstream feed that stops while TCP stays connected. Verify actual user-visible freshness behavior and recovery against agreed limits. | Bench S233–S236/S254–S255. Firmware lead closes remaining findings and records target-phone results for the intended mode. |
| AR-10 | Project, first scope (R12–R17/R20) | Keep settings and firmware changes under maintainer control. Diagnostics, Wi-Fi clients and logging must leave instrument behavior intact. | Verify intended network access, replacement of default credentials, settings authorization, and update and rollback behavior. Check for data loss, memory warnings and unintended restarts under concurrent serial and web load, including a stalled client. Check mobile internet alongside fresh GPS as the separate R20 feature check. | Bench S191/S235/S254. Firmware lead reviews the current settings access model with the owner as part of the installed configuration. |
| AR-11 | Project and applicable continuing-airworthiness route (S283, R07) | Make the installed assembly and its limitations traceable and maintainable. | Match the as-built drawing, parts and harness revisions, unit ID, firmware hash, configuration and app version to test records. Document pilot isolation and stale-data procedures, inspection and replacement, and which changes require retest. File the appropriate installation and release records. | Project owner and installer prepare the package. Inspector confirms the applicable handover and release documents. |
| AR-12 | Manufacturer and project, later Becker scope (S03/S20, R01/R03–R05, K01–K04) | Verify a compatible connection on the matching AR6201. Remote tuning changes only standby, preserves the active channel and leaves local controls available. | Verify required manufacturer compatibility and approved wiring. Capture serial traffic and front-panel state during tuning, local tune or swap, app loss, queued command handling and reconnect. Verify confirmed state comes from the radio and stale commands cannot take effect. | Bench loop S234/S235. Radio integration lead and installer need matching-radio and installation evidence for this separate scope. |

---

<a id="assumptions"></a>

## 2. 🤔 Assumptions

Things the plan relies on but that are not yet confirmed.

| ID | Assumption | Confirmed by | What it blocks |
| --- | --- | --- | --- |
| A01 | The installed radio is an AR6201 variant that supports remote control. | Radio identity (WP1), matching manual (WP2) | Final wiring |
| A03 | Stock OpenSoar supports the Becker driver over TCP alongside the navigation feeds. | Integration review (WP4), app acceptance (WP6) | End-to-end software choice |
| A04 | Radio status gives a fresh enough active frequency before a standby command. | Protocol evidence (WP2), stock driver bench check (WP4) | Standby tuning acceptance |
| A05 | A separate radio TCP endpoint works without disturbing the navigation feeds. | Topology (WP1), coexistence tests (WP6) | Radio path acceptance ([ADR-01](architecture.md#adr-01)) |
| A06 | The ESP32 can carry both navigation paths plus the radio path. | UART plan (done), coexistence tests (WP6) | Bridge acceptance |

---

<a id="risks"></a>

## 3. ⚠️ Risks

All risks are open.

| ID | Prio | Risk | How it is reduced |
| --- | :-: | --- | --- |
| K01 | P0 | The wrong manual or radio variant leads to incompatible wiring — Becker publishes separate manuals per hardware generation (S03). | Match model, revision and connector view before wiring |
| K02 | P0 | A standby command carries an unknown or stale active frequency (F04). | Check both frequencies on the radio during [stock driver validation](../research/becker-driver.md#consequences), including after a local frequency change |
| K03 | P0 | Binary writes are truncated or report false success (F02/F03). | Compare stock app traffic to the expected frame and confirm the result on the radio (S12). Truncation fix integrated upstream, not yet released (S295) |
| K04 | P0 | Bridge overflow, several writers or debug output corrupt radio traffic (S05/S06). | Firmware audit, byte-exact load and failure tests, separate radio path |
| K05 | P0 | The new bridge interrupts navigation data. | Compare with today's installation; coexistence tests (WP6) |
| K06 | P0 | A simulator only repeats the driver's own assumptions. | Independent protocol evidence; label synthetic tests; simulation is never acceptance |
| K07 | P1 | Licenses or dependencies prevent reuse. | Check license files and build dependencies; no code copied without permission |
| K08 | P1 | Switching noise from the UBEC or ESP32 is heard in the VHF radio or opens its squelch. | Bench and aircraft check with the bridge on and off ([bench bring-up](../hardware/wiring.md#bring-up)) |

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
