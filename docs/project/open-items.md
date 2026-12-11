<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# ❓ Open items

The one list of everything still missing: what is needed, who provides it, and what it unblocks. Other pages link here instead of repeating open questions.

> [!NOTE]
> **Status:** WP3 bench bring-up is complete. The open items cover installation, equipment identification and software acceptance.

<a href="#bench-hardware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-open-items-1-dark.svg"><img src="../images/nav/menu-project-open-items-1.svg" alt="1 · Wiring and parts for installation" height="30"></picture></a> <a href="#housing"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-open-items-2-dark.svg"><img src="../images/nav/menu-project-open-items-2.svg" alt="2 · Housing fit and installation" height="30"></picture></a> <a href="#installed-equipment"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-open-items-3-dark.svg"><img src="../images/nav/menu-project-open-items-3.svg" alt="3 · Installed equipment" height="30"></picture></a> <a href="#software-and-acceptance"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-open-items-4-dark.svg"><img src="../images/nav/menu-project-open-items-4.svg" alt="4 · Software and acceptance — later" height="30"></picture></a> <!-- page-menu -->

Related: 🗺️ [Roadmap](roadmap.md) · 🤔 [Assumptions](../design/requirements.md#assumptions) · 🛩️ [Existing installation](existing-installation.md)

---

<a id="bench-hardware"></a>

## 1. 🔧 Wiring and parts for installation

Bench bring-up is complete. These items remain before the bridge is connected in the aircraft; the [installation checks](../hardware/wiring.md#bring-up) are steps 14–16 there.

| # | Item | What is needed | How it is closed |
| :-: | --- | --- | --- |
| 1 | Fuse | Select fuse rating and speed from the running current (60–90 mA at 12 V, S147) and the wire protection requirements; switch-on inrush is not measured | Owner selection |
| 2 | F1 holder | Inline holder in the 12 V harness at its supply end is selected; holder part and fuse format ([protection](../hardware/power.md#protection)) | Owner selection with item 1 |
| 3 | Supply-cable protection | Owner confirmation of cable length, routing and wire specification; where F1 sits at the supply end ([protection](../hardware/power.md#protection)) | Owner supplies harness details; agree cable protection before aircraft connection |
| 6 | Device connectors | Photos of the installed connectors (from Tom); device models are [installed-equipment items 1–3](#installed-equipment) | Confirms the pin views in the wiring tables |
| 7 | Becker J1 | Installed J1 revision, moulded pin numbers and which pins are already used | Confirms the J1 pins and the J1-21 ground |
| 8 | Radio noise | No audible noise or squelch opening caused by the bridge | Check in the aircraft |
| 9 | Smaller RS-422 board | Candidate 20 × 45 mm, 3.3 V variant ([modules](../hardware/modules.md#rs422-candidate), S249): seller link, chip marking, loose-board check, fit in the housing | Owner orders one sample; owner selects after the check |

---

<a id="housing"></a>

## 2. 📦 Housing fit and installation

Checks on the [housing](../hardware/housing.md) bench prototype as built, and on its eventual placement in the aircraft.

### 2.1 Installation and environment

| # | Item | What is needed | How it is closed |
| :-: | --- | --- | --- |
| 1 | Location in the aircraft | Which shaded spot the bridge sits in, maximum envelope (L × W × H) at that spot, orientation, and which structure the cable ties through the four base tie loops go around | Owner / Tom; photo and measurement of the spot |
| 2 | Cable exits | Direction from which the 12 V harness and the instrument cables arrive at the connector side; free space in front of it for the mating plugs, DE-9 backshell and cable bend radius | Owner, from item 1 |
| 3 | [Winter moisture and summer heat](../hardware/housing.md#climate) | Coldest intended start, wetting after covered storage, hottest parked mounting spot and powered temperature rise | Owner / bench builder. Use the checks below before deciding on a different hood. |
| 4 | Distance to compass and radio antenna | Minimum distance from the magnetic compass (UBEC coil, ferrite ring, steel screws and inserts) and from the VHF antenna cable | Owner / Tom; compass check in the aircraft |
| 5 | Wi-Fi path | Antenna position relative to the phone and surrounding structure | Owner selection; check in the aircraft |

**Item 3 — proposed climate checks**

- [ ] At the proposed spot, log air temperature and relative humidity through damp nights, thaw and a sunny closed-canopy stop. Record cover and canopy position. With the bridge unpowered, compare a board or connector surface temperature with the local dew point. Look for droplets, tide marks and corrosion inside the hood and at both plugs. A dry afternoon inspection can miss overnight dew.
- [ ] Read both RS-232 chip markings and the MAX490 suffix. Check operating and storage limits for the delivered boards, UBEC and actual filament. Record any missing limit and the margin available at the coldest intended start and hottest operating condition.
- [ ] On the bench, reproduce the hot mounting-site air temperature and orientation after an unpowered soak. Run the fully wired bridge on its normal supply with sustained Wi-Fi and representative serial traffic. Log input volts and amps, air beside the box and RS-232 boards, surface temperatures at the ESP32 regulator, UBEC and loaded PETG clamp, and the bridge's [chip temperature](../../firmware/bridge/README.md#chip-temperature), until stable. Check for resets, serial errors and loss of retention after cooling.
- [ ] Fit the roof-grille hood on the in-use base with the original four M3 × 6 screws. Check seating and side-wall flex during removal. Compare with the original hood at the same orientation, ambient temperature and steady electrical load. Record the temperature rise above ambient with each hood.
- [ ] If considering a solid hood, repeat with the slots temporarily blanked on the dry bench, at the same ambient, load and clearances. Compare each temperature rise above local ambient. Stop before an applicable limit. Advance the preferred configuration only with dry boards and connectors, temperature margin and retained fit. Resolve any water path, unknown critical rating or loss of margin before installation.

### 2.2 Construction

Fit and assembly of the bench build passed (S156).

| # | Item | What is needed | How it is closed |
| :-: | --- | --- | --- |
| 1 | Internal harness retention | Check the [floor retainers](../hardware/housing.md#floor-guide), the [ferrite cradle](../hardware/housing.md#ferrite-cradle) and support at the DE-9 breakout, signal runs and board branches against [R11](../design/requirements.md#requirements): movement, chafing and continuity after representative vibration, and cradle retention at the expected loaded temperature | Physical vibration and heat checks |
| 2 | Ground path rating | Rate the full ground path through the [GND-J splice](../hardware/housing.md#internal-routing) for the documented fault currents | Owner check against the [power page](../hardware/power.md) |

---

<a id="installed-equipment"></a>

## 3. 🛩️ Installed equipment

M1 covers the installed instruments, their interfaces and the navigation baseline. See the [existing installation](existing-installation.md) for the information already available.

| # | Item | What is needed | From | Unblocks |
| :-: | --- | --- | --- | --- |
| 1 | Radio | Type plate, article number, hardware/software versions of the reported AR6201-(022); J1 occupancy is [wiring item 7](#bench-hardware) | Tom | Matching manual and interface |
| 2 | Zander ZS1 | Program version, baud and output settings, cable | Tom | Serial settings |
| 3 | FLARM | Model and firmware (reported Classic, IGC series 6), socket used, baud and output settings (`NMEAOUT`, `BAUD`). The traffic debrief needs output `91` at 19,200 baud or more ([ADR-13](../design/architecture.md#adr-13)); a change needs the owner's approval | Tom | Serial settings, traffic debrief |
| 8 | Navigation baseline | Data types, update gaps, reconnect behaviour of today's setup | Owner / Tom | Acceptance limits for the new bridge |
| 10 | Radio ground | Whether both P1 ground pins (13, 25) run to the battery minus, and whether the radio's grounding bolt is connected | Tom / owner | Confirms the radio cannot return its current through the bridge ([ground](../hardware/power.md#ground)) |

---

<a id="software-and-acceptance"></a>

## 4. 💻 Software and acceptance — later

See the [bridge firmware plan](firmware-plan.md) and the [stock OpenSoar driver setup](../research/becker-driver.md#consequences). The [aircraft ground test](aircraft-ground-test.md) collects the evidence for the radio items.

| # | Item | What is needed | Unblocks |
| :-: | --- | --- | --- |
| 1 | Protocol | Compare the [public frame and channel mapping](../research/becker-driver.md#protocol-details) with a timestamped capture of both labelled directions on the matching radio. Record CM/CH versions, interface/settings and associated panel actions; use the [evidence contacts](../research/becker-driver.md#evidence-contacts) to request reference exchanges. Establish status timing at start, on reconnect and after changes, and distinguish echo, rejection and applied state. Confirm whether a standby-only command synchronizes the built-in head. If a paired write is required, establish how the radio handles a concurrent local change. [Issue #4](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/4) | Standby tuning |
| 2 | Radio configuration | Match the manual to the installed hardware and CM/CH versions, identify occupied J1 pins and verify the serial settings on the [selected interface 2](../hardware/wiring.md#becker). The bridge uses 9600 8N1 as a bench starting point. Record the Tandem setting and have the owner or installer decide before changing it. [Adapter evidence](../research/becker-driver.md#manuals) | Port configuration |
| 3 | Application integration | Check the stock OpenSoar AR62xx driver over TCP alongside navigation | Application acceptance |
| 4 | Network settings | Network to join in the aircraft and the passwords of the new bridge; hotspot name ([ADR-05](../design/architecture.md#adr-05)), address and ports ([firmware plan](firmware-plan.md)) are selected | App and bridge configuration |
| 6 | Physical acceptance | Check local controls and navigation on the matching bench setup. For standby tuning, compare app result, captured bytes and both front-panel channels at startup, after reconnect and around a local tune or swap. Verify the requested standby and preservation of the active channel set by the pilot. | Radio acceptance |
| 8 | Sustained load and heap | Hotspot hour at 160 MHz passed for the normal Zander and FLARM readers, Becker loop and voltage (S235). Stalled clients are closed: a silent one by the bridge's TCP keepalive at about 40 s (S236); one that keeps sending by the 60 s rule on Linux, by Windows itself at about 45 s (S254). In bench network mode the 8-bit heap minimum fell to 5 kB and the memory guard fired twice, without a restart (S255). A settings save without changes restarts without a log line (S254). | Bridge reliability |
| 11 | Becker owner handover | Check delayed replies with the matching radio. The 0.5.29 DE-9 handover passed (S234) | Radio ownership |
| 12 | Remaining review checks | Code review findings 6–9: UART FIFO margin during flash writes, ROM output on the Zander transmit pin, apps held during a navigation scan, low items | Bridge reliability |
| 13 | Second phone | With the main phone already receiving, check the second app in the background or with its screen locked (last row of section 4.1). Follow-up coverage after step 5 | Two-phone operation |
| 14 | OpenSoar driver corrections | Counted write and host regression submitted: PR [OpenSoaring/OpenSoar#62](https://github.com/OpenSoaring/OpenSoar/pull/62), issue [#63](https://github.com/OpenSoaring/OpenSoar/issues/63), stock-app reproduction (S253). The maintainers merged the fix into `work26` and `work` (2026-12-05); no release holds it yet (latest 7.46.26.1). Define radio-confirmation behavior separately with protocol item 1. [Issue #5](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/5), [failure history](../research/becker-driver.md#failure-history) | WP4/WP5 driver verification |
| 15 | OTA password back on | Since 0.5.32 normal builds accept OTA uploads without a password during development (`OTA_OPEN_DEV` in [`config.h`](../../firmware/bridge/config.h)). Owner decision 2026-12-09: the first aircraft session ([ground test](aircraft-ground-test.md#first-session)) runs with OTA open. Remove that line and build with the bridge's own `OTA_PASSWORD` before regular service | Aircraft build |
| 17 | Hotspot link drop | Twice the bench PC's adapter left the hotspot and rejoined by itself during a test, which releases the radio port (S287). Tell adapter and bridge apart if it recurs | Bridge reliability |
| 18 | Phone rejoin after a power cut | In the dry run the Pixel 4a took 56 s for fresh data after one cut and had none within 70 s after two others (S289). The firmware review found no change since 0.5.22 that explains it; in cut 1 the phone rejoined 5.5 s after power-on (3 s after the hotspot opened; 0.5.22: 16–18 s) and then stopped taking data, in cuts 2 and 3 it stayed off the hotspot (S290). On 2026-12-09, after the supply was restarted by hand, the phone and the PC's second adapter went back to the home network, not the hotspot, and were rejoined by hand (S317); after the over-the-air flash of 0.5.47 the phone returned to the hotspot by itself. Bench repeat on 0.5.47 (2026-12-09, owner's go; 5 s cuts through MoBench-Uno relay 1, 100 s watched per cut, the phone's home-network auto-join off, screen on): in all three cuts the bridge answered, the phone was back on the hotspot and all three dialled ports were connected within 8 s of power-on (bridge-side timing only; fresh data in OpenSoar was not read because no feed ran). Not yet done: the same on the aircraft phone and a wired radio/FLARM feed. Repeat with 3 min per cut (`aircraft_session.py --cards T9 --cut-wait 180`; `power_cut_timing.py` reads the times), screen on, without the PC reconnect churn; if rejoins still take over 30 s, run the same cuts on release `wifi-baseline-v0.5.29` (core 3.3.12, no mDNS) with the same phone. Repeat the power-cut card with the aircraft phone when the bridge is installed, or directly before the session. After an OTA restart on 2026-12-10 the Pixel 4a rejoined after about 3 min (S321), longer than the 180 s of `--cut-wait`: wait longer before counting a failure. | WP14 card T9 |
| 20 | Serial rates above 19200 | The 0.5.33 buffer sizing is tested at 80 % of 19200 only (S286, S287). Check the installed devices' rates first | Port configuration |
| 21 | Six-connection limit with a recording phone | S325: the Pixel 4a held 3 sockets (status showed Zander 2, FLARM 2, Becker 1 and supply 1 in use, 6 in all) and the recording Pixel 6a's supply and FLARM sockets were refused every second and lost data. Done: the session tool takes the supply voltage from the status poll (no socket); `--supply-stream` restores the port. Open: confirm a complete recording in the next session; the recorder now uses 2 sockets (3 with the radio owner in T2, T3, T5), the Pixel 4a 3, so a second OpenSoar phone beside both would exceed 6 | Complete recordings |
| 22 | Phone not rejoining after a power cut | S325: the owner cut the bridge power by hand at about 16:59 (not a fault; supply 13.00 V until then). After power-on the recording Pixel 6a did not reach the bridge for 6.5 min and the session tool gave no warning. Check whether the 6a rejoins the hotspot by itself, and make the tool report a lost bridge | Complete recordings |

The six-connection limit is deferred for the one-phone workflow. Revisit it if normal reconnects lose data or two-phone operation becomes important. The general TCP-to-UART write refactor is deferred in [issue #3](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/3).

### 4.1 Phone acceptance

Use the [normal build](../../firmware/bridge/README.md#build), one [TCP port entry per device](../manual/user-manual.md#connect-opensoar), and a changing synthetic navigation sentence. Disconnect the PC's test clients and leave mobile data on. Never press *Reconnect* during a case.

| Case | Result or evidence to record |
| --- | --- |
| OpenSoar restart and phone Wi-Fi toggle | ✅ Fresh Zander GPS returned automatically (S233) |
| Bridge restart and hard power cut | ✅ All three instrument sockets returned after the web restart. Fresh GPS returned after the cut (S233) |
| Web restart while phone is locked | ✅ All three instrument sockets and GPS returned after unlock (S234) |
| Stock AR62xx entry | ✅ Socket recovery and DE-9 loop handover checked on the bench (S233–S234). Actual tuning requires items 1, 2 and 6 |
| Bench PC in network mode | ✅ Fresh data returned by itself after a web restart and after the app was closed and reopened; [network recovery test](../../tools/network_recovery_test.py) (S255) |
| Mobile internet over the hotspot | ✅ Web access over mobile data while OpenSoar received fresh Zander GPS, after an automatic rejoin (S285) |
| Second phone, follow-up | With the main phone already receiving, observe the first phone while the second app is backgrounded or its screen is locked |

Use [bridge status and log counters](../../firmware/bridge/README.md#status-page) for socket times. In OpenSoar, use the device list or a changing clock for fresh data. Record which ports had a feed and the versions used.

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
