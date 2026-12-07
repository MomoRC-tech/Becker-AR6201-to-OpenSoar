<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# ⏸️ Bluetooth mode (parked)

Where the Bluetooth work stopped, what is left to finish it, and how to pick it up again.

> [!NOTE]
> **Status:** parked by the owner on 2026-12-07. Work continues on the Wi-Fi bridge. Everything from the Bluetooth work is frozen in the release [`bluetooth-parked`](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/releases/tag/bluetooth-parked); links marked 🧊 point into it.

<a href="#goal"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-bluetooth-parked-1-dark.svg"><img src="../images/nav/menu-project-bluetooth-parked-1.svg" alt="1 · Goal" height="30"></picture></a> <a href="#state"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-bluetooth-parked-2-dark.svg"><img src="../images/nav/menu-project-bluetooth-parked-2.svg" alt="2 · Where it stopped" height="30"></picture></a> <a href="#plan"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-bluetooth-parked-3-dark.svg"><img src="../images/nav/menu-project-bluetooth-parked-3.svg" alt="3 · Plan to finish" height="30"></picture></a> <a href="#resume"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-project-bluetooth-parked-4-dark.svg"><img src="../images/nav/menu-project-bluetooth-parked-4.svg" alt="4 · How to resume" height="30"></picture></a> <!-- page-menu -->

Related: 🗺️ [Roadmap](roadmap.md) · 🧊 [Roadmap as parked](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/bluetooth-parked/docs/project/roadmap.md#bluetooth-decision)

---

<a id="goal"></a>

## 1. 🎯 Goal

- Same bridge, second data link: in Bluetooth mode Wi-Fi is off and OpenSoar gets the data over Bluetooth.
- Reason: lower current at 12 V. First spot check: about 40 mA over BLE against about 79 mA in the hotspot (BLE only, before option B).
- Stock OpenSoar, no app change.

---

<a id="state"></a>

## 2. 📍 Where it stopped

> [!TIP]
> **Selected before parking:** option B on the original ESP32, one radio per boot, update-loader flash layout. 🧊 [ADR-08](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/bluetooth-parked/docs/design/architecture.md#adr-08)

| Topic | Result |
| --- | --- |
| Two BLE identities to one phone (NAV and RADIO) | ❌ Failed on the original ESP32 and on the ESP32-C6: the controller refuses a second link from the same phone |
| Option B: NAV over BLE (Nordic UART), RADIO over Classic SPP, one Bluedroid host | ✅ Stock OpenSoar receives both streams at once; both links come back after a drop |
| Test image B.7: 30 s Wi-Fi window after power-on, then a restart into a Bluetooth-only boot | ✅ 16 of 16 resets recovered by themselves, no crash. Links back 33–63 s after a power-on, 5–7 s after a software restart. Lowest free heap 59 kB |
| Bluetooth and Wi-Fi in the same boot | ❌ Classic page timeouts, OTA fails, free heap down to 8 kB, start-up crashes in 3 of 10 |
| Size | Bridge 0.5.31 with Bluedroid BLE and Classic: 99.6 % of today's app slot, IRAM 91.9 %: needs a new flash layout |
| ESP32-C6 (version 2 board) | Gate failed; adapter CAD done; board on hand. Only useful for option D |
| Option D: one BLE link carrying both streams | Needs an OpenSoar change (about 100–150 lines); possible later route |

Evidence: 🧊 [sources](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/bluetooth-parked/docs/research/sources.md): S165–S166, S210, S216–S218, S248, S250–S251, S256–S260, S262–S264, S267–S276. Board and option comparison: 🧊 [Bluetooth board](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/bluetooth-parked/docs/research/bluetooth-board.md#options).

---

<a id="plan"></a>

## 3. 🧭 Plan to finish

Stages of 🧊 [Bluetooth mode](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/bluetooth-parked/docs/project/roadmap.md#bluetooth-decision), in order:

| # | Step | Done when |
| :-: | --- | --- |
| 1 | **Flash layout.** About 1 MB Wi-Fi update loader, about 2.5 MB bridge slot, LittleFS and crash dump in the rest of 4 MB. Switch into the loader and back, loader self-update, rollback, USB recovery. Owner decides the sizes; one USB flash with BOOT | Layout on the bench, OTA into the bridge slot and back |
| 2 | **Mode setting.** "Data link: Wi-Fi / Bluetooth" on the settings page; saving restarts into the mode | Switching both ways without flashing |
| 3 | **Start window.** 30 s after a power-on, then restart into Bluetooth (RTC flag, as B.7). Owner decides: stays open while a device is on the hotspot? | Upload in the window, also near the deadline and interrupted |
| 4 | **Bluetooth boot.** NAV and RADIO with real data, Wi-Fi never started; NAV subscribe check | OpenSoar shows GPS, traffic, Zander and voltage; radio loop byte-exact |
| 5 | **Self-healing per mode.** Heartbeat, bounded restart, fall back to Wi-Fi after repeated start failures | Faults recover by themselves |
| 6 | **Pages.** Settings, status and log in both modes; four new screenshots | Screenshots committed |
| R | **RAM baseline** with the RAM trim (web log in RTC slow memory) | Free heap in a Bluetooth boot above the 16 kB guard |
| 1b, 2, 3 | Reconnect cases, one-hour wired run with both feeds and the radio loop, energy check | Exit checks in the parked roadmap |
| 4 | **Adoption.** User manual for both modes; owner approves | Release |

---

<a id="resume"></a>

## 4. ▶️ How to resume

- [ ] Read this page, then 🧊 [ADR-08](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/blob/bluetooth-parked/docs/design/architecture.md#adr-08) and the parked roadmap sections 3.1 and 4.
- [ ] Bring the parked files back onto `main` (no branch): `git checkout bluetooth-parked -- <paths>` for the files below, then merge the parked text back into the pages listed under *Pages*.
- [ ] Use new S-numbers above the highest on `main` and in the tag; the removed Bluetooth entries keep their numbers.
- [ ] Start with step 1 of the [plan](#plan).

| Kind | In the tag |
| --- | --- |
| Test sketches | `firmware/ble_classic_test` (option B, B.7), `firmware/ble_two_id_test`, `firmware/ble_addr_test` |
| PC tools | `tools/ble_probe.py` (BLE client checks with the PC stick), `tools/ble_classic_reset_test.py` (reset test) |
| CAD | `cad/housing/c6-adapter`, `cad/housing/housing-body-v2`, `cad/reference/waveshare-esp32-c6-dev-kit-n8` |
| Pages | `docs/research/bluetooth-board.md`; Bluetooth sections of the roadmap, architecture (ADR-08), open items (16), requirements (R21, board rating), modules, wiring, housing, bridge-firmware research, sources |

| Requirement | Value |
| --- | --- |
| Toolchain | arduino-cli 1.6.0, esp32 core 3.3.13 (stay on 3.x: BluetoothSerial is deprecated in 4.0) |
| Build | FQBN `esp32:esp32:esp32:PartitionScheme=min_spiffs,CPUFreq=160` until the new layout |
| Bench | Assembled bridge on USB, Pixel 4a with stock OpenSoar (one BLE and one Classic entry), TP-Link Bluetooth 6.0 USB stick with Python 3.12 and bleak 3.1.0 |
| Upload | `OTAMODE` on USB serial → hotspot → `espota.py`; no OTA while Bluetooth runs |
| Fusion | Cloud design `Housing body - prototype v2` holds the C6 adapter (last recorded version on `main`: S266) |

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
