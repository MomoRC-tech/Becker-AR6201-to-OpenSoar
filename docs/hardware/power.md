<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-on-dark.svg"><img src="../images/nav/top-build-on.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-dark.svg"><img src="../images/nav/top-project.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# ⚡ Power and grounding

How the bridge is supplied and grounded, where ground loops close, which currents each wire carries, and what a broken wire does.

> [!NOTE]
> **Status:** bench design. Separate central 5 V/GND distribution, the ESP32-fed RS-232 supply chain and the supply-voltage divider are selected; the bench bridge is built and its input current at 12 V is measured (S141, S147, S284); all other currents are datasheet values or estimates. Open items: [wiring and parts](../project/open-items.md#bench-hardware).

<a href="#supply"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-hardware-power-1-dark.svg"><img src="../images/nav/menu-hardware-power-1.svg" alt="1 · Supply path" height="30"></picture></a> <a href="#ground"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-hardware-power-2-dark.svg"><img src="../images/nav/menu-hardware-power-2.svg" alt="2 · Grounding and loops" height="30"></picture></a> <a href="#currents"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-hardware-power-3-dark.svg"><img src="../images/nav/menu-hardware-power-3.svg" alt="3 · Current assumptions" height="30"></picture></a> <a href="#wire-breaks"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-hardware-power-4-dark.svg"><img src="../images/nav/menu-hardware-power-4.svg" alt="4 · Wire-break cases" height="30"></picture></a> <a href="#protection"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-hardware-power-5-dark.svg"><img src="../images/nav/menu-hardware-power-5.svg" alt="5 · Protection" height="30"></picture></a> <a href="#voltage-sense"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-hardware-power-6-dark.svg"><img src="../images/nav/menu-hardware-power-6.svg" alt="6 · Supply voltage sense" height="30"></picture></a> <!-- page-menu -->

Related: 🔌 [Signal wiring](wiring.md) · 🧱 [Modules and parts](modules.md) · 📚 [Sources](../research/sources.md)

---

<a id="supply"></a>

## 1. 🔋 Supply path

- **Connector:** standard XT30 — male on the housing, female on the powered harness.
- **Mounting:** printed pocket in the housing → [housing](housing.md#connectors).
- **Existing feed:** about 22 AWG from the 12 V harness, no upstream fuse yet (owner).
- **Fuse:** F1 in the harness at its supply end → [protection](#protection).
- **Open:** connector fit and supply-cable protection → [open items](../project/open-items.md#bench-hardware).

![Supply path: UBEC to central 5 V junction, separate branches to ESP32 and MAX490; ESP32 3.3 V to RS-232-mod2 then mod1; 12 V input through the R-V1/R-V2 divider with C-V to GPIO34](../images/power-supply.svg)

| From | To |
| --- | --- |
| UBEC input GND | The common ground point (where the radio's P1-13/25 return, S10), with its own wire |
| UBEC 5 V, after the ferrite | Central **5V-J** junction; separate branches to ESP32 5V ([J2-19](modules.md#esp32-pinout)) and MAX490 VCC |
| UBEC output GND, after the ferrite | Central **GND-J** junction; separate branches to ESP32 GND (J2-14), MAX490 GND and one instrument-ground wire to the DE-9, where cups 3, 6 and 7 are bridged ([pinout](wiring.md#de9-pinout)) |
| ESP32 3V3 ([J2-1](modules.md#esp32-pinout)) | RS-232-mod2 R3 → RS-232-mod1 R3 |
| ESP32 GND (J3-1), used only for this chain | RS-232-mod2 R4 → RS-232-mod1 R4; R-B2 keeps its local return on J3-7 |

**5V-J and GND-J are separate insulated junctions.** Keep the UBEC input return on the XT30 input circuit; do not add a wire from GND-J to XT30 minus that bypasses the ferrite output return.

The RS-232 boards are daisy-chained physically and connected **in parallel electrically**, at **3.3 V**. Feed the nearer module (mod2), then link R3 to R3 and R4 to R4 across to mod1. Their ground comes from the ESP32, not from an additional branch to GND-J. Do not add a separate MAX490-to-ESP32 ground wire or instrument-ground wires to RS-232 L1. This gives one internal ground tree; it does not remove the external loops in [section 2](#ground).

![Internal ground tree: GND-J branches to ESP32 J2-14, MAX490 and one wire to the DE-9 ground bridge, which joins the Becker, Zander and FLARM signal grounds on cups 3, 6 and 7; ESP32 J3-1 feeds mod2 R4 and then mod1 R4; R-B2 remains local](../images/ground-distribution.svg)

Keep supply and return runs alongside one another where practical. Junction form and placement (bench-made inline splices near the ferrite) and the routing envelopes: [housing](housing.md#internal-routing). Conductor sizes and physical fit: [open items](../project/open-items.md#housing).

> [!WARNING]
> Never connect USB and the UBEC 5 V at the same time: the board has no power selection. Unplug the UBEC before using USB.

> [!WARNING]
> Unplug the combined instrument connector whenever USB is connected. Do not rely on a defined interface power or output state during USB connection and boot. A laptop on its mains charger can also put leakage voltage on the USB ground, which would reach the radio through J1-21.

---

<a id="ground"></a>

## 2. ⏚ Grounding and loops

Treat the UBEC's input and output ground as connected, which is usual for this kind of regulator ([bring-up](wiring.md#bring-up) step 1 checks it). The bridge ground, the battery minus and the devices' signal grounds are then one circuit. Run the bridge's supply ground to the same ground point as the radio's supply ground, with a solid crimped or screwed connection.

J1-21 connects directly to GND-J, without a series resistor. Each loop is closed by a signal ground: every device has its own supply ground to the ground point, and its signal ground to the bridge adds a second, parallel path back to that point.

![Power and ground loops: battery, bridge and the three devices; supply grounds meet at the common ground point, and the dashed signal grounds to the Becker, Zander and FLARM close Loop B, Loop Z and Loop F](../images/ground-loops.svg)

| Loop | Closed by signal ground | Path | What flows in normal operation |
| --- | --- | --- | --- |
| Loop B (Becker) | J1-21 (D_GND) | Bridge GND → J1-21 → radio → P1-13/25 → ground point → bridge ground wire | A share of the radio's return current: about 14 mA receiving, about 0.2 A transmitting ([estimate](#currents)) |
| Loop Z (Zander) | ZS1 pin 5 | Bridge GND → ZS1 pin 5 → Zander supply ground → ground point | A small share of the Zander's supply current |
| Loop F (FLARM) | FLARM pins 7/8 | Bridge GND → FLARM pins 7/8 → FLARM supply ground (the same pins inside the FLARM, S23) → ground point | A small share of the FLARM's supply current |

The Becker cable shield is connected at the radio end only (J1-11) and the phone link is Wi-Fi, so neither forms a loop. Keep the device cables close to the bridge's power leads so the loops enclose little area.

---

<a id="currents"></a>

## 3. 📊 Current assumptions

Datasheet and measured values carry their source ID; values without one are estimates.

| Branch | Wire | Normal | Peak | Worst single break | Basis |
| --- | --- | --- | --- | --- | --- |
| Bridge +12 V feed (F1, harness, XT30, UBEC input) | About 22 AWG (owner) | About 86 mA (1.0 W at 12 V) as hotspot with one client, no instruments; web traffic adds under 1 mA; lowering the Wi-Fi transmit power saves at most 1.5 mA | About 100 mA; switch-on inrush not measured | Short circuit, limited by F1 | Measured, S147, S284 |
| UBEC 5 V → ESP32 | Board header | ~250 mA | ~500 mA (Wi-Fi) | — | Typical datasheet values |
| UBEC 5 V → MAX490 board | Board header | ~30 mA | — | — | Typical datasheet value |
| ESP32 3.3 V → RS-232 modules | Board header | A few mA | — | — | Estimate |
| Bridge ground wire | Not yet selected | ~0.15 A + radio share | ~0.35 A while the radio transmits | ~3.2 A if the radio's P1 ground breaks | Estimate, S10 |
| Instrument-ground wire (DE-9 bridge → GND-J) | 22 AWG PTFE | ~14 mA radio share + small Zander and FLARM shares | ~0.2 A while the radio transmits | ~3.2 A if the radio's P1 ground breaks | Estimate, S10 |
| J1-21 | Becker harness (gauge open) | ~14 mA radio share | ~0.2 A while the radio transmits | Up to 3 A if the radio's P1 ground breaks | Estimate, S10 |
| Zander pin 5 | Zander harness (gauge open) | Small share | — | The Zander's supply current | Not given in the ZS1 handbook (S22) |
| FLARM pins 7/8 | FLARM cable | Small share | — | The FLARM's supply current, below 500 mA | FLARM fuse requirement (S23) |
| Radio supply (P1-11/12, 13/25) | AWG 20 (Becker requirement) | 140 mA receiving | 1.8 A transmitting, 3 A maximum at 13.75 V | — | S10 |
| FLARM supply | Own fused feed | Below 500 mA | — | — | Must be fused at 500 mA, 8–26 V DC (S23) |
| Zander supply | Own feed | Not given | — | — | S22 |

The bridge load at 5 V adds up to about 0.3 A. At 12 V, assuming about 85 % UBEC efficiency:

```math
I_{12\text{ V}} \approx \frac{5\text{ V} \times 0.3\text{ A}}{12\text{ V} \times 0.85} \approx 0.15\text{ A}
```

The radio share assumes 1–1.5 m wires: two AWG 20 radio supply grounds against an AWG 24 J1-21 wire plus an AWG 22 bridge ground wire. Current divides by conductance, so roughly a tenth of the radio's return current takes the path through the bridge.

---

<a id="wire-breaks"></a>

## 4. ✂️ Wire-break cases

What a single broken wire does:

| Broken wire | Effect | Risk |
| --- | --- | --- |
| Radio supply ground (P1-13/25) | The radio's whole return current, up to 3 A (S10), flows through J1-21, GND-J, the UBEC ground path and the bridge ground wire. The radio keeps working. | 🔴 Overheated wiring; see the warning below |
| Bridge supply ground | The bridge's ~0.15 A returns through J1-21 and the Zander and FLARM grounds. The bridge keeps working. | 🟡 Low; [ground check](wiring.md#bring-up) in step 14 catches a poor connection |
| Zander or FLARM supply ground | That device's supply current returns through its RS-232 ground and the bridge. | 🟡 Low; small currents |
| Bridge +12 V or F1 | The bridge switches off; its unpowered interfaces do not feed the devices. | 🟢 None |
| One signal ground (J1-21, Zander, FLARM) | The link stays referenced through the supply grounds. | 🟢 None |
| Instrument-ground wire (DE-9 bridge → GND-J) | All three links lose their bridge-side signal ground at once and stay referenced through the supply grounds. | 🟢 None; bring-up step 8 catches it |

> [!WARNING]
> The direct J1-21 wire depends on the radio's own supply ground. If P1-13/25 lost their connection, up to 3 A of radio current would run through the instrument-ground wiring, junction and UBEC return path without any visible symptom. Size and verify the whole return path for this case; an internal ground junction does not provide isolation. Make sure both P1 ground pins are wired to the ground point and check them before connecting the bridge ([ground check](wiring.md#bring-up), step 14).

---

<a id="protection"></a>

## 5. 🛡️ Protection

> [!TIP]
> **Selected:** F1 in an inline fuse holder in the 12 V harness, at its supply end, so it protects the harness and the bridge. The housing has no fuse holder: a panel holder does not fit behind the connector wall ([housing layout](housing.md#layout)). The UBEC also has reverse-input protection (S14). Holder, fuse format and rating: [open items](../project/open-items.md#bench-hardware).

> [!WARNING]
> The wire between the supply connection and F1 is unprotected. Fit F1 directly at the supply connection and keep that wire as short as possible; agree the supply-cable details before connecting the bridge to the aircraft supply.

Size F1 using the measured running current, the wire's allowable current and the fuse's time-current curve and DC interrupting rating ([fuse selection, S31](../research/sources.md#source-register)). The switch-on inrush is not measured; allow for it when reading the time-current curve.

---

<a id="voltage-sense"></a>

## 6. 🔎 Supply voltage sense

> [!TIP]
> **Selected:** a 100 kΩ / 10 kΩ divider from the 12 V input to GPIO34, read by the ESP32's own ADC ([ADR-07](../design/architecture.md#adr-07)). The 100 kΩ sits right at the 12 V tap, so the wire across the box never carries more than about 0.1 mA.

| Part | From | To | Where |
| --- | --- | --- | --- |
| R-V1 100 kΩ | XT30 + (net `12V-IN`, after F1) | Sense wire (net `V_SENSE`) | At the XT30 + solder cup or on the UBEC red input lead right behind it, in heat-shrink |
| Sense wire | R-V1 | GPIO34 ([J2-5](modules.md#esp32-pinout)) | 26 AWG grey, along the side wall at pin-top height ([installation](wire-installation.md#rs232-boards)) |
| R-V2 10 kΩ | J2-5 | J2-14 (GND-J) | Beside the J2 header on the side-wall side, at pin-top height |
| C-V 100 nF | J2-5 | J2-14 | In parallel with R-V2; ceramic disc (104) flat against the side wall below it. Not fitted on the bench bridge (S141): the firmware's 1 s average is the only filter, and [bench step 13](wiring.md#bring-up) shows whether that is enough |

GPIO34 is on ADC1, which works while Wi-Fi is on; ADC2 is used by Wi-Fi (S121). It is an input-only pin with no internal pull resistor.

### 6.1 Divider

```math
V_{\text{GPIO34}} = V_{\text{in}} \cdot \frac{10\text{ k}\Omega}{100\text{ k}\Omega + 10\text{ k}\Omega} = \frac{V_{\text{in}}}{11}
```

| Input | GPIO34 | Note |
| ---: | ---: | --- |
| 5.5 V | 0.50 V | UBEC minimum input (S14) |
| 12 V | 1.09 V | — |
| 14.6 V | 1.33 V | Battery on charge (estimate) |
| 26 V | 2.36 V | UBEC maximum input (S14); still inside the ADC's specified 150–2450 mV range (S121) |
| 39.6 V | 3.60 V | Pin limit, VDD + 0.3 V (S121) |

- **Sense current:** about 0.11 mA at 12 V; 1.3 mW in R-V1.
- **Filter:** 9.1 kΩ source resistance with 100 nF gives about 1 ms. Espressif specifies the ADC with an external 100 nF capacitor (S121).
- **ESP32 unpowered with 12 V present** (for example a UBEC fault): R-V1 limits the current into the pin to about 0.1 mA.
- **Accuracy:** the ADC's own error is up to ±60 mV at the pin after the factory calibration (S121), ±0.66 V at the input. With 1 % resistors the ratio adds up to about ±2 %. A one-point calibration against a multimeter on the [settings page](../project/firmware-plan.md#supply-voltage) removes most of both; measured after a one-point calibration at 12 V: against the supply display, +0.02 V at 12 V, −0.08 V at 14.6 V, +0.21 V at 7 V and −0.18 V at 18 V ([step 13](wiring.md#bring-up), S148).
- **What it shows:** the voltage at the bridge's input, a few millivolts below the aircraft supply at F1 (estimate). Battery sag while the radio transmits shows up, since the radio's current does not flow through the bridge's supply wire.

---

<a href="wire-installation.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/foot-prev-docs-hardware-wire-installation-dark.svg"><img src="../images/nav/foot-prev-docs-hardware-wire-installation.svg" alt="Previous: Wire installation" width="49%"></picture></a> <a href="schematic.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/foot-next-docs-hardware-schematic-dark.svg"><img src="../images/nav/foot-next-docs-hardware-schematic.svg" alt="Next: Schematic" width="49%"></picture></a> <!-- page-footer -->

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
