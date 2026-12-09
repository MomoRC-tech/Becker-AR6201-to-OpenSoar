<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🏗️ Architecture

How the bridge is split up, which hardware is selected, and the decisions behind it.

> [!NOTE]
> **Status:** hardware design (ADR-04), update path (ADR-05) and schematic role (ADR-06) selected; radio path (ADR-01), bridge firmware baseline (ADR-02) and supply-voltage report (ADR-07) selected; per-app NMEA queue module (ADR-09) in firmware 0.5.34 (S294); app session module (ADR-10) in 0.5.35 (S296); planned-restart handshake module (ADR-11) in 0.5.36 (S297); `.h/.cpp` modules (ADR-12) in 0.5.37–0.5.39 (S298–S300); flight and diagnostics log (ADR-13) selected for WP11. Building and testing are tracked in the [roadmap](../project/roadmap.md).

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
| [ADR-10](#adr-10) | App session module: dialler, socket budget, supply port | ✅ Selected; in 0.5.35 (S296) |
| [ADR-11](#adr-11) | Planned-restart handshake module | ✅ Selected; in 0.5.36 (S297) |
| [ADR-12](#adr-12) | `.h/.cpp` modules instead of include-order rules | ✅ Selected; in 0.5.37–0.5.39 (S298–S300) |
| [ADR-13](#adr-13) | Flight and diagnostics log, with FLARM traffic debrief | ✅ Selected; WP11 |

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
> - For the WP11 log ([ADR-13](#adr-13); owner, 2026-12-08) the bridge firmware moves to its own table, applied once over USB: two app slots of 1.75 MB and a 384 kB file system, with NVS, otadata and coredump at their `min_spiffs` offsets. The table is [`partitions.csv`](../../firmware/bridge/partitions.csv) beside the sketch, so every build carries it; OTA leaves the board's table as it is, and a board still on `min_spiffs` runs the same app image.
> - Wi-Fi start-up ([R12](requirements.md#requirements)): join the configured network; if that fails, open the bridge's own password-protected hotspot. OTA works in both modes.
> - Every firmware image keeps an OTA receiver. The bridge firmware ([ADR-02](#adr-02)) uses ArduinoOTA with the same password and partition scheme.

| Item | Rule |
| --- | --- |
| Loader | [`firmware/ota-loader`](../../firmware/ota-loader/README.md), ArduinoOTA (S94). Tries the configured network for 15 s, then opens hotspot `WiFi-BridgeTom` at 192.168.4.1 (S96) |
| Bridge firmware | Same start-up and hotspot name; hotspot address 10.10.10.10, as on today's bridge ([configuration](../project/existing-installation.md#configuration)) |
| Availability | Hotspot and OTA stay available as long as the bridge is powered |
| Board setting | ESP32 Dev Module, partition scheme as above; PlatformIO: `board_build.partitions = min_spiffs.csv` |
| WP11 table | `nvs` 0x9000/0x5000, `otadata` 0xE000/0x2000, `app0` 0x10000/0x1C0000, `app1` 0x1D0000/0x1C0000, `spiffs` 0x390000/0x60000, `coredump` 0x3F0000/0x10000, as `partitions.csv` beside the sketch (Arduino-ESP32 3.3.13 copies it into the build). `tools/build_bridge.py` sets the size limit to one app slot; the Arduino IDE still reports the 1.9 MB of `min_spiffs`. Settings and the lifetime record stay; the file system is formatted again, so the saved log starts empty. An older firmware still runs on it but formats the file system again |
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
| Out of scope | The supply-voltage port's own stall timer (`supply.h`); it moves with the app session module ([ADR-10](#adr-10)) |
| Release | New firmware version; CI build of both variants, [loop check](../../firmware/bridge/README.md#loop-check), resource-table row and a 5-minute bench acceptance run ([test plan](../project/testing.md)) |
| Implemented | Firmware 0.5.34, 2026-12-08: host test in CI, loop check and 5-minute acceptance run the same as 0.5.33 (S294) |

Steps and checks: [WP12](../project/work-packages.md#engineering-skills).

<a id="adr-10"></a>

### 3.10 ADR-10 — app session module

> [!TIP]
> **Selected** (owner, 2026-12-08; spec in [issue #7](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/7)):
> - Everything about getting apps connected to ports moves into one header-only module, `firmware/bridge/app_session.h`: dial targets, dial schedule, network-mode target choice, last-phone rule, socket budget, refusal log pacing, session end reasons, the supply port's stall close and the dial status rows.
> - No sockets, Wi-Fi calls, globals or `millis()` inside: the module reaches the outside world through a **network adapter** and one **port adapter** per port, both small abstract classes; the time is an argument.
> - The bridge behaves as before: same timing, same log wording, same status page.

| Item | Rule |
| --- | --- |
| Objects | One session object per task for the ports it owns (loop task: Zander, FLARM, Becker; status task: supply voltage). A shared object holds what crosses tasks, as atomics: both app socket counts, the one-connect-in-progress flag and the network-mode target |
| Network adapter | Start a non-blocking connect, poll it (pending, connected, failed with a reason), close it; the hotspot station list with addresses; own address, hotspot address and mask, gateway, settings-page phone address, hotspot or network mode, connected; the log output |
| Port adapter | Free slot, open slots, how the app left an open session (alive, reset, closed; Becker and supply always say alive), take over a connected socket (socket setup included: blocking mode, no delay, keepalive), end a session, TCP port, name and the wording of the end line. Supply also reports when its app last took data |
| Dial schedule | Retry 3 s; connect timeout 1 s; after 3 silent attempts in a row every 30 s; any answer resets the count. One connect in progress across both tasks. A finished connect with no free slot (Becker: the radio got an owner) is dropped without counting as a failure. Setup or take-over failure counts as "error" |
| Targets | Hotspot: one target per station address inside the hotspot subnet, station list read once a second; a station that leaves ends its session. Network mode: the loop task chooses once a second (settings page → last phone seen → gateway; never the own address) and stores it in the shared object; the status task reads it |
| Last phone | The module decides which accepted address counts (not with a settings-page address, not in hotspot mode, not the own or an invalid address). Loading and saving it in flash stays outside, in `app_ports.cpp` since 0.5.39 |
| Budget | 6 app connections across all ports and both tasks; accepted and dialled sessions count the same. The accept check answers "take" or "refuse" and paces the refusal line to one per 30 s. Slot choice, radio readiness, keepalive and queue memory stay with the callers |
| Accept over a dialled slot | Callers tell the module when an accepted app takes a slot; a dialled target there waits 3 s before its next attempt |
| Supply stall | The module's stall check ends a supply app that took no data for 60 s, with the same reason text. `supply.h` calls it after each sentence send, as before: a check every tick would also close apps while there is no plausible reading and no sentence is sent. Zander and FLARM keep the `AppQueue` stall check ([ADR-09](#adr-09)) |
| Status rows | The module returns address, attempts and state per target. `app_ports.cpp` (until 0.5.38 `bridge.ino`) keeps the copy under the lock, the 100 ms publish pace and the JSON |
| Planned restart | `dropPending()` closes the connects in progress for the task's ports. The restart handshake is [ADR-11](#adr-11) |
| Stays outside | Radio ownership and handover ([ADR-01](#adr-01)), the app queue ([ADR-09](#adr-09)), the restart handshake ([ADR-11](#adr-11)), `.h/.cpp` split (candidate 3) |
| Host test | `tools/host_app_session/app_session_test.cpp`, built like the app queue test and run in CI, with a fake clock, network and ports. One case per rule in issue #7's testing list, plus the supply stall |
| Release | Firmware 0.5.35: CI build of both variants, resource-table row, [loop check](../../firmware/bridge/README.md#loop-check) and a 5-minute hotspot acceptance run ([test plan](../project/testing.md)). Network-mode dialling on the device: WP12's closing 30-minute run |
| Implemented | Firmware 0.5.35, 2026-12-08: host test in CI, loop check and 5-minute acceptance run the same as 0.5.34 (S296) |

<a id="adr-11"></a>

### 3.11 ADR-11 — planned-restart handshake module

> [!TIP]
> **Selected** (owner, 2026-12-08; spec in [issue #8](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/8)):
> - The handshake that closes every app socket before a planned restart ([S198](../research/sources.md)) moves into one header-only module, `firmware/bridge/planned_restart.h`: the closing flag, each task's done state and count, the wait for the other task, the log line, the FIN wait and the reboot.
> - No sockets inside: each task plugs in an adapter that closes its own apps. The time, the waiting and the reboot come through a system adapter.
> - Every planned restart of the running bridge goes through it.

| Item | Rule |
| --- | --- |
| Task adapters | Loop task: Zander, FLARM and Becker (connects in progress dropped, pending connections accepted and closed, listeners ended, `shutdown()` on every app socket). Status task: the supply-voltage port the same way, then the lifetime counters saved. Each returns the number of connections closed |
| Ticks | Each task calls the module's tick; while a restart is under way it does its part once and reports "closing", and the task stops accepting and forwarding |
| Sites | Settings-page and network self-check restarts (`restartSoon`), the settings trial revert, the end of a firmware update and the stuck-status-task restart. The hotspot failure in `setup()` (no apps yet) and the bench build's time-up restart stay as they are |
| Firmware update | The module runs the handshake without rebooting: ArduinoOTA reboots after its end callback |
| Lifetime counters | Saved by the status task during its part, so a firmware update also keeps its operating time. A stuck status task saves nothing, as before |
| Timing | Close the own apps, wait up to 1 s for the other task, log, 300 ms for the FINs, reboot. The web handler keeps its 800 ms answer delay before the call; the trial revert drops its extra 200 ms |
| Log | `Restart: N app connection(s) closed`, with ` (one task did not answer in 1 s)` after a timeout; wording unchanged |
| Both tasks at once | The first request starts the handshake; a second one does its own part if not done yet and waits for the same handshake. Each task closes its apps only once |
| Stays outside | The socket code of each task's close, the app session module ([ADR-10](#adr-10)), `.h/.cpp` split (candidate 3) |
| Host test | `tools/host_planned_restart/planned_restart_test.cpp`, run in CI, with a fake clock that runs the other task's tick while the caller waits; one case per rule in issue #8, plus a mutation check |
| Release | Firmware 0.5.36: CI build, resource-table row, [loop check](../../firmware/bridge/README.md#loop-check), a settings-page restart and a firmware update with apps connected. No 5-minute acceptance run: forwarding and buffers are unchanged ([test plan](../project/testing.md)) |
| Implemented | Firmware 0.5.36, 2026-12-08: host test in CI; firmware update and settings-page restart close all four app connections with a FIN, log the same line, and keep the lifetime operating time; loop check passes (S297) |

<a id="adr-12"></a>

### 3.12 ADR-12 — `.h/.cpp` modules instead of include-order rules

> [!TIP]
> **Selected** (owner, 2026-12-08; spec in [issue #9](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/9)):
> - Each firmware module becomes `name.h`, the interface (types, constants, `extern` declarations, function declarations), and `name.cpp`, the definitions. Every file includes what it uses, so no rule about include order remains.
> - `bridge.ino` keeps `setup()`, `loop()` and the forwarding loop.
> - The bridge behaves as before.

| Item | Rule |
| --- | --- |
| Header-only | `app_queue.h`, `app_session.h` and `planned_restart.h` (socket-free and host-tested; the app queue is on the forwarding hot path), `nav_sentences.h`, `config.h`, `credentials.h`. `device_image.h` is included by the status page's `.cpp` only |
| Shared state | Each shared object has one owning `.cpp` and an `extern` declaration in that module's header; no catch-all globals header. Functions used in one file only stay `static` |
| Start-up order | No global's constructor uses another file's global; holding a reference is fine |
| Layout | Flat in `firmware/bridge/`, as before |
| Increments | Each with its own version and push. **a**, 0.5.37: `weblog`, `settings` (the settings host test also compiles `settings.cpp`). **b**, 0.5.38: `lifetime`, `savedlog`, `chiptemp`, `monitor`, `log_page`, `settings_page`, `supply`, `status_page`. **c**, 0.5.39: `bridge.ino`'s own modules: app ports and dial status, radio port, `nav_scan`, `bench` |
| Checks | Each increment: CI build of both variants, flash and static RAM within about 1 % of the previous version, [loop check](../../firmware/bridge/README.md#loop-check), the planned-restart check, status, settings and log pages load. Increment c moves forwarding code and adds a 5-minute acceptance run ([test plan](../project/testing.md)) |
| End of WP12 | After increment c, WP12's closing 30-minute run on 0.5.39, with network-mode dialling ([ADR-10](#adr-10)) |
| Implemented | 2026-12-08: weblog and settings in 0.5.37 (S298), the web-side modules in 0.5.38 (S299), app ports, radio port, navigation scan and bench helpers in 0.5.39 (S300). Restart, loop and page checks the same as before; the 0.5.39 acceptance run matches 0.5.35 apart from a lower memory minimum (69 kB), which did not recur in WP12's closing 30-minute run (78 kB, S301) |

---

<a id="adr-13"></a>

### 3.13 ADR-13 — flight and diagnostics log

> [!TIP]
> **Selected** (owner, 2026-12-08; WP11):
> - The bridge keeps a log for the pilot's debrief and for diagnosis: one record a minute, events, and a FLARM traffic debrief.
> - It reads copies of the Zander, FLARM and radio data only. Forwarded bytes stay unchanged, and it never sends anything to FLARM or the radio.
> - Other aircraft: no ID, record or path is stored; only counts, the nearest aircraft's distance and height difference per minute, the farthest aircraft heard and warnings (owner, 2026-12-08; S305, S306). Aircraft flagged "no track" are left out of these values and only counted.
> - FLARM warnings of alarm level 1 are logged too, not only levels 2–3, with the type rules and the viewer split in the Events and Views rows (owner, 2026-12-09; S303).

| Item | Rule |
| --- | --- |
| Questions it answers | **Pilot:** flights and their times; height, ground speed and rough track; radio frequencies used; FLARM warnings; traffic met. **Diagnosis:** restart and its reason, low supply, chip temperature, an instrument gone silent, the phone dropped off, a session left open, low memory, serial receive errors |
| Minute record | Supply lowest, mean and highest, seconds below the threshold; chip temperature; phones on Wi-Fi and the weakest signal; per port: bytes received, receive errors, connected apps; lowest free memory; one GPS point (position, GPS height, ground speed); FLARM: sending, GPS and power state, aircraft received, nearest aircraft's distance and height difference, aircraft within 1 km, farthest aircraft heard |
| Events | Start with reset reason; radio active and standby frequency as the radio reports a change, once it stayed for 3 s; FLARM warning (alarm level 1–3; level, kind, direction, distance, height difference): aircraft and obstacle alarms when they begin or rise; traffic advisories at most once per 10 s; an Alert Zone visit is one event until 30 s without an alarm; FLARM error of severity 2–3; FLARM versions; take-off and landing, inferred from GPS ground speed |
| Aircraft met | The FLARM values of the minute record, FLARM warnings and the no-track count. No record, path or replay of another aircraft (S305, S306) |
| No track | FLARM data port protocol 8 or later carries the flag: flagged aircraft are left out of the minute values; their warnings keep time and level only. Without the flag: of the FLARM values only sending, GPS and power state, aircraft received, and warnings with time and level; and the status page names the FLARM setting that enables the traffic debrief (S303) |
| Stealth | Stored as FLARM sends it (altitude noise, no speed); use after landing is allowed (S303) |
| FLARM setting | Recommended: output `91` (all sentences, protocol 9) at 19,200 baud or more ([open item 3](../project/open-items.md#installed-equipment)). Changing it in the aircraft is a separate step with the owner's approval at the ground test |
| Time | Elapsed time per start; UTC from a valid `$GPRMC` (WP11 step 2) |
| Export | CSV: minutes and events. Every row carries record format, firmware version, start number and UTC; an empty cell means not known |
| Views | Page `/flightlog` (0.5.44), one self-contained file: Flights (time, height, speed, radio frequencies), Traffic (values, warnings and charts of nearest, within 1 km and farthest, per flight), What happened (restarts, low supply, temperature, memory, receive errors, FLARM errors, events), Timeline (charts). CSV downloads and a clear button. The headline **FLARM warnings** counts levels 2–3; level 1 is shown separately, in amber, as early warnings, advisories and Alert Zone visits (0.5.46). The **Save the viewer** link (0.5.45) downloads the page itself; saved on a phone, it opens offline and reads the two CSV files (S315, S316). No replay or aircraft list (dropped, S304; the [prototype](../../tools/prototypes/wp11_log/README.md) shows them on invented data) |
| Flight grouping | A flight's minutes and events come from one bridge start. Without a recorded landing, the viewer shows **Landing not recorded** and displays the saved No Track count when it can match it to the flight. If rotation can have removed the takeoff record, **Whole log** keeps the retained data visible alongside later flights. Legacy and blank FLARM fields show unknown status. Live and saved CSVs use the same rules |
| Storage | Up to 288 kB of the 384 kB file system ([ADR-05](#adr-05)); the saved log keeps its 64 kB. About 65 hours of operating time, calculated from the 75-byte minute record of 0.5.43 (70-byte payload with the FLARM tail, 5 bytes overhead) and few events; records of 0.5.42 stay readable, their FLARM cells empty |
| Record stream | One stream of records of two kinds (minute, event), each with kind, length and checksum, and the format version. After a power cut, reading a segment stops at its first bad checksum; older records stay valid, and writing continues in a new segment. Module [`record_stream.h`](../../firmware/bridge/record_stream.h) |
| Rotation | Segment files of 8 kB; when full, the oldest segment is deleted. The page shows how far back the log goes and has a clear button |
| Write timing | The status task appends once a minute: the minute record and the events since. A planned restart or firmware update saves the partial minute. A power cut, such as the master switch after landing, loses at most the last minute |
| Download | The bridge converts records to CSV while sending; no CSV is stored |
| No-track count | Per flight, the number of aircraft with "no track" met, written when the flight ends or the bridge restarts; no time, distance or direction. A flight runs from take-off (30 km/h or more on 3 GPS fixes in a row) to landing (below 20 km/h for 30 s); FLARM sends no ground status. Their IDs stay in RAM only, to count each once, up to 32 per flight |
| Privacy | [Data protection and FLARM](#log-privacy) |
| Increments | Test-first, each with its own version and acceptance run: 1. record stream and rotation as a PC-tested module, with power cuts during a write; 2. minute records, start and radio events, CSV download; 3. FLARM values, warnings, errors, versions and the no-track count; 4. viewer, with the clear button (0.5.44); 5. level-1 warnings and their separate viewer counts (0.5.46). Increment 1 is not installed on its own; the USB flash for the new table and the bench run come with increment 2 (owner, 2026-12-08) |

<a id="log-privacy"></a>

### 3.14 Flight log: data protection and FLARM

The project's own assessment of the [ADR-13](#adr-13) design, 2026-12-08, from S303, S305 and S306. It is not legal advice, and neither FLARM nor a data protection authority has confirmed it.

> [!TIP]
> **Result:** the design is meant to conform with FLARM's "no track" rule and with the GDPR (DSGVO). The tables show what supports this and what is unconfirmed.

**FLARM**

| Rule (S305, S303) | Design |
| --- | --- |
| Data of an aircraft with `NoTrack=1` is not stored | Left out of all minute values; no ID, position, distance or height is written |
| Removing the ID does not free a position from that rule | No path or replay of any aircraft is stored |
| The flag must be known to be respected | Without it (data port protocol below 8): no distance or height of other aircraft |
| Stealth data may be used after landing | Stored as FLARM sends it |

Reading of the project, not stated in the sources: a per-flight count of "no track" aircraft, and the time and level of their warnings, are not data of a track.

**GDPR (DSGVO)** — if it applies, other pilots may be identifiable by matching time and position with other records (S306).

| Point | Design and assessment |
| --- | --- |
| Purpose | The pilot's safety debrief and fault finding on the bridge |
| Legal basis | Legitimate interest, Art. 6(1)(f) |
| Necessity, data minimisation | No ID, type or path; other aircraft appear as minute values and warnings |
| Balance of interests | Data stays on the bridge, nothing is uploaded or published; "no track" is respected |
| Storage limit | Oldest entries are overwritten; a clear button |
| Access | No login on the web pages: the Wi-Fi password is the only protection |
| The pilot's own data | Position and radio frequencies of whoever flies. In a shared aircraft, tell the pilots about the log |

**Unconfirmed** (accepted as it is for a hobby project; owner, 2026-12-08):

- No ruling or FLARM statement on this use was found (S306).
- Warnings of aircraft without "no track" keep direction, distance and height difference. S306 suggests checking whether time and level are enough.
- A missing "no track" flag is not consent (S306).
- Receiving FLARM in Germany has its own rule on intended recipients (TDDDG §5, S306), assessed there for direct radio reception; the bridge reads the wired data port only.

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
