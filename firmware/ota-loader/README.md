<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/top-home-dark.svg"><img src="../../docs/images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/top-use-dark.svg"><img src="../../docs/images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/top-build-dark.svg"><img src="../../docs/images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/top-fw-on-dark.svg"><img src="../../docs/images/nav/top-fw-on.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/top-project-dark.svg"><img src="../../docs/images/nav/top-project.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 📶 OTA loader

Bench loader for the Wi-Fi bridge ESP32: flash it once over USB, then upload all later firmware over Wi-Fi. Design and rules: [ADR-05](../../docs/design/architecture.md#adr-05). Bench test: [bring-up step 3](../../docs/hardware/wiring.md#bring-up).

> [!NOTE]
> **Status:** in use on the bench bridge since [milestone M3](../../docs/project/roadmap.md#milestones) (S97–S99).

<a href="#behaviour"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/menu-firmware-ota-loader-README-1-dark.svg"><img src="../../docs/images/nav/menu-firmware-ota-loader-README-1.svg" alt="1 · Behaviour" height="30"></picture></a> <a href="#variants"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/menu-firmware-ota-loader-README-2-dark.svg"><img src="../../docs/images/nav/menu-firmware-ota-loader-README-2.svg" alt="2 · Variants" height="30"></picture></a> <a href="#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/menu-firmware-ota-loader-README-3-dark.svg"><img src="../../docs/images/nav/menu-firmware-ota-loader-README-3.svg" alt="3 · Build" height="30"></picture></a> <a href="#flash-usb"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/menu-firmware-ota-loader-README-4-dark.svg"><img src="../../docs/images/nav/menu-firmware-ota-loader-README-4.svg" alt="4 · Flash over USB (once)" height="30"></picture></a> <a href="#upload-over-wi-fi-every-later-image"><picture><source media="(prefers-color-scheme: dark)" srcset="../../docs/images/nav/menu-firmware-ota-loader-README-5-dark.svg"><img src="../../docs/images/nav/menu-firmware-ota-loader-README-5.svg" alt="5 · Upload over Wi-Fi (every later image)" height="30"></picture></a> <!-- page-menu -->

<a id="behaviour"></a>

## 1. ⚙️ Behaviour

| Behaviour | Value |
| --- | --- |
| Start-up | Join the configured network for up to 15 s, otherwise open the hotspot |
| Hotspot | `WiFi-BridgeTom`, WPA2, ESP32 address 192.168.4.1 |
| OTA | ArduinoOTA, password-protected, hostname `wifi-bridgetom`; available in both modes until the next restart |
| Pins | No GPIO or instrument UART configured; boot log on UART0 TX (GPIO1) only |

---

<a id="variants"></a>

## 2. 🧬 Variants

| Variant | Define in `ota_variant.h` | Wi-Fi | Passwords | Where |
| --- | --- | --- | --- | --- |
| Public | `HOTSPOT_ONLY` | Hotspot only | Public defaults, see [`bin/manifest.json`](bin/manifest.json) | [`bin/`](bin/README.md), committed |
| Private | — | Network, then hotspot | `credentials.h` | `build/ota-loader/private/`, local only |
| Fallback test | `FALLBACK_TEST` | Joins a network that does not exist, so the hotspot fallback runs | `credentials.h` | `build/ota-loader/fallback-test/`, local only |

> [!WARNING]
> Anyone with this repository knows the public passwords and can upload firmware while the public build runs. Use it on the bench only; install a private build before the bridge goes near the aircraft.

The fallback test build boots the previously installed image after 5 minutes without an OTA upload, so it never stays installed by accident.

---

<a id="build"></a>

## 3. 🔨 Build

Arduino-ESP32 board package 3.3.4 or later 3.x, board **ESP32 Dev Module**, Partition Scheme **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**. For the private and test builds, copy `credentials.example.h` to `credentials.h` and fill in your network and two passwords of at least 8 characters each. `credentials.h` is ignored by Git; never commit it.

```bash
python tools/build_ota_loader.py                  # public, plus private if credentials.h exists
python tools/build_ota_loader.py fallback-test    # one variant
```

The script builds one variant at a time and prints its duration. It selects the variant by writing `ota_variant.h` (ignored by Git, removed after the build) and builds in `build/ota-loader/<variant>/` at the repository root. Do not pass the variant as a compiler flag and do not build inside the sketch folder: both make arduino-cli recompile the whole core. The first build in a new folder takes about 4 minutes; a repeat build after a sketch change takes under a minute. It copies the public images and a [`manifest.json`](bin/manifest.json) with board package version and SHA-256 to `bin/`; commit the three files together.

---

<a id="flash-usb"></a>

## 4. 🔌 Flash over USB (once)

UBEC and all instruments unplugged ([power rules](../../docs/hardware/power.md#supply)).

```bash
esptool --port COM3 flash-id   # expect "Detected flash size: 4MB"
esptool --port COM3 write-flash 0x0 firmware/ota-loader/bin/ota-loader-hotspot-only.merged.bin
```

Fallback when the merged image fails on a weak USB connection, using the parts from `build/ota-loader/public/`:

```bash
esptool --port COM3 --before no-reset --after no-reset --baud 115200 write-flash \
  0x1000 ota-loader.ino.bootloader.bin 0x8000 ota-loader.ino.partitions.bin \
  0xe000 boot_app0.bin 0x10000 ota-loader.ino.bin
```

For a private build, flash `build/ota-loader/private/ota-loader.ino.merged.bin` instead, or use the Arduino IDE upload button. Serial monitor at 115200 baud shows the network result and IP address. Use your board's port (`/dev/ttyUSB0` on Linux). `esptool` ships with the esp32 board package in `tools/esptool_py`.

| Problem | Fix |
| --- | --- |
| No COM port; Device Manager shows "CP2102 USB to UART Bridge Controller" with an error | Install the Silicon Labs CP210x driver, then replug |
| `Wrong boot mode detected (0x13)` | Hold BOOT, tap EN, release BOOT, then retry |
| `Invalid head of packet` or `No more data to read` while writing | Use a rear USB port and a short data cable. Add `--before no-reset --after no-reset --baud 115200`, put the board in download mode by hand, and write the parts separately (see above); press EN afterwards |

In hotspot mode the serial log also reports each client that joins, leaves (with reason code) or gets an IP address.

---

<a id="upload-over-wi-fi-every-later-image"></a>

## 5. 📶 Upload over Wi-Fi (every later image)

In the Arduino IDE, pick the network port `wifi-bridgetom` and upload as usual; it asks for the OTA password. Without mDNS, use the IP address shown in the serial log (192.168.4.1 in hotspot mode):

```bash
python espota.py -i 192.168.4.1 -a "<OTA password>" -f firmware.bin
```

`espota.py` ships with the esp32 board package in its `tools` folder. If authentication succeeds but the upload ends with `No response from device`, Windows Firewall blocks the data transfer: the bridge connects back to the PC. Allow the program that runs `espota` (Python, or `espota.exe`; its path changes with each board package update). Every new image must be built with the same partition scheme and must contain an OTA receiver, otherwise the next update needs USB again.

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
