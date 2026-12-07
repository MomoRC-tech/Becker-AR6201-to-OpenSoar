<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🔵 Bluetooth board

Which ESP32 board can carry the NAV and RADIO Bluetooth links to one phone, and how to prove it on the bench.

> [!NOTE]
> **Status:** two BLE identities to one phone failed on the original ESP32 (S257) and the Waveshare ESP32-C6-DEV-KIT-N8 (S267, S269, S270). Option B on the original ESP32 is selected ([ADR-08](../design/architecture.md#adr-08)); the board search is parked. The C6 dev board and an ESP32-C6-Zero (C6FH4) stay on hand for a later option D. Work continues in [Bluetooth mode](../project/roadmap.md#bluetooth-decision).

<a href="#problem"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-research-bluetooth-board-1-dark.svg"><img src="../images/nav/menu-research-bluetooth-board-1.svg" alt="1 · Why the current ESP32 is not enough" height="30"></picture></a> <a href="#options"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-research-bluetooth-board-2-dark.svg"><img src="../images/nav/menu-research-bluetooth-board-2.svg" alt="2 · Options" height="30"></picture></a> <a href="#requirements"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-research-bluetooth-board-3-dark.svg"><img src="../images/nav/menu-research-bluetooth-board-3.svg" alt="3 · Board requirements" height="30"></picture></a> <a href="#chips"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-research-bluetooth-board-4-dark.svg"><img src="../images/nav/menu-research-bluetooth-board-4.svg" alt="4 · Chips" height="30"></picture></a> <a href="#candidates"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-research-bluetooth-board-5-dark.svg"><img src="../images/nav/menu-research-bluetooth-board-5.svg" alt="5 · Boards against the requirements" height="30"></picture></a> <a href="#bench-test"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-research-bluetooth-board-6-dark.svg"><img src="../images/nav/menu-research-bluetooth-board-6.svg" alt="6 · Bench test before any housing work" height="30"></picture></a> <!-- page-menu -->

Related: 📶 [Bridge firmware research](bridge-firmware.md#ble-all-data) · 🧱 [Modules and parts](../hardware/modules.md) · 📚 [Sources](sources.md)

---

<a id="problem"></a>

## 1. 🎯 Why the current ESP32 is not enough

| Fact | Consequence | Source |
| --- | --- | --- |
| Stock OpenSoar runs one driver per Bluetooth device and clears a second entry with the same address | NAV (Zander, FLARM, voltage) and RADIO (Becker) need two devices with **different addresses** | S248 |
| A random static address reconnects after a phone reboot only when bonded | RADIO is bonded; NAV uses the public address | S251 |
| On the original ESP32, the second link fails (HCI 0x3E) until the phone changes its own address every 8–15 min | The controller ignores a second connection from a phone it is already connected to; firmware cannot fix this | S257 |
| The ESP32-C6 behaves the same with two advertising sets; the second link came up after the phone's address change in two tries and stayed down for 25 min to over 2 h in three; two links from two different clients work | The link layer checks only the phone, not which identity it connects to; with a bond it probably compares the phone's identity, so an address change no longer helps (inference); the host software and a newer phone do not change this | S267, S268, S269, S270 |
| Bluetooth costs RAM: IRAM 91.5 % used, 8-bit heap minimum 5 kB in network mode | Any solution must leave more RAM than today | S250, S255 |
| Bluetooth mode draws about 40 mA at 12 V against about 79 mA in the hotspot | The energy saving is the reason for Bluetooth mode | S256 |

---

<a id="options"></a>

## 2. 🔀 Options

| Option | Hardware | Assessment |
| --- | --- | --- |
| A. Two BLE identities on the current ESP32 | None | ❌ Failed (S257) |
| **B. NAV over BLE, RADIO over Classic Bluetooth (one Bluedroid host) on the current ESP32** | None | ✅ **Selected** ([ADR-08](../design/architecture.md#adr-08)). Works on the bench with the test image (S272): stock OpenSoar receives both streams at once and both links return after a drop. After a bridge restart OpenSoar did not subscribe to NAV (S272); with a bridge-side check both links return by themselves about 2 min after each restart, once the Wi-Fi window closes (S274). Costs: the bridge image with Bluetooth fills 99.6 % of the current app slot (S275); Bluetooth must start before Wi-Fi; no OTA while Bluetooth runs (an update mode without Bluetooth works, S274); free heap down to 8 kB during the Wi-Fi window; Bluedroid crashes at start-up in 3 of 10 resets, recovered by restart (S274); with one radio per boot 16 of 16 resets recovered without a crash, links back 5–7 s after a software restart and 33–63 s after a power-on, lowest heap 59 kB (S276); BluetoothSerial is deprecated in arduino-esp32 4.0. Classic alone overflowed static RAM on 0.5.8 (S166). Not possible on S3 or C6 (BLE only) |
| C. NAV over BLE, RADIO over Wi-Fi | None | Wi-Fi stays on: no energy saving, and the phone's mobile internet conflict remains |
| D. One BLE link carrying both streams | None | Needs an OpenSoar change (S271): a BLE channel setting per device entry, about 100–150 lines in about nine files, drivers unchanged; the same code is in XCSoar, which takes outside pull requests. Works on the C6 with one identity |
| E. Second BLE module for RADIO | Extra part | No spare UART pair on the current ESP32; wiring the module straight to the radio bypasses the bridge's frame checks; second firmware |
| F. Bluetooth 5 board with two advertising sets | New board | ❌ On the ESP32-C6 the second link to one phone is not bounded (S267, S269, S270); RADIO pairing works (S270). S3 unverified. A link layer that checks both identities, such as Zephyr's, avoids the wait (S268, S269) |
| G. Phone app forwards BLE to a local TCP port | None | Stock OpenSoar reads TCP; a used workaround (S273). Needs a second app running on the phone |

> [!TIP]
> **Selected:** option B on the original ESP32 with an update-loader flash layout and one radio per boot ([ADR-08](../design/architecture.md#adr-08)). Option D stays a possible later route; on Espressif chips option F costs a wait for the phone's address change.

---

<a id="requirements"></a>

## 3. 📋 Board requirements

**Must have**

| Requirement | Value |
| --- | --- |
| Bluetooth | Bluetooth 5 LE, two connectable advertising sets at once |
| Wi-Fi | 2.4 GHz on the same chip (Wi-Fi mode, start window, OTA) |
| UARTs | 3: Zander RX, FLARM RX, Becker RX and TX |
| Pins | 5 usable: 4 UART pins and 1 analog pin that works with Wi-Fi on; no strapping, USB, JTAG, flash or PSRAM pins without owner exception |
| Becker TX | Does not pull the MAX490 input low while the ESP32 is in reset ([bench step 5](../hardware/wiring.md#bring-up)) |
| Logic and supply | 3.3 V I/O; 3V3 pin feeds both RS-232 modules; 5 V input from the UBEC |
| Flash | At least 4 MB (Bluetooth build 1.42 MB in a 1.97 MB slot, S250); 8 MB preferred |
| Temperature | At least 65 °C ambient; 85 °C preferred ([R21](../design/requirements.md#requirements)) |
| Recovery | A USB port and reachable BOOT and reset buttons; native USB is enough |
| Software | arduino-esp32 3.3.x with NimBLE-Arduino 2.5.2; runs at 80 or 160 MHz |
| Antenna | Any type, with a non-metal path to the phone |

**Should have:** PSRAM or more free internal RAM than today · published pinout and dimensions · small enough for the housing (inside about 87 × 60 × 20 mm) · no battery charger or other always-on extras · in production, two boards (bench and spare).

**Not required:** header pins, a separate USB-UART chip, an on-board antenna, Classic Bluetooth.

---

<a id="chips"></a>

## 4. 🧠 Chips

| Chip | Bluetooth | UARTs | Internal RAM | PSRAM | Fit |
| --- | --- | --- | --- | --- | --- |
| ESP32 (current) | 4.2 and Classic; no extended advertising | 3 | 520 kB, 64 kB set aside when Bluetooth is on | Optional | ❌ Fails two links |
| **ESP32-S3** | 5 LE only, multiple advertising sets | 3 | 512 kB, one shared code/data pool | Optional: R2 parts 85 °C, R8/R16V parts 65 °C | ✅ First choice |
| ESP32-C6 | 5.3 LE only | 2 + 1 low-power UART on fixed GPIO4/5 (strapping/JTAG pins, 16-byte FIFO) | 512 kB | None | ⚠️ Candidate if the low-power UART passes, or with a UART expander |
| ESP32-C3 | 5 LE | 2 | 400 kB | None | ❌ Too few UARTs |
| ESP32-H2 | 5 LE | 2 | — | None | ❌ No Wi-Fi |

- **Controller:** the S3 runs the ESP32-C3 controller code, on which Espressif verified two identities from one phone (S258). The C6 is a supported target of the same example.
- **Stack:** NimBLE-Arduino 2.5.2 supports up to 4 advertising sets on C3, S3 and H2, each with its own address and legacy advertising packets; its documentation does not list the C6. Bluedroid is not needed. NimBLE keys bonds by phone address, so only RADIO bonds (S258).
- **RAM:** Espressif's example figures (not bridge builds) leave about 201 / 267 / 370 kB free with BLE on ESP32 / S3 / C6, and 140 / 189 / 259 kB with Wi-Fi and BLE together. Arduino puts Wi-Fi buffers and allocations above 4 kB in PSRAM when present (S258, S260).
- **Power:** in Espressif's Wi-Fi modem-sleep example at 160 MHz the C6 draws 27.1 mA against 38.7 mA on the S3; not a bridge measurement (S260).

---

<a id="candidates"></a>

## 5. 🧾 Boards against the requirements

✅ meets · ⚠️ meets with a limit or still to be checked · ❌ fails · ❓ not documented. Every board must also pass the Becker TX reset check and the analog-pin check on the bench.

| Board | Two BLE links | 3 UARTs | 5 V input | Flash | Rating (85 °C preferred) | USB recovery | RAM | Size (mm) | No extras | In production | Result |
| --- | :-: | :-: | --- | --- | --- | :-: | --- | --- | :-: | :-: | --- |
| AZ-Delivery ESP32 DevKitC V4 (today) | ❌ S257 | ✅ | ✅ 5V pin | ✅ 4 MB | — | ✅ | ⚠️ tight | 48.5 × 28.5 | ✅ | ✅ | ❌ Fails two links |
| **Waveshare ESP32-S3-Zero** (SKU 25081, 25517 with pins) | ✅ S3 | ✅ | ⚠️ pad 3.7–6 V, shares USB VBUS | ⚠️ 4 MB | ✅ 85 °C (chip) | ✅ native | ✅ 2 MB PSRAM | ✅ 23.5 × 18 | ✅ | ✅ | ✅ **Meets all** |
| Espressif ESP32-S3-DevKitC-1-N16R8 | ✅ S3 | ✅ | ✅ 5V pin | ✅ 16 MB | ⚠️ 65 °C | ✅ native + USB-UART | ✅ 8 MB PSRAM | ⚠️ 62.7 × 25.4 | ✅ | ✅ | ✅ Meets all |
| DevKitC-1 copy with WROOM-1-N8R2 / N16R2 (e.g. YD-ESP32-S3) | ✅ S3 | ✅ | ✅ 5V pin | ✅ 8–16 MB | ✅ 85 °C (module) | ✅ | ✅ 2 MB PSRAM | ⚠️ DevKitC size | ✅ | ⚠️ copies vary | ✅ Meets all; check the delivered board |
| Espressif ESP32-S3-DevKitC-1-N8 / -N8R2 / -N16 | ✅ S3 | ✅ | ✅ 5V pin | ✅ 8–16 MB | ✅ 85 °C (module) | ✅ | ⚠️ PSRAM only on N8R2 | ⚠️ 62.7 × 25.4 | ✅ | ❌ obsolete | ❌ Not available |
| Seeed XIAO ESP32S3 | ✅ S3 | ✅ | ⚠️ 5V pad | ✅ 8 MB | ⚠️ −20 to 65 °C | ✅ native | ✅ 8 MB PSRAM | ✅ 21 × 17.8 | ✅ | ✅ | ✅ Meets all; external antenna |
| Adafruit ESP32-S3 Feather 5477 | ✅ S3 | ✅ | ❌ no 5 V input documented | ✅ 4 MB | ❓ | ✅ native | ✅ 2 MB PSRAM | ✅ 52.3 × 22.7 | ❌ charger | ✅ | ❌ No 5 V input |
| Olimex ESP32-S3-DevKit-Lipo | ✅ S3 | ✅ | ❓ | ✅ 8 MB | ⚠️ 65 °C | ✅ | ✅ 8 MB PSRAM | ❓ | ❌ charger | ✅ | ⚠️ Charger, no benefit |
| Espressif ESP32-C6-DevKitC-1-N8 | ⚠️ C6, NimBLE-Arduino docs silent | ⚠️ 2 + low-power UART | ✅ 5V pin | ✅ 8 MB | ✅ 85 °C (module) | ✅ native + USB-UART | ⚠️ no PSRAM, more free RAM | ⚠️ 52 × 25 | ✅ | ✅ | ⚠️ Low-power UART and NimBLE to prove |
| Waveshare ESP32-C6-Zero (FH8) | ⚠️ as above | ⚠️ as above | ⚠️ 5V pad | ✅ 8 MB | ❓ | ✅ native | ⚠️ as above | ✅ 23.5 × 18 | ✅ | ✅ | ⚠️ As C6-DevKitC |
| Waveshare ESP32-C6-Zero-B (SKU 34981, 34919 with pins) | ⚠️ as above | ⚠️ as above | ✅ 5–36 V buck | ✅ 8 MB | ❓ | ✅ native | ⚠️ as above | ✅ 25 × 18 | ✅ | ✅ | ⚠️ As C6-DevKitC; UBEC stays for the MAX490 |

Sources: S258, S259, S260; current board S40, S250, S255, S257. The LOLIN S3 Mini could not be checked (page not reachable).

> [!TIP]
> **Selected:** the original ESP32 stays the board ([ADR-08](../design/architecture.md#adr-08)). Parked for a later option D: Waveshare ESP32-C6-DEV-KIT-N8 (ESP32-C6-WROOM-1-N8, DevKitC-1 pinout, 55 × 25.4 mm) and a Waveshare ESP32-C6-Zero with the C6FH4 chip (4 MB flash), both on hand. On the C6 the second link to one phone is not reliable (S270).

- **Housing:** every board needs a new ESP32 holder; DevKitC-size boards are about 15 mm longer than today's. The housing stays unchanged until a board passes the bench test.
- **Zero boards:** with USB plugged in while the UBEC feeds the 5V pad, both sources drive one line. Either never plug in USB while 12 V is on, or add a Schottky diode in the UBEC feed (circuit decision for the owner).

---

<a id="bench-test"></a>

## 6. 🧪 Bench test before any housing work

Test image on the chosen dev board, flashed over USB (the current firmware cannot update an S3 or C6 over the air). Keep the radio and aircraft equipment disconnected.

`tools/ble_probe.py` repeats the link checks from the PC without the phone (`scan`, `stream`, `rounds`, `drop`, `cmd`; see its header). The PC is a second client, not acceptance. Tested with Windows 11, a TP-Link Bluetooth 6.0 USB adapter (driver 20.11.3040.3001), Python 3.12.10 and bleak 3.1.0 (S267).

- [ ] **Image:** NimBLE-Arduino 2.5.2 with `CONFIG_BT_NIMBLE_EXT_ADV` and 2 advertising sets; set 0 NAV on the public address, set 1 RADIO on the bonded static random address; both connectable, legacy advertising packets, advertising at the same time.
- [ ] **Two links:** Pixel 4a, stock OpenSoar devices A and B: both connect within 30 s in both orders, 10 rounds each, without HCI 0x3E runs. Not passed on the C6 (S267, S269, S270). RADIO pairing: accept both Android prompts (S270).
- [ ] **Reconnect:** each link reconnects by itself while the other keeps streaming; traffic stays separate; the RADIO bond survives a phone reboot.
- [ ] **RAM:** lowest free internal heap and largest block with both links streaming and in the Wi-Fi start window; compare with the current ESP32 ([RAM in Bluetooth mode](../project/roadmap.md#ble-ram)).
- [ ] **Serial:** all three UARTs at once at the installed baud rates; on a C6, the low-power UART during flash writes and radio activity.
- [ ] **Pins:** Becker TX idles high with the ESP32 in reset; the analog pin reads with Wi-Fi on.
- [ ] **Current:** whole-bridge input current at 12 V at 80 and 160 MHz ([energy check](../project/roadmap.md#ble-energy)).

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
