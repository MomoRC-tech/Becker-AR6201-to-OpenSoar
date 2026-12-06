<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/top-home-dark.svg"><img src="../../docs/images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/top-use-dark.svg"><img src="../../docs/images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/top-build-dark.svg"><img src="../../docs/images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/top-fw-on-dark.svg"><img src="../../docs/images/nav/top-fw-on.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/top-project-dark.svg"><img src="../../docs/images/nav/top-project.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🔌 Uno bench feed and power cut

Bench fixture for [issue #2](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/2) and [WP6 phone acceptance](../../docs/project/roadmap.md#firmware-plan). The current setup forwards PC-selected bytes to one bridge RS-232 input at 19,200 baud, 8N1.

> [!NOTE]
> **Status:** in use for the bench serial checks of the [firmware plan](../../docs/project/roadmap.md#firmware-plan).

<a href="#bench-equipment"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/menu-firmware-uno_bench-README-1-dark.svg"><img src="../../docs/images/nav/menu-firmware-uno_bench-README-1.svg" alt="1 · Bench equipment" height="30"></picture></a> <a href="#feed-only-setup"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/menu-firmware-uno_bench-README-2-dark.svg"><img src="../../docs/images/nav/menu-firmware-uno_bench-README-2.svg" alt="2 · Feed-only setup" height="30"></picture></a> <a href="#optional-relay"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/menu-firmware-uno_bench-README-3-dark.svg"><img src="../../docs/images/nav/menu-firmware-uno_bench-README-3.svg" alt="3 · Optional relay" height="30"></picture></a> <a href="#boot-pin"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/menu-firmware-uno_bench-README-4-dark.svg"><img src="../../docs/images/nav/menu-firmware-uno_bench-README-4.svg" alt="4 · Bridge BOOT pin" height="30"></picture></a> <a href="#usb-protocol"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/menu-firmware-uno_bench-README-5-dark.svg"><img src="../../docs/images/nav/menu-firmware-uno_bench-README-5.svg" alt="5 · USB protocol" height="30"></picture></a> <!-- page-menu -->

<a id="bench-equipment"></a>

## 1. 🧰 Bench equipment

| Source | PC test option |
| --- | --- |
| USB–RS-232 adapter | Raw serial via `--feed` |
| Arduino Uno and MAX3232 | Framed serial via `--uno-feed`. The verified D9 feed is wired to Zander on DE-9 pin 1 ([S214](../../docs/research/sources.md#source-register)) |

The harness accepts two raw feeds or one framed Uno feed paired with a raw feed on the other input. The relay is prepared for later use and remains uninstalled.

---

<a id="feed-only-setup"></a>

## 2. 🔌 Feed-only setup

With the Uno unplugged, remove the RESET-to-GND jumper and move the MAX3232 **TTL input** lead from **D0 to D9**. Leave D8 and D7 open. Keep the existing [MAX3232 power and DE-9 connections](../../docs/hardware/wiring.md#bus-test).

Use the Uno target (`arduino:avr:uno`), AltSoftSerial 1.4, and Python with `pyserial`. Install AltSoftSerial from Arduino Library Manager or use a local copy of the [1.4 release](https://github.com/PaulStoffregen/AltSoftSerial/tree/1.4). Reconnect the Uno and use its USB port in the upload command.

```powershell
arduino-cli compile --upload --port COM4 --fqbn arduino:avr:uno firmware/uno_bench
```

Only one program opens the Uno COM port. For a byte-exact wired check, select the corresponding DE-9 input. This example uses the verified Zander connection and the bridge’s hotspot address.

```powershell
python tools/bridge_acceptance_test.py 10.10.10.10 --uno-feed COM4 --input zander --baseline
```

The replay command sends a synthetic NMEA clip once per second until Ctrl+C. Use a file of up to 1,536 bytes with valid checksums and CR/LF line endings.

```powershell
python tools/uno_bench.py COM4 --replay clip.nmea
```

---

<a id="optional-relay"></a>

## 3. 🔁 Optional relay

The sketch also supports a five-second power cut. Leave the relay disconnected in the feed-only setup. Before adding it, confirm the module, trigger polarity, and wiring. The sketch defaults to active high. Verify the relay input stays inactive when D7 is high-impedance, including while the Uno boots or is unplugged.

| Connection | Wiring |
| --- | --- |
| D7 and Uno GND | To the relay module’s logic input and ground |
| Fused bench +12 V | To relay COM, then NC to XT30 +. Run the supply return straight through to XT30 − |

Use a relay module with a driver and flyback protection and suitable DC contacts. Keep the bridge USB unplugged. See the [bridge power path](../../docs/hardware/power.md#supply).

```powershell
python tools/uno_bench.py COM4 --replay clip.nmea --cycle-after 15
python tools/uno_bench.py COM4 --cycle
```

Confirm the off and on states independently at the bridge’s 5 V rail with RS-232 connected. The replies report the Uno’s GPIO commands. Use the [phone acceptance checklist](../../docs/project/open-items.md#software-and-acceptance) to record socket reconnection and fresh data separately.

---

<a id="boot-pin"></a>

## 4. 🥾 Bridge BOOT pin

Lets an agent flash the bridge over USB without someone holding BOOT: the bridge board resets from the USB adapter but has no auto-download circuit.

> [!WARNING]
> The Uno has 5 V logic; ESP32 GPIO0 takes 3.3 V. The sketch only pulls D4 low or leaves it floating, never high. Keep the 1 kΩ resistor in the line: it limits the current if D4 is ever driven high.

| Connection | Wiring |
| --- | --- |
| Uno D4 | 1 kΩ resistor, then the bridge BOOT button contact on the GPIO0 side (not the GND side) |
| Ground | Shared through the PC USB ports while both boards are on USB |

Remove the wire before the bridge goes back into the aircraft.

```powershell
python tools/uno_bench.py COM4 --boot-low
esptool --chip esp32 --port COM3 --before default-reset --after hard-reset write-flash -z 0x10000 image.bin
```

`--boot-low` holds GPIO0 low for 15 s, so start esptool right after it; the chip stays in download mode once entered. `--boot-release` releases it at once.

---

<a id="usb-protocol"></a>

## 5. 📡 USB protocol

The USB link runs at 115,200 baud. Requests start and end with `C0` and use SLIP escapes `DB DC` for `C0` and `DB DD` for `DB`. The host sends one request at a time. The device replies with CR/LF-delimited lines.

| Request body | Reply |
| --- | --- |
| `UNO/1` | `UNO/1 READY` |
| `D` followed by 1–64 bytes | `QUEUED` once all payload bytes are queued for RS-232 TX |
| `CYCLE` | `CUT` when the pin is driven, then `RESTORED` after five seconds. A second request during the cut returns `BUSY` |
| `BOOTL` | `BOOT LOW`: D4 pulls the bridge GPIO0 low; released silently after 15 s |
| `BOOTR` | `BOOT RELEASED`: D4 floating |

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
