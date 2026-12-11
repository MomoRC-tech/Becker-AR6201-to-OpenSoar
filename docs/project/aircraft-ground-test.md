<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🛩️ Aircraft ground test

How to run the first session with the bridge in the aircraft, wired to the installed Becker radio, Zander and FLARM: what to prepare, which test cards to run, and how the session is captured and evaluated automatically.

> [!NOTE]
> **Status:** planned as [WP14](roadmap.md#work-packages). The session tools in [section 2](#tools) are written and the [bench dry run](#preparation) has run them (S289); phone recovery after a power cut is [open](open-items.md#software-and-acceptance) (item 18). The [first session](#first-session), a shortened card set with the glider in its trailer, is set for 2026-12-11. Ground only: no flight, no release to service ([WP8](work-packages.md#aircraft-assessment)).

<a href="#scope"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-aircraft-ground-test-1-dark.svg"><img src="../images/nav/menu-project-aircraft-ground-test-1.svg" alt="1 · Goals and rules" height="30"></picture></a> <a href="#tools"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-aircraft-ground-test-2-dark.svg"><img src="../images/nav/menu-project-aircraft-ground-test-2.svg" alt="2 · Session tools" height="30"></picture></a> <a href="#preparation"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-aircraft-ground-test-3-dark.svg"><img src="../images/nav/menu-project-aircraft-ground-test-3.svg" alt="3 · Preparation" height="30"></picture></a> <a href="#test-cards"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-aircraft-ground-test-4-dark.svg"><img src="../images/nav/menu-project-aircraft-ground-test-4.svg" alt="4 · Test cards" height="30"></picture></a> <a href="#first-session"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-aircraft-ground-test-5-dark.svg"><img src="../images/nav/menu-project-aircraft-ground-test-5.svg" alt="5 · First session: trailer, 2026-12-11" height="30"></picture></a> <a href="#after"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-aircraft-ground-test-6-dark.svg"><img src="../images/nav/menu-project-aircraft-ground-test-6.svg" alt="6 · After the session" height="30"></picture></a> <!-- page-menu -->

Related: ❓ [Open items](open-items.md) · 🔌 [Wiring bring-up](../hardware/wiring.md#bring-up) · 📻 [Becker driver](../research/becker-driver.md) · 📈 [Data monitor](../../firmware/bridge/README.md#data-monitor)

---

<a id="scope"></a>

## 1. 🎯 Goals and rules

| Goal | How the session meets it |
| --- | --- |
| Proof that the bridge works | Timestamped captures of all three devices, the bridge log and a video of the radio panel, tied to one firmware hash and settings record |
| Data for the bench | Raw byte files per device and direction, in a format the replay tools read |
| Questions only real hardware answers | One test card per question, each linked to its [open item](open-items.md) |

- Ground session with the aircraft owner or Tom present; the instruments stay as installed.
- One capture per card, each at most 30 min. All cards take about 3 h; the [first session](#first-session) runs a one-hour subset.
- The laptop records; the pilot-side actions follow the prompts of the session tool. A card that needs a person says so in its *Operator* column.
- Captures stay in a private folder outside the repository: they contain the network name, addresses and aircraft data. Only redacted extracts and findings go into the repository.
- The radio transmits only in card T7, on a frequency and with a call the owner chooses, as radio rules allow.

> [!WARNING]
> **Supply protection:** connect the bridge to the aircraft supply only with the selected fuse in its F1 holder at the supply end ([open items 1–3](open-items.md#bench-hardware), [protection](../hardware/power.md#protection)). Without it, a harness fault draws unfused battery current.

---

<a id="tools"></a>

## 2. 🤖 Session tools

Everything runs on a laptop joined to the bridge hotspot, with the normal aircraft firmware. No separate logging firmware: the evidence comes from the firmware that is installed, and the bridge's 128 kB log storage would hold only about a minute of instrument data.

| Tool | What it does |
| --- | --- |
| `tools/field_test.py` | Guided menu over the tools below, started by double-clicking `tools/field-test.cmd`: practice without a bridge, connection check, [one-hour card order](#first-session), optional cards, report |
| `tools/field_web.py` | The same menu and cards as a page in the browser of the phone or PC that runs the tool (`w` in the menu): buttons instead of typing, listening on 127.0.0.1 only, the address carries a secret |
| `tools/aircraft_session.py` | Runs the cards in order (supply voltage from the status poll, so the recorder uses 2 of the bridge's 6 app connections; `--supply-stream` opens the supply port): prints each instruction, waits for *Enter* or a timer, records the operator's answers to the card's questions, and keeps the capture below running for the whole session. Detects bridge restarts and power cuts by itself and reconnects |
| `tools/aircraft_report.py` | Reads a session folder and writes `report.md` with the results of every card (see the *Evaluated automatically* column) |
| `tools/power_cut_timing.py` | `python tools/power_cut_timing.py <session folder>` prints, per power cut of card T9, the seconds after power-on until hotspot open, station joins (phone or PC), dialed app connection, short writes and errors (`--json` for JSON) |
| `tools/capture_sanitize.py` | `python tools/capture_sanitize.py <session folder> <output folder>` writes a copy safe for the repository: positions moved, waypoint renamed, no log, settings or answers. The first session is kept this way in [`tools/fixtures`](../../tools/fixtures/README.md) |
| `tools/capture_replay.py` | Serves a captured session on the bridge's TCP ports with the original timing, so stock OpenSoar on a phone or PC can be tested against real aircraft data without hardware |
| Long serial replay | Feeds a captured instrument stream into the bridge through the Uno fixture with its original timing; belongs to the MoBench-Uno repository. The current [Uno replay](https://github.com/MomoRC-tech/test-equipment--arduino-uno-esp32/blob/main/docs/manual.md#host-tool) repeats one clip of at most 1,536 bytes per second |

### 2.1 What the session tool captures

| Stream | Source | Completeness |
| --- | --- | --- |
| Zander, FLARM | Own TCP clients on ports 10110 and 2000, alongside OpenSoar | Every byte, laptop receive time |
| Becker, both directions | `/api/monitor` for the radio port, polled every 0.2 s (OpenSoar owns the port; a second client is refused) | Every byte from the first poll after a bridge start, bridge time at about 5 ms; the tool flags a buffer overrun |
| Supply voltage | OpenVario sentences on port 4353, once per second | Every second |
| Bridge log and state | `/api/log` every 2 s (sets the bridge clock), `/api/status` every 5 s, `/api/saved` at the end | Connections, receive errors, heap, Wi-Fi signal, chip temperature, reset reasons |
| Markers | One per prompt and per *Enter*, plus free text (`m <text>`) | Ties actions to bytes |
| Clock sync | At the start of each video, film the large clock the tool shows | Ties the video to the capture |

### 2.2 Session folder

```text
<private folder>/<date>-<time>/
  session.json        firmware, hash, settings, phone and app versions, operator answers
  zander.bin, flarm.bin            raw bytes, replayable as they are
  zander.jsonl, flarm.jsonl        {"t": unix ms, "hex": "..."} per read
  radio.jsonl         {"t", "bridge_ms", "dir": "from"|"to", "hex"}
  supply.jsonl, log.jsonl, status.jsonl, markers.jsonl
  saved.log           the bridge's saved log, read after T9 and at the end
  saved-<ms>.log      an earlier reading of it, kept when a resumed run reads a different one
  report.md           written by aircraft_report.py
  overview.json       field_test.py: what is stored for each card
```

A resumed session, a repeated card and free logging append to the same files; nothing recorded is overwritten. `session.json` settings, `report.md` and `overview.json` are rewritten.

### 2.3 Commands

Standard library only. Tested with Python 3.12.10 on Windows.

Run the session. `--out` must lie outside the repository.

```powershell
python tools/aircraft_session.py --out "<private folder>" --freqs 123.500,124.000 --image bridge.ino.bin
```

| Option | Use |
| --- | --- |
| `--cards T6,T8` | Run some cards only |
| `--resume <session folder>` | Continue a session |
| `--time-scale 0.1` | Shorten the timers for a rehearsal |
| `--cut-wait 180` | Card T9: seconds to wait after each power-on (default 45), scaled by `--time-scale` |
| At any prompt | `m <text>` notes a remark, `clock` shows the sync clock, `skip` leaves the card, Ctrl+C ends the session |

Write the report. Each card reads PASS, FAIL or *check* (a rule the data cannot decide). The app reconnect times come from the bridge's dial lines, so they need OpenSoar's *TCP port* entries ([user manual](../manual/user-manual.md#connect-opensoar)).

```powershell
python tools/aircraft_report.py <session folder>
```

Replay to OpenSoar: add its devices as TCP clients of this PC on the bridge's ports, and let Windows allow the connections.

```powershell
python tools/capture_replay.py <session folder> --card T6 --loop
```

Test the tools without hardware:

```powershell
python -m unittest discover -s tools -p "test_aircraft*.py"
```

---

<a id="preparation"></a>

## 3. 🧰 Preparation

On the bench, in this order:

- [x] Write the three tools of [section 2](#tools) and test the report against synthetic Becker frames from the [driver research](../research/becker-driver.md#protocol-details), including the CRC vector and an `A5` inside the payload.
- [x] Dry run of the whole session on the bench: Zander and FLARM from the [Uno fixture](https://github.com/MomoRC-tech/test-equipment--arduino-uno-esp32/blob/main/docs/manual.md) and USB adapter, radio port on the DE-9 loop, a power cut through the fixture. The report shows every card with plausible results; replay the captured session into OpenSoar with `capture_replay.py`.
- [ ] Aircraft firmware: first session with OTA open, no password (owner, 2026-12-09); lock OTA with its own password before regular service ([open item 4.15](open-items.md#software-and-acceptance)); record the hash in `session.json`.
- [ ] Install the fixed OpenSoar build (7.46.26.2 or later, [open item 4.14](open-items.md#software-and-acceptance)) on the phone; with older builds the radio frames are cut short.
- [ ] Phone set up as in the [user manual](../manual/user-manual.md#join-wifi) (*Stay connected* chosen) with the radio entry on the *Becker AR62xx* driver.
- [ ] Laptop's hotspot profile set to connect automatically, so the capture resumes after a power cut.
- [ ] Power-cut card T9 with the aircraft phone (not a bench phone) on the bench, set up as above: phone recovery differs between phones ([open item 4.18](open-items.md#software-and-acceptance)). If the bridge is already installed, run it at the aircraft before the session.
- [ ] Fuse and F1 holder fitted ([warning above](#scope)).
- [ ] Pick two or three unused frequencies for the radio cards with the owner; pass them as `--freqs`.

At the aircraft, before the first power-on:

- [ ] Installation checks 14 and 16 of the [bring-up](../hardware/wiring.md#bring-up): ground resistance and harness end to end.
- [ ] Phone in its panel mount, laptop on the hotspot, video phone on a stand facing the radio and Zander.

---

<a id="test-cards"></a>

## 4. 🧪 Test cards

Run in this order. *Auto* cards need no input beyond starting them; *guided* cards prompt for one action at a time.

| Card | Mode | Operator | Evaluated automatically | Answers |
| :-: | --- | --- | --- | --- |
| T0 Identity | Guided | Photograph type plates, the radio's power-up screen (CM/CH versions), interface 2 menu (baud, Tandem), Zander and FLARM settings, J1 occupancy; type the values at the prompts | Settings record against the bridge's port settings; mismatch flagged | [Installed equipment 1–3](open-items.md#installed-equipment), [J1](open-items.md#bench-hardware) item 7, [radio configuration](open-items.md#software-and-acceptance) item 2 |
| T1 Startup order | Guided, 3× each | Switch on: bridge first then radio; radio first then bridge; both with the master switch, as the installation allows | Time to bridge reachable, to first bytes per device and to first radio frame; reset reason; supply minimum | Radio status at start ([protocol](open-items.md#software-and-acceptance) item 1), startup behaviour |
| T2 Radio listen | Guided | OpenSoar's radio entry off; tool owns the radio port and sends nothing. 5 min idle, then on prompt: active, standby, swap, volume, squelch, dual watch | Becker frames decoded and CRC-checked; frame IDs, rates and which action produced which frame; unsolicited frames | Whether and when the radio reports its state, frame IDs (item 1) |
| T3 Tool commands | Auto + yes/no | Tool sends paired frames (ID 22) with the active channel from T2 and each `--freqs` standby, 10 s apart; answer *panel shows it?* per frame | Bytes sent, reply frames and their delay, matching against the request | Echo, reply or applied state; standby-only sync of the head; reply delay ([items 1, 11, 16](open-items.md#software-and-acceptance)) |
| T4 Concurrent change | Guided | During a tool command series, turn the standby knob on the prompt | Order of local and remote frames, final state against the panel answer | Concurrent local change (item 1) |
| T5 OpenSoar radio | Guided | Radio entry on; set standby and active from OpenSoar; reconnect the app; toggle phone Wi-Fi | Frames from the app complete (length, CRC); fresh data after reconnect, timed per port | Stock driver on the real radio ([item 3](open-items.md#software-and-acceptance)), radio ownership (item 11), [WP4](roadmap.md#work-packages) |
| T6 Navigation | Auto, 30 min | Aircraft outside with GPS fix; OpenSoar running | NMEA sentence types, rates, gaps and checksum errors; GPS fix time; FLARM `$PFLAU`/`$PFLAE`; receive errors; heap minimum; Wi-Fi signal | [Navigation baseline](open-items.md#installed-equipment) item 8, WP11 FLARM input, replay material |
| T7 Non-interference | Guided | Bridge on/off and Wi-Fi on/off: listen for noise and squelch, read the compass, check that FLARM still warns; one short transmission | Supply dip and any restart during transmit; operator answers per step | Installation check 15, [radio noise](open-items.md#bench-hardware) item 8, [compass](open-items.md#housing) item 4 |
| T8 Wi-Fi path | Auto, 5 min | Phone in the mount, canopy closed, then open | Dropped connections and reconnects per condition, signal strength where the bridge log reports it | [Wi-Fi path](open-items.md#housing) item 5 |
| T9 Power cut | Guided | Master switch off for 5 s during traffic, 3× | Bridge back and fresh data in OpenSoar without *Reconnect*, timed; saved log intact | Recovery in the aircraft |

### 4.1 Pass rules

- Bridge: no unexplained restart, no receive errors, byte counts on the bridge match the captures.
- OpenSoar: fresh data returns by itself after T5 and T9; T3 and T5 frames are complete.
- Radio: the panel shows every commanded standby; the active channel is never changed by a standby command.
- Aircraft: no noise or squelch opening from the bridge, no compass change, FLARM warns as before.
- A failed rule stops that card; continue with the next card unless the failure affects the aircraft.

---

<a id="first-session"></a>

## 5. 🚚 First session: trailer, 2026-12-11

Owner decisions of 2026-12-09 for the first session at the airfield, time budget updated 2026-12-11. The DG200 stays de-rigged in its open trailer: no rigging, no movement, about 1 h at the glider, optionally more.

### 5.1 Session rules

| Topic | Rule |
| --- | --- |
| Firmware | 0.5.47 (0.5.46 level-1 FLARM logging plus the flight-log viewer grouping fix), flashed over the air on the bench bridge on 2026-12-09, with OTA open and no password (owner, 2026-12-09, for convenience; `OTA_OPEN_DEV` stays in for this session). Hash in `session.json`. Fixes can be uploaded over the hotspot at the airfield. Re-lock afterwards ([item 4.15](open-items.md#software-and-acceptance)) |
| Supply | Glider battery through the master switch, with the owner's fuse in the F1 holder ([warning](#scope)). A charged 12 V battery as backup |
| Existing bridge | Disconnect it from its harnesses and supply for the session, settings untouched, and reconnect it afterwards ([existing installation](existing-installation.md), [ADR-03](../design/architecture.md#adr-03)). Both bridges use `10.10.10.10` |
| Connection | Existing harnesses and connectors only, no wiring changes, with Tom present. Installation checks 14 and 16 before the first power-on |
| Trailer | Lid or door open for the whole session, so GPS and Wi-Fi are not shielded |
| Test phone | The Pixel 4a, the bench phone with the tested capture setup, is the primary test phone. The OpenSoar test build from `work26` or `work` with the AR62xx write fix (`de.opensoar.field.testing`, built with `TESTING=y` and `ANDROID_PACKAGE=de.opensoar.field`) is installed on it beforehand; version and commit recorded. No release holds the fix yet ([item 4.14](open-items.md#software-and-acceptance)) |
| Tom's phone (Android 15) | Bonus check only, never a dependency: if its setup fails, skip it. Only with Tom's okay. The same test build installs as `de.opensoar.field.testing` beside his `de.opensoar`; both show the name OpenSoar in the launcher, so tell them apart by the version in the app's About page (7.46.26.t20). It keeps its own package and data folder on Android 11 and newer, so his profile, devices and flights stay untouched. His own app stays closed during the test; afterwards uninstall the test build or leave it, as Tom prefers, and forget the bridge hotspot |
| Other phones | Neither the Pixel 4a nor Tom's phone has a SIM, so no mobile data competes with the bridge hotspot; choose *Stay connected* at the no-internet prompt. The owner's Pixel 6a runs the session program in Termux and joins the bridge hotspot with mobile data off (owner, 2026-12-11; with it on, the program got no answer from the bridge). OpenSoar runs on the Pixel 4a or Tom's phone, one of them at a time. The laptop is the fallback; any video is filmed with another camera |
| Transmission | T7 tower radio check only after Tom confirms that the radio antenna is connected; otherwise T7 runs without the transmission. Transmitting without an antenna can damage the radio |
| Other gliders | Not powered: in trailers their FLARMs and radios add nothing |

### 5.2 Card order

Core, about 52 min plus buffer. Times are estimates, not rehearsed.

| Minute | Card | For this session |
| :-: | --- | --- |
| 0–15 | Setup: harness, checks 14 and 16, fuse, laptop and Pixel 4a on the hotspot, video phone facing the panel | — |
| 15–22 | T0 Identity | Photos first, then type the values |
| 22–27 | T2 Radio listen | Idle wait 2 min (`--time-scale 0.4`); panel changes of active, standby and swap |
| 27–30 | T3 Tool commands | Standby only; active changes are covered by T2 and T5 |
| 30–36 | T5 OpenSoar radio | Pixel 4a; standby and active from the app. With the radio entry on, first change the standby frequency **on the radio**, and again after any reconnect, so the app can learn both (S323). Write down the radio's active frequency first and check the panel after **every** app command; if it changed, set it back on the radio. The app sends 0 MHz for the frequency not set (S322) |
| 36–42 | T7 Non-interference | Tower radio check, see [rules](#first-session) |
| 42–52 | T6 Navigation | Answer whether there was a GPS fix; 5 min if late |

Optional, in this order:

| Card | Time | For this session |
| --- | :-: | --- |
| T4 Concurrent change | 2 min | — |
| T1 Startup order | 8 min | Master-switch order as the installation allows |
| T9 Power cut | 12 min | `--cut-wait 180` |
| Tom's phone: T5 and navigation | 10 min | Only with Tom's okay |

T8 is skipped: trailer walls distort the Wi-Fi path. **Running late:** keep the T0 photos, T2, T3 and T5, which need the real radio.

**Menu and browser page** (`tools/field_test.py`, `tools/field_web.py`):

| Function | Behaviour |
| --- | --- |
| Browser page (`w`) | Buttons instead of typing, instructions and checks for each step, card overview with a log check mark (recorded and stored, missing, not started) |
| After each card | Report written, session copied to `Download/paterzell-sessions` (Termux), warning if the copy fails or data is missing |
| Just log (`l`) | Records until finished, sends nothing, leaves the radio to OpenSoar; copied every 5 minutes |
| Continue, repeat | Continue offers the unfinished core cards; any card can be repeated. The latest operator answer counts; an unfinished card cannot report PASS |
| Radio safety | Skip or Stop is honoured before the next command; T3 ends if ACTIVE changed; the T7 transmission can be left out alone |

Phone requirements (Pixel 6a, set up 2026-12-11): Termux 0.118.3 from F-Droid, Python 3.14.10 (`pkg install python`), `termux-setup-storage`, the `tools` files in `~/paterzell/tools`, mobile data off, Chrome. Laptop: Python 3.12, standard library only.

Run it from the menu: double-click `tools/field-test.cmd`, choose 1 to practise, 2 to check the connection, 3 for the core cards. After each card the program takes optional findings, which the report lists under that card. After an interruption, 4 shows which cards finished and offers the open core cards. The commands below do the same by hand. Pick the unused standby frequencies with Tom on site; the values below are placeholders. Each run of these commands starts with the sync clock; the menu and the browser page leave it out, as this session is not filmed (owner, 2026-12-11).

```powershell
python tools/aircraft_session.py --out "<private folder>" --image bridge.ino.bin --cards T0,T2 --time-scale 0.4
python tools/aircraft_session.py --resume "<session folder>" --freqs 123.500,124.000 --cards T3,T5,T7
python tools/aircraft_session.py --resume "<session folder>" --cards T6 --time-scale 0.33
python tools/aircraft_session.py --resume "<session folder>" --freqs 123.500,124.000 --cards T4,T1,T9 --cut-wait 180
python tools/aircraft_report.py "<session folder>"
```

The fourth line is the optional cards.

If the Pixel 4a captures cleanly, the session is a success even if Tom's phone is skipped.

### 5.3 Kit

**Bridge and harness**

- [ ] Bridge with the aircraft firmware, fuse in the F1 holder, spare fuses
- [ ] Female DE-9 instrument plug with harness, soldered beforehand (see the [harness guide PDF](../../output/pdf/glider-harness-de9-guide.pdf))
- [ ] XT30 female power lead with inline fuse holder
- [ ] Existing bridge's connectors labelled before unplugging: marker and masking tape
- [ ] 12 V backup battery with leads, and its charger

**Soldering kit for fixes on site**

- [ ] Temperature-controlled soldering iron or a battery iron, solder, flux, desoldering braid
- [ ] Heat-shrink, lighter or heat gun, wire stripper, cutters, cable ties
- [ ] Spare DE-9 solder-cup plug and XT30 connectors

**Tools and clothing**

- [ ] Multimeter for checks 14 and 16; small screwdrivers; headlamp
- [ ] Warm clothes (open trailer in December)

**Laptop and phones**

- [ ] Laptop with charger, repository at current `main`, Python 3.12, private session folder
- [ ] Pixel 4a with the test build, USB-C cable and power bank
- [ ] Video phone with stand, for the clock sync and the T0 photos
- [ ] Test APK (`de.opensoar.field.testing`) and a USB-C cable for Tom's phone

**Documents**

- [ ] This page and the harness guide, offline on the phone or printed

### 5.4 Preparation before the session

**Day before (bench)**

- [ ] Fuse and F1 holder fitted and checked
- [ ] Harness DE-9 plug soldered and checked against [wiring bring-up check 16](../hardware/wiring.md#bring-up) on the bench breakout
- [x] Firmware 0.5.47 with OTA open on the bench bridge: image SHA-256 begins `135127249a2f` (S321). Copy that `bridge.ino.bin` to the session laptop for `--image`
- [x] OpenSoar test build (`de.opensoar.field.testing`) installed on the Pixel 4a, version and commit recorded (S317, S320)
- [ ] Pixel 4a set up: devices as *TCP port* entries ([user manual](../manual/user-manual.md#connect-opensoar)) 10110 Zander `Zander / SDI`, 2000 `FLARM`, 4352 `AR62xx`, 4353 `OpenVario`; *Stay connected*, mobile data off, screen timeout 30 min, battery full, flight log viewer link saved
- [ ] Laptop hotspot profile set to connect automatically
- [ ] Rehearsal of the card order in [section 5.2](#first-session) with `--time-scale 0.1` and the Pixel 4a
- [ ] Private session folder created outside the repository

**Arrange with Tom**

- [ ] Time slot, trailer lid or door open, glider battery charged
- [ ] His okay to disconnect the old bridge and to install the test app on his phone
- [ ] Confirmation whether the radio antenna is connected
- [ ] Tower contact, time and aircraft call sign for the radio check
- [ ] Two unused standby frequencies

**Evening before**

- [ ] Charge laptop, phones, power banks and the 12 V backup battery
- [ ] `git pull`, then `python -m unittest discover -s tools -p "test_aircraft*.py"`
- [ ] Save this page offline or print it
- [ ] After the session: return the Pixel 4a to the standard settings (`baseline apply`, home network auto-join on); held until then at 30 min screen timeout and auto-join off

---

<a id="after"></a>

## 6. 📤 After the session

- [ ] Run `aircraft_report.py` on the session folder; copy the captures to the private archive.
- [ ] Record the findings as new entries in [sources](../research/sources.md), with redacted excerpts; update the answered rows in [open items](open-items.md) and the [Becker driver](../research/becker-driver.md) protocol tables.
- [ ] Send the OpenSoar maintainers a short note on how the radio answers, with a T2/T3 excerpt, for the acknowledge handling in the AR62xx driver ([OpenSoaring/OpenSoar#62](https://github.com/OpenSoaring/OpenSoar/pull/62)).
- [x] Replay set: the long run of 2026-12-11 (T0, T2, LOG) is kept in [`tools/fixtures`](../../tools/fixtures/README.md), sanitized with `capture_sanitize.py` (S325). Add T3, T5 and T6 the same way after their runs; the raw folders stay private.

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
