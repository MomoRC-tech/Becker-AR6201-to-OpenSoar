# ESP32 Bluetooth and board investigation — 2026-12-05

Desk review supplementing S257/S258 and [Bluetooth issue #6](https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar/issues/6). No board, architecture, feature removal or firmware change is approved by this review. The [roadmap](../../project/roadmap.md#bluetooth-decision) remains authoritative for work and acceptance.

## Existing bridge and failure evidence

- Original AZ-Delivery ESP32-WROOM-32 DevKitC V4; three native UARTs, 5 V from UBEC, 3.3 V for RS232 modules, MAX490 RS422 on 5 V. Existing board envelope approximately 54.5 × 28.5 mm including antenna; housing interior approximately 87 × 60 × 20 mm (owner-provided dimensions).
- Intended Bluetooth mode: Wi-Fi off after the 120 s startup OTA/settings window; NAV merges Zander, FLARM and LK8EX1 voltage; separate authenticated bidirectional RADIO stream for Becker. Stock OpenSoar uses one driver per Bluetooth device and clears duplicate address entries (S248).
- S251: public address reconnects after phone reboot; random static address requires bonding in tested setup.
- S257: one legacy advertising set alternates two identities. Second link repeatedly fails with HCI 0x3E and no corresponding bridge connection event until phone address rotates (8–15 min). Both links can then remain up. This suggests duplicate-peer filtering at controller level; not proof of every possible original-ESP32 configuration. RAM reduction alone is not expected to fix this.
- S256: at 12 V, hotspot ~79 mA (0.95 W), BLE test ~40 mA typical (0.48 W), ~49% reduction. BLE fixture sent a short synthetic sentence per second, not full serial traffic; this is a lower-bound load measurement.
- S166: enabling Classic Bluetooth alone in 0.5.8 overflowed static DRAM by 1,744 bytes. S250: NimBLE-Arduino 2.5.2 build 72.3% of OTA slot, IRAM 91.5% (~11 kB remaining). S255: runtime 8-bit heap low-water mark 5 kB in network mode.

## Retain existing hardware first: alternatives

| Option | Benefit | Limitation |
| --- | --- | --- |
| NAV BLE + RADIO Classic SPP using one Bluedroid dual-mode host | Different transports may bypass duplicate BLE peer issue; no hardware change | Static and runtime memory, stock OpenSoar acceptance, pairing, coexistence and energy untested |
| Single BLE connection, separate GATT services or framed multiplexing | One physical link; clean logical separation | Requires OpenSoar changes to share a connection and route NAV/RADIO |
| NAV BLE + RADIO Wi-Fi | No board replacement | Wi-Fi remains active; energy goal compromised |
| Second independent BLE controller | Separate physical identity | Additional hardware, power, wiring and firmware |
| BLE 5 controller with extended advertising sets | Distinct concurrent advertising identities | Same-phone dual links must still pass bench acceptance |

Classic SPP uses an RFCOMM serial byte stream; BLE uses GATT writes/notifications (20-byte payload at default ATT MTU 23). Neither guarantees application frame integrity. Original ESP32 supports Classic and BLE, C6/S3 are BLE-only. Prefer one Bluedroid host for a mixed SPP/BLE experiment, not two competing hosts on one controller. Test minimal synthetic NAV and RADIO with stock OpenSoar before optimising the production image. Preserve encrypted/authenticated single radio ownership and byte/frame checks; never connect real radio during this experiment.

### RAM optimisation

Existing [roadmap RAM trim](../../project/roadmap.md#ram-trim) estimates: 7.4 kB static .noinit log savings, 6 kB runtime UART RX buffers (4 → 2 kB each), 7.3 kB dynamic monitor savings while watched; total 20.7 kB, only 13.4 kB outside active monitor. These are estimates, not measured and not interchangeable between linker regions. Consider optional debug history, small info ring, browser-side history, allocate web buffers only as needed. Preserve warnings/errors, lifetime counters, reset reason, UART errors, reconnect and radio faults. Do not remove upstream features without owner approval. Map static DRAM/IRAM, internal heap minimum/largest block and task stack margins; 1.7 kB linker recovery does not guarantee usable runtime headroom. Keep roadmap's 85% OTA slot gate and 16 kB app guard; derive actual acceptance margins from stress runs.

## Board requirements and chip comparison

Must: BLE5 with two connectable sets for the dual-BLE path, 2.4 GHz Wi-Fi, three hardware serial interfaces (or explicit expander alternative), four signal GPIO plus ADC usable with Wi-Fi; avoid strapping/USB/JTAG/flash pins unless owner approves exception; safe Becker TX during reset, 3.3 V logic and RS232 power, 5 V UBEC input, >=4 MB flash (8 MB preferred), >=65 °C ambient (85 preferred), USB/BOOT/EN recovery, Arduino-ESP32 3.3.x (current 3.3.12) and NimBLE 2.5.2, 80/160 MHz. Desirable: PSRAM or extra internal heap, antenna at free end, independent USB-UART, documented pinout, soldered wiring and compact footprint, low idle draw, production availability and spare.

| Chip | CPU | SRAM | PSRAM | UARTs | Wireless |
| --- | --- | --- | --- | --- | --- |
| Original ESP32 | 2 × Xtensa LX6, up to 240 MHz | 520 kB | variant-dependent | 3 HP | Wi-Fi 4, BLE4.2 + Classic |
| S3 | 2 × LX7, up to 240 MHz | 512 kB | supported | 3 HP | Wi-Fi 4, BLE5 |
| C6 | 1 × RISC-V HP 160 MHz + LP 20 MHz | 512 kB HP + 16 kB LP | no | 2 HP + 1 LP | Wi-Fi 6, BLE5.3 |
| C3 | 1 × RISC-V 160 MHz | 400 kB | no | 2 HP | Wi-Fi 4, BLE5 |
| H2 | RISC-V | — | no | 2 | no Wi-Fi |

C6 LP core is not a second application FreeRTOS core. S3 has greater CPU parallelism and optional external memory; C6 may have more *available internal heap*. Espressif [RAM comparison](https://docs.espressif.com/projects/esp-techpedia/en/latest/esp-friends/advanced-development/system/ram-usage.html) (IDF release/v5.5 default example configs) reports BLE peripheral remaining memory ESP32/S3/C6 201/267/370 kB and coexistence 140/189/259 kB. Not Arduino bridge measurements, and S3 PSRAM is not counted. Compare actual build and runtime; PSRAM does not automatically solve IRAM usage.

Espressif [C6 Wi-Fi power measurements](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c6/api-guides/low-power-mode/low-power-mode-wifi.html) and [S3 measurements](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/low-power-mode/low-power-mode-wifi.html): modem sleep station DTIM3 at 160 MHz C6 27.08 mA vs S3 38.7 mA; with DFS 13.9 vs 19.9 mA. About 30% lower in these conditions, not hotspot or loaded bridge consumption. Example only: if processor accounts for 60% of 40 mA bridge draw and saves 30%, total becomes 32.8 mA at 12 V (18% saving); neither assumption measured. Initially test fixed 160 MHz then 80 MHz; avoid automatic light sleep until UART loss is ruled out.

### C6 LP UART and external alternatives

[Arduino serial API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/serial.html) documents Serial2 LP UART and fixed pins; [C6 hardware checklist](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c6/schematic-checklist.html) confirms RX GPIO4, TX GPIO5. They are SDIO strapping/external JTAG pins, not ordinary free pins; owner exception needed. Test boot with live instrument output, pin levels and power sequencing. Exact pinned core behavior not compiled/tested. LP FIFO reported 16 bytes vs HP 128; at 19200 8N1 fills in 8.33 ms (HP 66.7 ms); at 115200 in 1.39 ms. Interrupt-driven buffering helps, but flash/OTA/wireless worst-case latency must be tested. Candidate allocation: GPIO4 lowest-baud RX-only instrument, GPIO18 other RX, GPIO19 Becker RX, GPIO20 Becker TX, GPIO0 ADC1; USB GPIO12/13; UART0 recovery GPIO16/17; reserve GPIO5. Actual baud/config and reset state must be verified; future RS232 transmit paths need separate allocation (LP TX fixed).

If LP UART fails, use native HP UARTs plus SC16IS750 single expander, or SC16IS752/762 dual expander (64-byte FIFOs) for both RX-only ports and native Becker UART; MAX14830 quad (128-word FIFOs) is another option. Prefer SPI for service latency; assess IRQ, pin budget, driver integration and board size. [NXP](https://www.nxp.com/products/interfaces/ic-spi-i3c-interface-devices/bridges/dual-uart-with-ic-bus-spi-interface-64-bs-of-transmit-and-receive-fifos-irda-sir-built-in-support:SC16IS752_SC16IS762), [ADI](https://www.analog.com/en/products/MAX14830.html). External UARTs do not replace RS232/422 transceivers. S3 native UARTs are simpler.

### Bluetooth stacks

S258 documents Espressif's [dual-identity example](https://github.com/espressif/esp-idf/tree/master/examples/bluetooth/bluedroid/ble_50/ble50_dual_identity_server), verified on C3, with C6/S3 among supported targets. Original ESP32 lacks extended advertising. NimBLE-Arduino 2.5.2 documentation lists C3/S3/H2 but omits C6; C6 support in general is not proof of two connectable sets. Review pinned source and controller settings; test extended advertising with legacy advertising PDUs, unique public/static random identities and RADIO-only bonding (NimBLE bond records keyed by peer). Check actual config macros rather than assume command-line flags are sufficient. Native IDF NimBLE and Bluedroid extended advertising APIs are alternatives; Bluedroid has dual-local-identity host support, may consume more memory. Shared controller limitations cannot be fixed merely by switching hosts. Arduino 4.x BLE refactor is a future option, outside pinned toolchain.

## Board shortlist (desk candidates, no purchase decision)

| Board / exact search term | Flash / PSRAM | Notes |
| --- | --- | --- |
| Espressif ESP32-C6-DevKitC-1-N8 | 8 / none | Reference development board, PCB antenna, separate native USB and USB-UART, approx. 52 × 25 mm, module 85 °C |
| Waveshare ESP32-C6-DEV-KIT-N8 / N16 (-M headers) | 8 or 16 / none | Single USB-C with CH334 hub and CH343 UART converter; documented design; additional idle load |
| Waveshare ESP32-C6-Zero (FH8) | 8 / none | 23.5 × 18 mm, older FH4 listings 4 MB, ceramic antenna, ME6217 800 mA nominal LDO, native USB only |
| Waveshare ESP32-C6-Zero-B / -B-M | 8 / none | 25 × 18 mm, 5–36 V buck, selectable ceramic/IPEX4 antenna, native USB only |
| Generic C6 SuperMini | often 4 / none | Vendor-dependent schematic, regulator and quality; less preferred |
| Espressif S3-DevKitC-1-N16R8 | 16 / 8 | Reference board, 3 HP UARTs, dual USB paths, longer board, module 65 °C |
| S3 WROOM-1-N8R2 or N16R2 board | 8 or 16 / 2 | Preferred S3 memory configuration for 85 °C module rating; compact branded board not identified |
| YD-ESP32-S3-N8R2 / generic copy | 8 / 2 | Dual USB variant, board quality and dimensions vary |
| Waveshare S3 DevKit N8R8 / S3-Zero N8R8 | 8 / 8 | DevKit recovery path vs compact Zero native USB only |
| Olimex ESP32-S3-DevKit-Lipo | 8 / 8 | Open hardware; unnecessary charger, module 65 °C |
| XIAO ESP32S3 / LOLIN S3 Mini | variant-dependent | Compact, external antenna on XIAO, native USB only; verify flash, rating and pads |

S258: S3 R8/R16V octal PSRAM modules rated 65 °C standard, 85 °C only with ECC (not enabled in pinned Arduino config); R2 and no-PSRAM WROOM variants rated 85 °C. Some official N8/N8R2 boards EOL despite module availability. C6 WROOM N8 rated 85 °C; FH8 chip temperature rating not equivalent to board rating. Do not infer board temperature from MCU or regulator alone. PETG and RS232 converters (~70 °C candidate rating) also constrain assembly. No board-level vibration/EMC/thermal qualification established.

USB: independent bridge chip provides ROM UART recovery even when application native USB fails; native USB supports logging/JTAG without consuming instrument UART. S3 additionally has USB OTG; C6 fixed USB Serial/JTAG. Hub boards share one physical port. Zero native USB ROM recovery via BOOT/RESET remains possible; external UART adapter is a fallback. Avoid external power plus USB unless board power paths verified.

Sources: [Espressif C6 DevKitC guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c6/esp32-c6-devkitc-1/user_guide.html), [Waveshare C6 DevKit](https://docs.waveshare.com/ESP32-C6-DEV-KIT-N8), [Zero](https://docs.waveshare.com/ESP32-C6-Zero), [Zero-B](https://docs.waveshare.com/ESP32-C6-Zero-B), [S3 DevKitC](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html), [Olimex](https://www.olimex.com/Products/IoT/ESP32-S3/ESP32-S3-DevKit-Lipo/open-source-hardware). Earlier retail snapshots: C6 DevKitC €11.95, Waveshare N8 €13.49, FH4 Zero €11.52; not current verified stock. Zero-B SKU 34981 bare / 34919 headers.

### Zero-B power and mechanical review

[Official schematic](https://files.waveshare.com/wiki/ESP32-C6-Zero-B/ESP32-C6-Zero-B.pdf), sheet 1, visually rechecked: HV_VCC input through B5819W D4, SMF36CA TVS D3, 50 V input capacitors, SY8301 U3, 10 µH/1.5 A L1, 25.5 kΩ/8.2 kΩ feedback, 22 µF plus smaller output caps, USB isolation D1. Nominal 3.29 V from 0.8 V feedback. The net labelled VCC_5V after D4 is not regulated 5 V. GPIO7 antenna selection, GPIO8 RGB LED; required five application pins exposed. Manufacturer claims 5–36 V input and 1 A output; shared ESP32/external load, thermal derating required. SY8301 switching frequency and voltage limits require component datasheet verification; earlier research reported 2 MHz, 40 V absolute maximum, TVS breakdown 40–44.2 V and clamp 58.1 V. Treat as coordination concern, not qualified protection. No dedicated input LC filter evident. Do not directly connect aircraft bus on strength of wide input rating; validate diode/regulator/TVS limits, surge and reverse-polarity handling, fusing, ripple and EMC. Existing MAX490 needs 5 V, so UBEC cannot simply be eliminated. Keep UBEC for first bench comparison; verify 5 V input margin after diode under load. A future 3.3 V RS422 transceiver requires separate approval. Illustrative converter-only efficiency: 90% UBEC × 66% LDO = 59.4% vs assumed 85% direct buck (~30% lower input for same 3.3 V load); excludes 5 V loads and actual efficiency curves.

Compact Zero has lower mass and shorter PCB span, but no screw holes and a soldered ceramic antenna. DevKit has mounting holes and PCB antenna. No measured vibration advantage. Secure board in all axes, flexible stranded soldered wires with independent strain relief, no unsupported Dupont headers, antenna clearance, test shock/vibration and retention after heat. Avoid improvised foam suspension or full epoxy potting. Existing housing stays unchanged until a selected board is bench-proven.

## Suggested decision sequence (not authorised implementation)

1. On existing ESP32, inspect S257 HCI evidence and test minimal simultaneous BLE NAV + Classic SPP RADIO using Bluedroid with synthetic data/loop only; stock OpenSoar must recognise both and reconnect independently.
2. If feasible, analyse linker map, implement only approved RAM trim, measure full image/heap/IRAM and power; retain existing hardware if all gates pass.
3. In parallel as an owner-approved hardware experiment, C6 DevKitC-N8 is a reference candidate; Zero FH8 or Zero-B are compact candidates. Prove two simultaneous connectable BLE identities from same phone before housing changes. Repeat bonding/reboot/range-loss/adapter-toggle cases, target 30 s reconnect. Verify exact NimBLE/core version.
4. Verify all UARTs simultaneously, LP FIFO under flash/wireless activity, ADC with Wi-Fi, safe Becker idle during EN/reset/brownout/power sequencing (external pull-up alone cannot defeat actively driven low), byte-exact loop and no corrupt/stale radio frames. Keep aircraft equipment disconnected.
5. Measure static RAM/IRAM, internal heap minimum/largest block, task stacks, allocation failures, 24 h heap trend; compare 80/160 MHz, 12 V full-bridge current, regulator ripple and temperature with both RS232 loads. Re-run Wi-Fi/OTA and recovery.
6. Only after owner choice and successful bench tests consider mechanical revision, climate/EMC/vibration and separate aircraft approval. Known OpenSoar AR62xx driver defect (S253) remains independent of transport.

No compilation, device test, purchase or aircraft integration performed in this review. Manufacturer pages rechecked for C6 serial API, pinout, memory benchmark, Wi-Fi power and Zero-B schematic; other candidate details retain prior desk research and need revision-specific confirmation before selection.
