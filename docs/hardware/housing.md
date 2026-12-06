<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-on-dark.svg"><img src="../images/nav/top-build-on.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-dark.svg"><img src="../images/nav/top-project.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 📦 Housing

Mechanical design of the bridge: what goes inside, part sizes, connectors on the housing, internal layout.

> [!NOTE]
> **Status:** the bench prototype uses the housing v16 baseline (S93) with the shield-supported RS-232 clamp and revised base (S102). The bench build fits as designed (S156). The [v1 CAD and print files](../../cad/housing/housing-body-v1/README.md) include the roof-grille hood for the existing base (S205). [Version 2](../../cad/housing/housing-body-v2/README.md) adds the [ESP32-C6 adapter](../../cad/housing/c6-adapter/README.md) (S265); its fit print waits for the board. Retention under vibration and heat is an [open item](../project/open-items.md#housing).

<a href="#requirements"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-hardware-housing-1-dark.svg"><img src="../images/nav/menu-hardware-housing-1.svg" alt="1 · Requirements" height="30"></picture></a> <a href="#rules"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-hardware-housing-2-dark.svg"><img src="../images/nav/menu-hardware-housing-2.svg" alt="2 · Design rules" height="30"></picture></a> <a href="#contents"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-hardware-housing-3-dark.svg"><img src="../images/nav/menu-hardware-housing-3.svg" alt="3 · Contents and sizes" height="30"></picture></a> <a href="#connectors"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-hardware-housing-4-dark.svg"><img src="../images/nav/menu-hardware-housing-4.svg" alt="4 · Connectors on the housing" height="30"></picture></a> <a href="#layout"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-hardware-housing-5-dark.svg"><img src="../images/nav/menu-hardware-housing-5.svg" alt="5 · Internal layout" height="30"></picture></a> <!-- page-menu -->

Related: 🧱 [Modules and parts](modules.md) · 🔌 [Signal wiring](wiring.md) · 🪛 [Wire installation](wire-installation.md) · ⚡ [Power and grounding](power.md)

---

<a id="requirements"></a>

## 1. 🎯 Requirements

- **Holds:** ESP32 board, 2 × RS-232 modules, MAX490 board, UBEC (with jumper, leads, ferrite ring). The two Becker receiver-divider resistors fit at the ESP32 header and in the adjacent RO wire.
- **On the housing:** XT30 for power, DE-9 for the three instruments ([section 4](#connectors)).
- **F1:** in the 12 V harness at its supply end, not in the housing ([power](power.md#protection)).
- **Wiring:** connector mating forces must not load solder joints.
- **UBEC jumper:** must stay at 5 V — a 6 V setting is a hazard ([modules](modules.md#ubec)).
- **USB:** never together with the UBEC supply; radio unplugged when on USB ([power](power.md#supply)).
- **Wi-Fi:** the ESP32 antenna end needs a non-conductive path to the phone. Metal or carbon around it would block the signal (inference; Becker warns the same for its VHF antenna, S10).

---

<a id="rules"></a>

## 2. 📐 Design rules

> [!TIP]
> Selected rules for the first housing version.

| Topic | Rule |
| --- | --- |
| Manufacturing | 3D printed on a Bambu Lab P1S in PETG ([section 2.1](#material)) |
| Split | Base tray (floor, side walls 10 mm above the floor top, full-height connector wall) and a hood as the cover; connectors stay on the base when the hood is off. Seam: step lip, the inner half of the tray wall rises 1.75 mm and the hood's outer half drops over it (about 0.9 + 0.2 gap + 0.9 mm), so the hood is located before the screws go in. The hood seats on the post tops, on the wall shoulder under its skirt and on the flat top of the connector wall and its two full-height corners; every other base face that would touch it is set 0.25 mm back |
| Cover | Hood held by four M3 × 6 socket head cap screws (DIN 912 / ISO 4762, head Ø5.4 × 2.9), one per corner, heads recessed 0.2 mm in Ø6.0 × 3.1 mm counterbores, into ruthex RX-M3x5.7 brass heat-set inserts (S50); each screw reaches a nominal 4.1 mm into its insert. The hood top is 2.9 mm thick except for four 5.0 mm thick spots that hang 2.1 mm down into the housing over the posts, leaving 1.9 mm under each head. Inserts at the top of four corner posts on the base (about 8 × 8 mm inside the wall corners, tops 17.9 mm above the floor), so each screw only passes through the hood. The posts hang from the walls: their free faces end 8 mm above the floor and the underside rises 45° from the walls, so they print without support; free vertical edges R2. At the connector-end corners the side and connector walls stay full height around the post top and the thick spot sits between them with 0.2 mm gap. Both connector-end screw axes sit 6 mm in from their side faces. The inside corners above and below the front post seats are R4. The mating hood corners above those seats are R3.8 |
| PCB mounting | The ESP32 sits on two supports printed with the base, one at the USB end and one at the antenna end. The removable USB clamp carries the RS-232 boards. The MAX490 sits on posts built into the base floor. Each PCB sits with its underside at least 2 mm above its tallest underside part. The UBEC sits on a removable carrier sharing the MAX490's four mounting screws ([section 2.4](#ubec-carrier)); the carrier can be reprinted separately |
| ESP32 | Component side up; its pre-soldered header pins point up, and wires are soldered directly to them from above (not replaceable). Lengthwise, antenna at the short end opposite the connectors. Held at its short ends by the integral antenna holder and USB support. The PCB underside sits 4.5 mm above the floor to clear the header solder tails. Antenna holder: side walls along both long edges, corner end walls, lips 1.7 mm thick over the bare edge between header strip and module (EN side 1.9 mm, BOOT side 1.5 mm wide), a chamfered ledge under the board, and a spring bridge whose pad reaches 2 mm onto the module shield with 0.3 mm pre-load; the antenna overhang passes through an open window, with the bridge about 3 mm above it. Above the header strips the bridge stays about 1.9 mm clear of the first header pins on each side (estimated from the CAD model), room for the soldered wires. USB end: an integral screw boss, a PCB ledge and two end stops rise from the floor on local supports. The boss is directly in front of the USB socket and has a Ø2.2 mm blind pilot; a USB cap covers the top and sides of the socket, presses 0.2 mm onto it and is held by one M2.5 metal screw cut straight into the boss (no insert); the USB socket is not usable with the cap fitted. Rounded outer edges. The board stays captured with the hood off; leave clearance above the header strips and wires |
| RS-232 modules | Each slides flat into a slot of two grooved rails, held by friction on its long edges beside the chip feet; slot 1.25 mm for the 1.15 mm PCB, both pad rows free for soldering. Both slots are part of the ESP32 USB clamp ([layout](#layout)) |
| Internal wiring | Wires are soldered directly to the module pads and ESP32 header pins (no plugs, nothing to shake loose); the resistors sit on those pads and pins ([signal wiring](wiring.md)), main supply and instrument returns meet at the central GND junction; the RS-232 supply/return chain comes from the ESP32 ([supply path](power.md#supply)) |
| Access from outside | Connectors only. UBEC jumper and the ESP32 EN/BOOT buttons only with the hood off, Micro-USB only with the hood and the ESP32 USB cap off; no USB opening in the hood |
| Soldering | Every solder joint reachable with all PCBs fitted and the cover off, except the MAX490 header joints under the UBEC bridge: reachable with the bridge lifted |
| Connector wall | XT30 and DE-9 together on one short side. The wall ends at the inside top like the corner posts; the hood top runs over it to the outer face, and the step lip continues up the wall's two vertical end edges where the hood side walls meet it |
| XT30 | Inserted front first from inside; press fit on the flat faces; the pocket follows the two chamfered corners with 0.2 mm clearance; the raised markings stop against the inner wall face, so unplugging cannot pull it out; glued in, so plugging-in cannot push it into the housing |
| DE-9 | Male connector (pins) on the housing, mounted from the front. The flange sits in a flush recess and the rear body passes through a D-shaped cutout. Two provisional gusseted stops bear against the nut flats on the inner face. The female cable connector locks onto the UNC 4-40 jackposts |
| Walls | 2.0 mm side walls; 2.5 mm floor and 2.9 mm cover; 3.0 mm connector wall (DE-9 screws, XT30 press fit); at least 2.0 mm of material around each M3 heat-set insert |
| Edges | Rounded outside edges and corners, no sharp corners: vertical corners R6 (inner R4, keeping the 2 mm walls), hood top edges R3 |
| Location | Shaded spot in the cockpit, out of direct sun through the canopy |
| Attachment | Four tie loops blended into the base's long side walls, below the hood seam, for 4.8 mm cable ties; the hood comes off while the base stays tied in. Each loop is a rounded pad 12 mm long and 4 mm out, from the floor underside to 8.5 mm above the floor top, all edges R1.5 (convex outside, concave into the wall). A vertical tunnel 5.4 × 1.9 mm (tie width and thickness + 0.6 mm) runs through it flat against the wall face, open at the top and at the floor underside, corners R0.5 and rounded entries; 2.1 mm of material outside the tie. The tie goes down through the loop and around the structure below. Centres 14 mm from each short end's outer face, clear of the connectors |
| Ventilation | Eight low intakes on each long side and four in the rear wall by the Wi-Fi antenna. Slots are 5 × 3 mm with R0.4 corners and 3.5 mm pillars. Total intake 297.3 mm², including 59.5 mm² at the rear (S203). Eight pairs of round-ended slots across the roof, 2.5 mm wide and 8.54–28.07 mm long. The shorter pairs clear the emblem and screws. Total roof exhaust 649.8 mm². At the antenna-end screw on the ESP32 side, the closest slot is 5.25 mm from the counterbore edge (S205) |
| Status light | No window in the hood; the ESP32 power LED shows through the vent slots |
| Markings | Connector wall: 2.16 mm `7-20V` above the XT30, 2.4 mm `INSTR` below the DE-9, and 2 mm DE-9 pin numbers `1` (upper left), `6` (lower left) and `9` (lower right) when looking at the male mating face with five pins on top. Arial Black, engraved 0.6 mm (S63, S172, S173). Hood top: 3 mm `7-20V` (Arial Black) and 4 mm `WIFI Bridge` below the emblem (Arial bold), in the flush 0.6 mm insert with the 35.7 × 35.4 mm MomoRC emblem |
| Shape | Preferred direction, not a fixed rule: narrow and long rather than square or wide, but not too narrow; a better layout may differ. Height set once the layout is modelled |
| Size | Space the modules for soldering-iron access and tidy wiring first; review the size once modelled |
| CAD | Modelled in Fusion, millimetres. Each model's folder in `cad/housing/` holds the editable Fusion archive (`.f3d`, full timeline), a STEP and a print-ready 3MF; the owner's Fusion project keeps the same documents. After a change, export all three again and commit them together |

<a id="material"></a>

### 2.1 Material: PETG

PETG is selected because the housing sits in the shade. Heat resistance compared with ASA, the alternative for the enclosed P1S:

| Bambu filament | HDT at 0.45 MPa | HDT at 1.8 MPa | Source |
| --- | ---: | ---: | --- |
| PETG HF | 69 °C | 62 °C | S47 |
| ASA | 100 °C | 92 °C | S48 |

- Choose a shaded spot. The heat deflection temperatures above are short tests under specific loads. Long-term retention depends on the filament actually printed, the load and time spent hot. Check the RS-232 clamp, ESP32 spring and XT30 fit after heat exposure. ASA is the higher-temperature option if the mounting spot must move into direct sun.

<a id="climate"></a>

**Covered outdoor storage and summer use.** Keep the slotted hood for the bench prototype. For installation, first establish whether the shaded mounting spot stays dry and how hot it gets with the canopy closed. The glider is normally stored outdoors under cover, including in winter (S124).

| Condition | What matters for this box |
| --- | --- |
| Winter storage, power off | A cold board or connector can collect dew when warmer, damp air reaches it. The slots let the box dry when cockpit air dries, but also admit humid air, drips from above or beside the box and dust. Inspect above the box and along both cable runs for water tracks. Keep wet electronics unpowered until dry and inspected (S125). |
| First use after a cold night | Both Hailege boards are listed as MAX3232CSE. If confirmed, their chips are specified for operation from **0 to 70 °C**. A dry board below freezing can therefore still be outside specification at switch-on. The chip's storage rating alone cannot establish a winter storage range for the assembled bridge (S26, S126). |
| Summer parking and operation | Sun can heat a parked cockpit even with some ventilation (S127). The bridge adds up to about **1.1 W** while running, UBEC loss included: the [measured 12 V input](power.md#currents) on the bench, without instruments connected. A solid hood still sheds heat through its walls. Its temperature rise depends on mounting, nearby surfaces and airflow. |

If water can reach the box, first look for a dry position and route the cables so water drips off before reaching the plugs. Covering the slots leaves the step seam, XT30 and DE-9 as entry paths and can slow drying. If a dry position is impractical, a sealed seam and connector entries with a water-resistant pressure vent are an option for owner review. The membrane passes water vapour and equalises pressure. Its cooling performance would need a separate check (S125). See [housing item 8](../project/open-items.md#housing) for the proposed measurements.

<a id="print-values"></a>

### 2.2 Print starting values

Values for PETG on the P1S with a 0.4 mm nozzle and 0.2 mm layers. Values marked with a fit test are measured ([section 2.3](#fit-test)); the others are estimates from common FDM practice.

| Feature | Starting value |
| --- | --- |
| Walls | Printed solid: enough perimeters to fill each wall, no infill inside walls |
| Free fit (part drops in) | 0.2 mm gap per side |
| Snug fit (PCB in its pocket) | 0.15 mm gap per side on the measured PCB outline |
| Slot for a PCB edge | PCB thickness + 0.10 mm for a friction hold (RS-232 holder: 1.25 mm slot for the 1.15 mm PCB); + 0.15 mm slides in with minor play |
| Press fit (XT30) | Pocket = measured body (10.55 × 5.25 mm), no allowance; the print undersize gives the press fit (fit test 2, printed flat: holds ten unplugging pulls, pushes out firmly, no damage) |
| M2.5 screw directly into PETG | Pilot hole Ø2.2 mm (fit test 2), at least 5 mm thread engagement, at least 2 mm of material around the hole |
| DE-9 front mount (printed flat) | Flange recess 31.6 × 13.2 × 1.0 mm (snug, flush); rear-body cutout 19.9 × 11.5 mm (rectangle on the fit-test panel; D-shaped in the housing body); flange holes Ø3.4 mm; nut pocket 5.6 mm across flats for the 5.45 mm nuts |
| M3 screw clearance hole | Ø3.4 mm (fit test: Ø3.3 is the smallest free hole; Ø3.4 leaves alignment margin for the four cover screws) |
| Smallest feature | 0.8 mm (two extrusion lines) |
| Overhangs | Up to 60° from vertical without support; bridges up to 10 mm |
| Embossed text | 0.6 mm raised, characters 5 mm tall (confirmed by the fit test) |

- **Measured accuracy:** parts print about 0.5 % small in X/Y (0.3 mm over 68 mm), Z true, no elephant foot. No scaling: print the housing with the same filament and settings as the fit test, so the measured fits carry over.
- **Heat-set insert hole** (ruthex RX-M3x5.7, S50): Ø4.0 mm (confirmed by the fit test), at least 6.7 mm deep (insert length + 1 mm), at least 2.0 mm of material around it (ruthex minimum 1.6 mm).

<a id="fit-test"></a>

### 2.3 Fit tests and current models

The fit-test prints are done; their results are the values in [section 2.2](#print-values). Old test models are in Git history.

| Tested | Result |
| --- | --- |
| Print accuracy | About 0.5 % small in X/Y, Z true, no elephant foot |
| M3 clearance hole | Ø3.3 smallest free, Ø3.4 selected |
| M2.5 straight into PETG | Pilot hole Ø2.2 mm |
| Heat-set insert hole | Ø4.0 mm |
| PCB edge slots | PCB thickness + 0.15 mm slides with minor play; not usable on the ESP32 (solder joints at the long edges) |
| Snap hooks (standing) | 1.8 mm thick needed, 0.6 mm lip too small; replaced by dedicated holders |
| Embossed text | 5 mm characters, 0.6 mm raised, readable |
| XT30 (printed flat) | Pocket = measured body 10.55 × 5.25 mm, chamfer clearance; holds unplugging, glued |
| DE-9 front mount (printed flat) | Recess 31.6 × 13.2 × 1.0 mm snug and flush, cutout 19.9 × 11.5 mm, holes Ø3.4 mm, nut pockets 5.6 mm |
| ESP32 holder | Works after two changes: board underside 4.5 mm above the floor (header solder tails), bridge 1 mm narrower on each side at the first header pins |
| RS-232 holder | Works with the 1.25 mm slot (PCB 1.15 mm): friction hold, slides in by hand |

Current models in `cad/housing/` (files: [CAD rule](#rules)):

| Model | Status |
| --- | --- |
| [ESP32 holder](../../cad/housing/esp32-holder/README.md): original antenna cap, USB block, USB cap, gluing jig | Tested reference for the integrated holder |
| [RS-232 holder](../../cad/housing/rs232-holder/README.md): grooved two-rail slot holder, 1.25 mm slot | Tested, selected; two needed |
| [Connector panel](../../cad/housing/connector-panel/README.md): DE-9 and XT30 | Updated to the measured values; prints flat, front face down. Its F1 space is unused: F1 sits in the harness |
| [Connector wall print test](../../cad/housing/connector-print-test/README.md): XT30 and DE-9 slices of the housing body v1 base | Optional coupon for a changed connector wall |
| [Housing body v1](../../cad/housing/housing-body-v1/README.md): base tray and hood on layout v4 | Bench base in use (S156). Roof-grille hood CAD and slice checked (S205) |
| [Housing body v2](../../cad/housing/housing-body-v2/README.md): v1 with the [ESP32-C6 adapter](../../cad/housing/c6-adapter/README.md) | CAD and slice checked (S265); fit print waits for the board |
| [UBEC carrier](../../cad/housing/ubec-carrier/README.md): shared four-screw mounting and two cable ties | Modelled, not printed; [dimensions and assembly](#ubec-carrier) |

- [ ] **Connector panel:** XT30 front first from the back until the markings stop it, DE-9 from the front into the flush recess, nuts in the pockets; mate both plugs and check backshell and tool clearance.

- [ ] **Housing body v1:** for a replacement hood, print the hood and insert and reuse the existing base. For a new build, also print the base. Check the hood over the seam lip (0.2 gap), the four inserts and the recessed DIN 912 screws in the reinforced hood seats, the DE-9 and XT30 openings printed standing (19.9 and 10.55 mm bridges), thread engagement and retention at the DE-9 nut stops, the engraved "7-20V" and "INSTR" labels, the hood "7-20V" and "WIFI Bridge" inserts, the two-colour logo on the bed face and the fit of the holders and boards. Check that the ESP32 rests flat on the integral USB ledge, both end stops locate the board and the M2.5 clamp screw holds in the printed pilot.

<a id="ubec-carrier"></a>

### 2.4 UBEC carrier and MAX490 mounting

> [!TIP]
> Four raised-head M2.5 × 12 screws hold both the carrier and MAX490 board; two small cable ties retain the UBEC. [CAD files and verification](../../cad/housing/ubec-carrier/README.md).

Exported geometry, in the installed layout frame; owner measurements and Fusion checks: S53.

| Feature | Dimension / construction |
| --- | --- |
| UBEC height | PCB underside 10.7 mm above the floor; cover top about 18.0, leaving 2.0 to the hood. A 1.0 mm tie over the top leaves about 1.0 to the hood |
| Carrier plate | 1.5 mm thick, underside 9.2 mm above the floor; only a 19 mm length supports the UBEC, X 43.65–62.65 |
| Solder clearance | No carrier under the PCB for 6.25 mm from the jumper end and 8.75 mm from the output end; connecting arms run outside its outline. The attached leads pass through these open ends |
| PCB holes / post centres | X 29.7 / 64.5, Z 13.8 / 35.4; 34.8 × 21.6 mm pattern. PCB holes Ø3.2, confirmed by owner |
| Screw axes | X 29.7 / 64.5, Z 13.6 / 35.6; carrier holes and floor pilots offset 0.2 mm outward from the PCB-hole centres. An M2.5 shaft has 0.15 mm nominal radial clearance at the nearest PCB-hole edge |
| Carrier screw seats | Flush with the carrier top at 10.7 mm above the floor; legs bear on the MAX490 at 6.1, giving 4.6 mm seat thickness. Ø2.8 clearance holes; no raised pocket lips or screw reference solids |
| Shared screws | 4 × M2.5 × 12 raised-head metal screws, directly into PETG; owner-measured head Ø4.4, height allowance 2.5. Nominal rear-head gaps to the UBEC: 0.2 mm on the ESP32 side, 0.4 mm on the wall side. Engagement 5.8 mm below the MAX490; tips stop 3.8 mm above the pilot-hole bottoms |
| Floor posts | Ø6.6 × 4.5 high, Ø2.2 pilot holes 6.6 deep, leaving 0.4 mm of floor beneath. The offset pilots retain at least 2.0 mm of post wall. The two outer posts join the side wall through short solid webs; the two inner posts have R1 fillets at the floor |
| Cable ties | 2 × 2.5 mm-wide ties, about 1.0 mm thick; centres X 47.5 and 58.5. Four 3.2 × 1.6 slots, R0.3 corners and R0.2 top entries; underside channels 0.5 deep leave 1.0 mm of plate beneath the UBEC |
| Tie heads | Place beside the UBEC on the housing-wall side, not on top; cut off the tails. The assembly includes an estimated 4 × 4 × 3 head envelope |
| Printing | Print the carrier with its UBEC contact face down, as in the 3MF, supports off. The full-height legs start on the bed, with vertical screw holes; no projecting screw-seat roofs. Print the base floor down; the 0.4 mm floor beneath each pilot is two nominal 0.2 mm layers |

- Fit the MAX490 on the floor posts, place the carrier over it, and tighten the four shared screws gently.
- In Fusion, a rigid as-built joint mounts `MAX490 and UBEC stack` to the pinned base tray. The rigid group holds the embedded MAX490 board, measured UBEC, carrier and tie fit envelopes at their installed positions (S66).
- Thread the ties through the underside channels before placing the UBEC; check the end solder joints clear the plate, then tighten only enough to hold the module without deforming it.
- Keep the jumper accessible. Leave enough slack in the attached leads to lift the carrier after removing the four screws; the MAX490 is also released when those screws come out.
- Work through the carrier, tie-head and screw checks in [open items](../project/open-items.md#housing).

<a id="ferrite-cradle"></a>

### 2.5 Ferrite cradle

> [!TIP]
> Hold the ferrite upright in a cradle integral with the base, retained by one 2.5 mm-wide cable tie (S82).

[CAD files and verification](../../cad/housing/housing-body-v1/README.md). Dimensions in the installed layout frame.

| Feature | Dimension / construction |
| --- | --- |
| Integral cradle | 11.4 × 9.4 mm footprint, 4.4 mm high. Two 2.8 mm axial cheeks with a local exit relief at the rear |
| Core seat | Concave R7.1 saddle, 5.8 mm between the cheeks, with 0.2 mm axial clearance per side of the bare core. Lowest contact 2.9 mm above the floor |
| Ring position | Upright, bore along X; centre X 83.5, Y 10.0, Z 19.5. The [wound envelope](#contents) reaches Y 18.75, leaving 1.25 mm beneath the hood |
| Tie passage | 3.2 mm wide × 1.6 mm high along X, centred at Z 19.5, bottom 0.4 mm above the intact floor |
| Tie route | Up the two axial faces and through the ring centre, with the head on the UBEC side and a 1.0 mm strap thickness allowance |
| Printing | Base floor down, as placed in the 3MF, using PETG, a 0.4 mm nozzle and 0.2 mm layers. The passage roof bridges 3.2 mm |

- **Move the ring close to the UBEC (selected):** cut off the servo plug, unwind the turns from the free end, slide the ring along the factory output lead until it sits in the cradle with about 10–15 mm of lead from the UBEC output end, and rewind the same number of turns in the same sense. The UBEC stays closed. Cut the departure leads to length for the junctions.
- Orient the exposed core sector downward into the saddle. Keep the wire turns out of the seat and side cheeks. See the [schematic winding](#power-on-lanes).
- Thread the tie through the cradle and ring centre. Tighten only enough to remove movement without squeezing the wires.
- Check that the ring stays captured with the hood removed. Wire routing, actual tie-head fit and print checks: [open items](../project/open-items.md#housing).

### 2.6 Later optimizations

- **DE-9 cable tie-down:** a lug below the DE-9 that sticks out past the mated plug, so the cable can be cable-tied to it. The cable then cannot lever the connector out of the housing.
- **Status LED:** a dedicated LED in a hole drilled into the finished hood, if one is ever wanted.

---

<a id="contents"></a>

## 3. 📏 Contents and sizes

Sizes from owner measurements, seller listings or datasheets; see the source column. Remaining measurements: [open items](../project/open-items.md#housing).

| Part | Qty | Size (mm) | Source | Notes |
| --- | :-: | --- | --- | --- |
| ESP32 board (AZ-Delivery, DevKitC V4 layout) | 1 | 48.5 × 28.5 base PCB, excluding antenna | S40 | Antenna end free; Micro-USB at the other end |
| ESP32-C6 board (Waveshare ESP32-C6-DEV-KIT-N8), version 2 | 1 | 55 × 25.4 × 1.6 PCB; 4 holes Ø2.0, centres 1.77 from each edge (51.46 × 21.81 apart) | S264 | Waveshare [drawing](../../cad/reference/waveshare-esp32-c6-dev-kit-n8/README.md) and STEP; check on the delivered board. PCB antenna at one end |
| RS-232 module (Hailege H-1-0290) | 2 | 9.2 × 15.6 | S38 | Edge pads, soldered wires |
| RS-422 board (MAX490) | 1 | 50 × 27 | S34 | Screw terminals A/B/Y/Z on one edge, header on the other |
| UBEC (Hobbywing 3A) | 1 | PCB and cover dimensions in the [measured model notes](../../cad/reference/ubec-hobbywing-3a/README.md) | Owner measurements | Allow extra space for the jumper and leads. |
| UBEC ferrite ring | 1 | Bare core: Ø14.2 outside × 5.4 axial, 2.9 radial wall (Ø8.4 bore calculated). Including wire turns: Ø17.5 outside × 9.5 axial | Owner measurements; S54 | Around both UBEC output leads; upright in the [integral cradle](#ferrite-cradle). Allow separately for the entering and leaving leads. |
| XT30 male, panel | 1 | 10.55 × 5.25 body; 10.8 × 5.66 over the raised markings at the solder-cup end (owner measurement) | S51 | Press-fit pocket ([section 4](#connectors)) |
| DE-9 male, panel | 1 | Flange 31 × 12.6 × 1.0, holes Ø3.1 at 25.0 spacing; D shell 17.85 × 9.2 outer; rear body behind the flange 19.3 × 10.9 × 5.0 deep, 8.0 including the solder cups (owner measurement) | S43 | Flange and rear side as the female plug model |
| Resistors (dividers) | 4 | DIN0204 axial, body about Ø1.6 × 3.6 | S45 | R-B1, R-B2; R-V1, R-V2 for the [supply voltage sense](power.md#voltage-sense) (S128) |
| Capacitor C-V | 1 | Ceramic disc, envelope Ø5 × 3 (estimate from a photo) | S130 | Supply voltage sense; owner's part marked 104 |

### 3.1 ESP32 CAD reference

Use the [STEP assembly](../../cad/reference/esp32-devkitc-v4/ESP-WROOM-32D-Export/ESP32-WROOM-32D-Assembly.STEP) for preliminary layout. The [original download files and attribution](../../cad/reference/esp32-devkitc-v4/README.md) include SolidWorks files, 3MF and a preview (S42).

| Dimension | CAD model (mm) | Delivered board (mm, S40) | Model minus measured (mm) |
| --- | ---: | ---: | ---: |
| Base PCB length | 48.26 | 48.5 | −0.24 |
| Base PCB width | 28.10 | 28.5 | −0.40 |
| PCB thickness | 1.60 | 1.50 (owner measurement) | +0.10 |
| Overall length, antenna and USB included | 54.86 | — | — |
| Overall height, headers included | 14.23 | — | — |
| A, B: bare edge at the antenna end, header strip to module | 2.50 each | A 2.4, B 2.0 (owner measurement) | +0.10, +0.50 |
| C, D: bare edge at the USB end, header strip to USB socket | 7.50 each, with the EN or BOOT button in it | 7.5 each | 0 |
| Bare strip between USB socket and button, each side | 2.95 wide | — | — |
| E: EN and BOOT button, near side from the USB-end edge | 0.77 | 1.5 both | −0.73 |
| F: USB socket beyond the PCB edge | 0.61 | 0.5 | +0.11 |
| Module (antenna) beyond the PCB edge | 6.01 | — | — |

- Keep the delivered-board measurements for mounting design; this simplified DevKitC V4/WROOM-32D model is not an exact AZ-Delivery mechanical drawing.
- Measurement letters A–F: top view, USB end on the left, antenna end on the right; header strips 2.54 mm wide along both long edges, full length.
- Model axes: X = width, Y = height, Z = length. The PCB underside is Y = 0; pins extend to Y = −8.89 mm and the top reaches Y = 5.34 mm.
- Do not uniformly scale the assembly to match the PCB: that changes the header pitch and component sizes too. Allow separately for the USB plug and wiring; physical fit checks belong to the [housing measurements](../project/open-items.md#housing).

### 3.2 RS-232 CAD reference

Use the [STEP model](../../cad/reference/rs232-uart-ttl-mini-max3232/RS232_TTL/RS232_TTL.STEP) for preliminary layout. The [original download files and attribution](../../cad/reference/rs232-uart-ttl-mini-max3232/README.md) include a Parasolid alternative (S41).

| Dimension | CAD model (mm) | Delivered board (mm, S38) | Model minus measured (mm) |
| --- | ---: | ---: | ---: |
| PCB width | 9.6 | 9.2 | +0.4 |
| PCB length | 15.8 | 15.6 | +0.2 |
| PCB thickness | 1.2 | 1.15 (owner measurement) | +0.05 |
| Overall component height, both sides | 2.752 | — | — |

Keep the delivered-board measurements for mounting design. The model represents a similar module, not an exact Hailege mechanical drawing; its height excludes soldered wires. Do not uniformly scale it to match the PCB, since that also changes component sizes. Physical fit checks belong to the [housing measurements](../project/open-items.md#housing).

### 3.3 UBEC and resistor CAD references

- [Hobbywing UBEC 3A MAX 5A CAD reference](../../cad/reference/ubec-hobbywing-3a/README.md) (S44). The full model envelope is 54.40 × 24.00 × 9.50 mm, including the modeled jumper and wire ends. Use it for preliminary layout and measure the actual unit before sizing its mount.
- [KiCad DIN0204 axial STEP models](../../cad/reference/kicad-din0204/README.md) (S45) give a 3.6 × Ø1.6 mm body with two options for horizontal leads. Selected resistor body size.
- The revised routing study still uses the larger Yageo CFR-25 axial resistor as its size reference (S72): nominal body Ø2.4 × 6.3 mm, leads Ø0.55 mm.

### 3.4 RS-422 board CAD reference

Use the [STEP model](../../cad/reference/rs422-to-ttl-max490/rs422-to-ttl-max490.step) for preliminary layout. It is a simplified project model based on reference photos ([details](../../cad/reference/rs422-to-ttl-max490/README.md), S46).

| Dimension | CAD model (mm) | Basis |
| --- | ---: | --- |
| PCB | 50.0 × 27.0 | Seller size (S34) |
| PCB thickness | 1.6 | Assumed standard thickness |
| Mounting holes | 4 × Ø3.2, spacing 21.6 × 34.8 | Diameter confirmed by owner (S53); spacing from photo scale |
| Hole centres from edges | 2.8 and 2.6 from the long sides, 2.5 from the header edge, 12.7 from the terminal edge | Photo scale |
| Screw terminal | 20.8 × 8.3, housing top 10.0 above the PCB | Photo scale, 5.08 mm pitch |
| Header pins past the PCB edge | 6.9 | Photo scale, right-angle header |
| Overall envelope, pins included | 27.0 × 56.9 × 14.1 | — |

- Model axes: X = width, Y = length (terminal edge Y = 0, header edge Y = 50), Z = up; PCB underside Z = 0, pins below reach Z = −2.5.
- Measure the mounting holes, PCB thickness and terminal height before sizing the mount ([open items](../project/open-items.md#housing)).

### 3.5 XT30 CAD reference

Use the [STEP model](../../cad/reference/xt30u-m/xt30u-m.step) of the AMASS XT30U-M (male, solder cups) for the pocket design; [attribution and license](../../cad/reference/xt30u-m/README.md) (S51).

| Dimension | CAD model (mm) | Delivered connector (mm, owner measurement) |
| --- | ---: | ---: |
| Body cross-section | 10.25 × 5.25 | 10.55 × 5.25 |
| Rib around the body (9.0–11.0 from the front) | 10.45 wide | No rib; raised "XT30" markings from 8.5 mm behind the front face to the solder-cup end, 10.8 × 5.66 over them |
| Shaped end | 0.5 mm radii at one end, chamfered corners at the other | Two chamfers, about 1.3 × 1.6 (along the short × long side) |
| Body length | 12.5 | — |
| Solder cups beyond the body | 3.0 | — |
| Overall length with cups | 15.5 | — |
| Solder cup diameter / centre spacing | 2.0 / 5.0 | — |

- **The delivered connector differs from the model:** design the pocket on the measured values.
- Model axes: Z = length, solder cups at +Z; the two corners at the Y = 0 end have 0.5 mm radii, the other end is chamfered.
- Measure the real connector against this table before the final pocket; allow separately for wires and heat-shrink on the cups.

---

<a id="connectors"></a>

## 4. 🔌 Connectors on the housing

**XT30 (power)** — electrical side: [power](power.md#supply)

- Male on the housing, female on the powered harness.
- Press-fit pocket, markings stop it against the inner wall face, glued in ([design rules](#rules)); pocket size: [print values](#print-values).
- Support the wires inside so mating forces don't load the solder joints.

**DE-9 (instruments)** — pin use: [signal wiring](wiring.md#overview)

- Reference for the flange and rear side: [female plug STEP](../../cad/reference/dsub-9pin/DSUB_9pin_female_plug.STEP) (S43), the female variant; the delivered male has the same flange (31 × 12.6 mm) and rear side, its D shell measures 17.85 × 9.2 mm.
- Male connector (pins) on the housing, female cable connector with solder cups and screw locking.
- Front mount: flange in a flush recess on the outer face, rear body (19.3 × 10.9 mm) through a D-shaped cutout that follows its tapered sides; the cable connector seats fully because no wall is in front of the flange.
- Backshell and strain relief on the cable side.
- Cable-side clearance references: the same [female plug STEP](../../cad/reference/dsub-9pin/DSUB_9pin_female_plug.STEP) for the female cable connector (S43), and the [backshell STEP](../../cad/reference/dsub-9pin/DSUB_9pin_backshell.STEP), a straight plastic backshell with 4-40 thumbscrews, about 31.5 × 38.1 × 15.2 mm (S52).
- The jackpost passes through the 1.0 mm flange and 2.0 mm of wall behind the flange recess. Each provisional stop has a 4.2 mm-wide shelf 0.15 mm below the flat of the measured 5.45 mm nut. See the [jackpost measurement](../project/open-items.md#housing).

---

<a id="layout"></a>

## 5. 🧩 Internal layout

> [!TIP]
> **Selected layout:** Fusion document `Housing layout - compact v4` in the Segelflug-WifiBridge folder, with the holder `esp32 holder v3 (RS-232 clamp)`; repository copies in [cad/housing/layout-v4](../../cad/housing/layout-v4/README.md). Inside about 87 × 60 × 20 mm (L × W × H, from the walls' inner faces, with 2.0 mm side walls inside the 64 mm plate width; the 20 mm height is an estimate for the ESP32 header wires). The document `Housing layout` keeps the parts in their first arrangement as the untouched master.

| Column | Parts, from the connector wall |
| --- | --- |
| ESP32 side (−Z) | XT30 low in the wall, with its collar rising from the floor · ESP32 (USB edge X = 27, centre Z = −10.5, antenna end X = 81) with both RS-232 boards on its USB clamp; the clamp starts 3.8 mm behind the XT30 body |
| MAX490 side (+Z) | DE-9 on the MAX490 side of the connector wall · in the housing body this side is 6 mm wider than in layout v4, and the MAX490 and UBEC sit 6 mm further out (MAX490 board Z 11–38) · MAX490 on floor posts (terminal edge X = 17, PCB underside 4.5 mm above the floor) with the UBEC on the [four-screw carrier](#ubec-carrier), jumper toward the wall · ferrite ring on edge behind the UBEC output end |

- **ESP32 holder:** layout v4 uses the tested USB block B. In the housing prototype the USB boss, PCB ledge and end stops are part of the base tray, with the broad glue foot removed. The antenna-end holder uses the 31.9 mm-wide installed shape of cap A and is part of the base tray (S83). The separate USB clamp UR carries both RS-232 boards. The boards sit turned 90°, one behind the other across the ESP32 between its header rows, at Y 13.8 (rails to Y 16.1). One M2.5 screw removes the clamp with both boards.
- **USB seating ledge:** the continuous seating face is 12 mm wide at 4.5 mm above the floor. Two floor-supported webs connect it to the end-stop feet up to 2.6 mm above the floor. The antenna holder joins the floor at Y 0 (S83).
- **ESP32-C6 adapter (version 2, S265):** the [glued sled](../../cad/housing/c6-adapter/README.md) holds the C6 board on three M2 screws at the old PCB height (underside Y 4.5). The old antenna-end frame is cut down to its 2.6 mm pad; the sled's rear bar and bridge deck sit on the floor and pad, its arm and prongs locate it on the USB ledge against the end stops. The RS-232 clamp keeps its position and screw; a pocket in its USB end clears the USB-C socket, which is not used with the clamp fitted. The clamp foot sits 0.1 mm above the C6 module shield in CAD. Header rows and pins sit where the old ESP32's were, under the same hood clearance.
- **ESP32/RS-232 placement in Fusion:** a rigid as-built joint mounts the stack to the pinned base tray. A rigid group preserves the installed positions of the removable clamp and the embedded ESP32 and RS-232 references. See the [assembly archive](../../cad/housing/housing-body-v1/README.md) for the local holder features (S65).
- **Clamp support (S102):** the shortened 6 × 2 mm arm ends over the ESP32 shield. Its flat 4 × 6 mm foot sits 2.6 mm below the arm, level with the shield in CAD. The integral ESP32 spring bridge retains the ESP32 at the antenna end.
- **Fitting the clamp:** solder the RS-232 wires on the bench, slide the boards into the clamp and fit the ESP32. Lower the clamp onto the USB socket and shield, then fit the existing front M2.5 screw. Check that the foot rests on the shield without preload.
- **UBEC carrier:** lift it off for access to the MAX490 header joints. Mounting and tie routing: [section 2.4](#ubec-carrier).
- **Wiring:** the modelled XT30 pair drops to the floor at the connector side and runs in the floor bus to the UBEC ([power routes](#power-on-lanes)). Keep the DE-9 on the MAX490 side for the two Becker differential pairs. A direct exchange puts one DE-9 jackpost into the base corner post and the straight XT30 leads through the terminal block (S63). See the [routing study](#internal-routing) for the harness and space allowances.
- **Ferrite ring placement:** in the housing prototype the measured ring sits in the cradle at X 80.8–86.2. The wire turns still need clearance.
- **Behind the connector wall:** 12–16 mm free depth before the ESP32 USB block, the USB clamp and the MAX490 (Fusion check), too short for a panel fuse holder; F1 sits in the harness ([protection](power.md#protection)).
- **Corner posts:** the measured ferrite ring clears the far post on the MAX490 side in Fusion.
- **Routing space:** the housing body is 70 mm wide, 6 mm wider than layout v4 on the MAX490 side. The facing ESP32 and MAX490 PCB edges are 7.45 mm apart. The 2.5 mm floor sits 3 mm below the layout datum, giving 23 mm to the hood underside (S64).
- **Hood shape:** rounded top edges, a cut-off rear corner on the MAX490 side and a lower hood over the ring area. A curved hood saves little: the tallest items (ESP32 header wire rows, UBEC) sit close to both side walls.
- **Ferrite representation:** bare core and tie envelopes; the harness shows the output leads making two schematic passes through the bore, not the actual turns (S87).

Components in the Fusion layout v4. The [housing prototype archive](../../cad/housing/housing-body-v1/README.md) uses the measured UBEC and ferrite ring and embeds the MAX490 board.

| Component | Source |
| --- | --- |
| Connector side | Plate (`plate_w` 64, `plate_h` 25, `wall_t` 3 mm) with the tested DE-9 and XT30 features (XT30 raised); XT30 and DE-9 reference models |
| ESP32 and RS-232 holder | Antenna cap, USB block and USB clamp with RS-232 slots derived (linked) from the Fusion `esp32 holder v3 (RS-232 clamp)` document, with the ESP32 and RS-232 reference boards. ESP32 header strips turned so the pins point up as on the real board |
| MAX490 board | Linked Fusion document `MAX490 board - CHATGPT` |
| UBEC (reference) | Repository STEP, body raised 1.5 mm for the jumper pins |
| Ferrite ring (estimate) | Ø15 / Ø8 × 6 from the product photo (parameters `ferrite_od`, `ferrite_id`, `ferrite_h`) |

- **Layout frame:** X along the housing length from the outside face of the connector wall; Y up from the floor top (Y 0); Z across.
- **Holder pieces:** each derived body is moved from its print position into its installed position by a *Place installed* move; a change in the holder document updates the layout.
- **Interference check:** no collisions between components; only intended holder contacts and the UBEC output lead entering the ring.

Constraints from the wiring:

- **Short wires:** keep the MAX490 board close to the ESP32's J3 header (RO and DI wires); leave a tie-down point next to the ESP32 for the heat-shrunk R-B1.
- **Grounds:** one bridge ground; route the device signal grounds from the DE-9 to GND-J ([grounding and loops](power.md#ground)).
- **Power path:** F1 (harness) → XT30 → UBEC → ESP32 and MAX490 ([supply path](power.md#supply)).
- **Ferrite ring:** keep its placeholder volume ([section 3](#contents)) at the UBEC's output end (opposite the jumper), on the 5 V lead towards the ESP32; the ring is not modelled in the UBEC CAD reference.
- **ESP32:** lengthwise, antenna at the far short end; Micro-USB faces the connector end.

<a id="internal-routing"></a>

### 5.1 Internal routing

Use **Cable harness - Wire Generator** in the [v16 enclosure assembly](../../cad/housing/housing-body-v1/README.md). The [route data](../../cad/housing/housing-body-v1/routing-study.json) gives the v16 CAD lengths and reference waypoints for the routing corridors. See [power and grounding](power.md#supply) for the electrical connections.

| Level or lane | Where (layout frame) | Carries | Rule |
| --- | --- | --- | --- |
| Floor bus | Centre channel between the ESP32 and MAX490 PCB edges, on the raised floor and at raised crossings | XT30 pair, instrument ground, ESP32 5V/GND pair, 5V-J and GND-J | On the floor in a channel or under retention; power on the MAX490 half, the ESP32 pair on the ESP32 half |
| Centre-axis signal bus | Same channel, mid height (Y about 9–12) | DE-9 pins 1/2 to the module L3 pads; MAX490 RO/DI to J3-12/J3-11 | ESP32 half (Z 4.5–6.5, clear of the J3 pins); rise only at the station |
| Pin-top level | Y 15–18 | Terminations, resistors, hops up to about 15 mm | Nothing above Y 18, at least 2 mm under the hood |
| Connector-wall lane | X 11–17 | XT30 pair down to the floor; Becker pairs 4/5 and 8/9 to the terminal entries | Pairs stay twisted to the terminals |
| J2-side lane | Between the module R pads (Z −17.3) and the J2 header (Z −23.3) | Module receive outputs to GPIO32/GPIO26, 3.3 V feed from J2-1 | Pin-top level |

- **Guide entry:** feed loose wires individually through the staggered openings before terminating them. Both ferrite departures pass through the transverse guide. See the [fit checks](../project/open-items.md#housing).
- **No floor joints between boards:** junctions and splices are made on the bench and laid in.
- **Ferrite (selected):** the ring is moved along the UBEC output lead so the approach leads stay short and above the floor ([ferrite cradle](#ferrite-cradle)); the modelled floor loop between UBEC and ring is superseded.
- **Local taps (selected):** RS-232 module ground from J3-1, across the ESP32 at pin-top level ([supply path](power.md#supply)).
- **Wire (selected):** 26 AWG stranded PTFE for signals and the local 3.3 V/ground chain, inside the Ø1.0 mm envelope; 22 AWG stranded PTFE for the power branches and the instrument-ground wire, inside the Ø1.5 mm envelope; the UBEC's factory input and output leads where they reach ([parts](modules.md#parts-list)).
- **5V-J and GND-J (selected):** inline solder splices with heat-shrink, made on the bench as part of the power harness and laid into the floor bus at the far end of the channel, near the ferrite.

<a id="power-on-lanes"></a>

**Power routes on the lanes (S92).** Power conductors use Ø1.5 mm envelopes. Refer to the Fusion assembly for branch and crossing geometry.

| Item | Route |
| --- | --- |
| XT30 pair | Drop from the shifted cups at X 16.4 (+) and 18.0 (−). Follow the floor bus before rising to the UBEC input pads |
| UBEC output and ferrite | Both leads run continuously from the UBEC pads, make two schematic passes through the bore and around the core, then pass under the transverse guide to 5V-J and GND-J |
| 5V-J / GND-J | Splice envelopes at Y 0.05–2.65, with 5V-J at X 55.5–59.5 and GND-J at X 61.5–66.5 |
| ESP32 branches | Separate floor crossings and wall routes to J2-19 (5V) and J2-14 (GND) |
| MAX490 branches | Approach header VCC and GND from the end of the board |
| Instrument ground | From the shifted ground jumper location through the centre guide and raised crossing to GND-J |

**Wire colours (S81, S88)** — red for 12 V, orange for 5 V, pink for 3.3 V, black for ground and grey for the supply voltage sense. Use the individual signal colours in the [cutting table](#harness-cutting). Keep the RO insulation blue on both sides of R-B1 and the exposed leads and solder joints metallic.

- **RS-422 pair markings (S88):** keep each wire’s base colour. Mark each A/B wire (DE-9 4/5) with one charcoal band near each end. Mark each Y/Z wire (DE-9 8/9) with two bands near each end.

<a id="signals-on-lanes"></a>

**Signal routes on the lanes (S92).** See the Fusion assembly for the exact routes and [signal wiring](wiring.md) for pin assignments.

| Lane or joint | Route |
| --- | --- |
| Centre-axis signal bus | DE-9 pins 1 and 2 to the RS-232 L3 pads. RO and DI cross at the MAX490 header station. Check the MAX490 label orientation at the [bench](wiring.md#becker) |
| Connector-wall lane | DE-9 4/5 to MAX490 A/B and 8/9 to Y/Z. The CAD shows each conductor envelope. Keep the pairs twisted up to the terminations |
| J2-side lane | Module R1 outputs to J2-7 (GPIO32) and J2-10 (GPIO26). Route the GPIO32 wire around the J2-14 ground joint |
| Local RS-232 supply and ground | 3.3 V from J2-1 to mod2 R3 then mod1 R3. Ground from J3-1, across the ESP32, to mod2 R4 then mod1 R4. Assemble the mod2 R3 feed and link on the bench |
| Pin-top resistor connections | R-B1 at the RO splice, and R-B2 across J3-12 and J3-7. R-V2 and C-V from J2-5 to J2-14 beside the header, side-wall side (S128) |
| Supply voltage sense | Grey wire from R-V1 at the XT30 + cup along the side wall at pin-top height (Y 16.8, Z −26.5), above the J2-19 and J2-14 wires, down to the J2-5 pin top (S128) |

Junction hardware and attachment are tracked in the [housing open items](../project/open-items.md#housing).

<a id="floor-guide"></a>

### 5.2 Floor guide and cable-tie eyes

The centre-floor guide has three rib pairs. Two pairs have staggered fingers for side entry. A narrower staggered guide routes the leads across the tray beside the ferrite (S85).

| Feature | Layout-frame dimensions (mm) |
| --- | --- |
| Rib pairs | X 22–25, 44–47 and 51–54. Ribs 1.8 thick, 8.4 clear between them, top 2.5 above the floor. At X 22–25 and 51–54 the channel spans Z 2.9–11.3. At X 44–47 it spans Z 0.9–9.3 |
| Staggered fingers | Station centres X 23.5 and 52.5. One 3.6-wide finger on each side, with a 2.0 gap along X. Tips reach 4.6 into the channel and overlap by 0.8 in plan. The rear ESP32-side finger retains its lowered section on the header side |
| Ferrite-end guide | Staggered fingers at Z 8.1–11.7 and 13.7–17.3. Ribs 1.8 thick, with a 3.6 clear channel at X 70.8–74.4 |
| Cable-tie eyes | X 29.5 on the ESP32 side and X 39.5 on the MAX490 side. Each eye is 7.8 wide with a 3.2 × 2.08 through-passage for a 2.5-wide tie. The base floor is closed |

- Pass each wire under one finger at a time, then straighten it along the channel. Remove it by reversing the sequence. Leave the splice and branch exits accessible.
- Thread the ties before laying the bundle. Support the wires without pinching the insulation and leave service slack at the terminals.
- Print the base floor down in PETG on the P1S with a 0.4 mm nozzle and 0.20 mm layers. The eye roofs bridge 3.2 mm. Fit-print the fingers and eyes with the actual wire and ties, including the flat underside of the rear ESP32-side finger. See the [housing checks](../project/open-items.md#housing).

<a id="harness-cutting"></a>

### 5.3 Harness cutting table

Follow the [illustrated installation sequence](wire-installation.md) when fitting the harness. Use the [v16 route data](../../cad/housing/housing-body-v1/routing-study.json). Lengths are in millimetres. A plus sign separates routed segments or resistor leads. The UBEC output estimates include the two schematic ferrite passes. Measure the factory leads with their actual turns in place.

- **Cut length = fitted route length + both end allowances + service slack.** Measure the end allowance against each cup, pad or terminal. Count the stripped portion once. Fit enough slack to lift the carrier or the RS-232 modules where needed.
- Twist and dress the Becker pairs before measuring each conductor. Count the ferrite turns before rewinding the factory output leads. Form the DE-9 tinned bridge against the real contacts.
- Measure the actual wire and leads before cutting. For R-B1 and R-B2, fit the insulated leads and axial overlaps individually.

| Build step | From → to | Colour | Wire | Lane | CAD length | Strip / end allowance | Service slack | Cut |
| --- | --- | --- | --- | --- | ---: | --- | --- | --- |
| Bench | XT30 + → UBEC input + | Red | UBEC factory | Wall / floor | 83.9 | Measure at ends | Fit | Retain factory lead |
| Bench | XT30 − → UBEC input GND | Black | UBEC factory | Wall / floor | 73.7 | Measure at ends | Fit | Retain factory lead |
| Bench | UBEC output + → ferrite → 5V-J | Orange in CAD | UBEC factory | Ferrite / floor | ≈113.7 | Measure at ends | Fit | Retain factory lead |
| Bench | UBEC output GND → ferrite → GND-J | Black | UBEC factory | Ferrite / floor | ≈107.6 | Measure at ends | Fit | Retain factory lead |
| Bench | DE-9 cups 3–6–7 bridge | Tinned | Tinned jumper | Connector cups | — | — | — | Form at cups |
| Bench | DE-9 ground bridge → GND-J | Black | 22 AWG PTFE | Wall / floor | 62.0 | Measure | Fit | Calculate |
| Bench | J2-1 → mod2 R3 | Pink | 26 AWG PTFE | J2 | 34.9 | Measure | Fit | Calculate |
| Bench | J3-1 → mod2 R4 | Black | 26 AWG PTFE | Pin top, across ESP32 | 47.4 | Measure | Fit | Calculate |
| Bench | mod2 R3 → mod1 R3 | Pink | 26 AWG PTFE | Pin top | 16.2 | Measure | Fit | Calculate |
| Bench | mod2 R4 → mod1 R4 | Black | 26 AWG PTFE | Pin top | 16.1 | Measure | Fit | Calculate |
| Floor | 5V-J → ESP32 J2-19 | Orange | 22 AWG PTFE | Floor / J2 | 70.4 | Measure | Fit | Calculate |
| Floor | GND-J → ESP32 J2-14 | Black | 22 AWG PTFE | Floor / J2 | 81.2 | Measure | Fit | Calculate |
| Boards | 5V-J → MAX490 VCC | Orange | 22 AWG PTFE | Floor / MAX490 header | 45.8 | Measure | Fit | Calculate |
| Boards | GND-J → MAX490 GND | Black | 22 AWG PTFE | Floor / MAX490 header | 30.1 | Measure | Fit | Calculate |
| Signals | DE-9 1 → mod1 L3 | Brown | 26 AWG PTFE | Centre bus | 37.8 | Measure | Fit | Calculate |
| Signals | DE-9 2 → mod2 L3 | Beige | 26 AWG PTFE | Centre bus | 51.9 | Measure | Fit | Calculate |
| Signals | mod1 R1 → ESP32 J2-7 | Light blue | 26 AWG PTFE | J2 | 36.0 | Measure | Fit | Calculate |
| Signals | mod2 R1 → ESP32 J2-10 | Mint green | 26 AWG PTFE | J2 | 18.3 | Measure | Fit | Calculate |
| Signals | ESP32 J3-11 → MAX490 DI | Turquoise | 26 AWG PTFE | Centre bus / header | 51.4 | Measure | Fit | Calculate |
| Signals | MAX490 RO → R-B1 splice | Blue | 26 AWG PTFE | Centre bus / header | 40.5 | Measure | Fit | Calculate |
| Signals | DE-9 8 → MAX490 Y | White | 26 AWG PTFE | Wall, pair 8/9 | 15.4 | Measure | Fit | Measure after twisting |
| Signals | DE-9 9 → MAX490 Z | Green | 26 AWG PTFE | Wall, pair 8/9 | 17.2 | Measure | Fit | Measure after twisting |
| Signals | DE-9 4 → MAX490 A | Yellow | 26 AWG PTFE | Wall, pair 4/5 | 28.6 | Measure | Fit | Measure after twisting |
| Signals | DE-9 5 → MAX490 B | Violet | 26 AWG PTFE | Wall, pair 4/5 | 18.9 | Measure | Fit | Measure after twisting |
| Signals | R-B1 between J3-12 and RO splice | Blue | 26 AWG PTFE / axial | Pin top / centre bus | 11.1 + 2.6 | Measure | Fit | Calculate |
| Signals | R-B2 between J3-12 and J3-7 | Black | 26 AWG PTFE / axial | Pin top | 7.2 + 7.2 | Measure | Fit | Calculate |
| Bench | R-V1 leads at XT30 + cup | — | Axial | Wall | 7.2 | Measure | Fit | Fit the leads individually |
| Signals | R-V1 → ESP32 J2-5 | Grey | 26 AWG PTFE | Side wall, pin top | 66.0 | Measure | Fit | Calculate |
| Signals | R-V2 between J2-5 and J2-14 | — | Axial | Beside J2, pin top | 25.4 | Measure | Fit | Fit the leads individually |
| Signals | C-V between J2-5 and J2-14 | — | Leaded disc | Beside J2, flat against the side wall | 15.9 + 11.4 | Measure | Fit | Fit the leads individually |

---

<a href="modules.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/foot-prev-docs-hardware-modules-dark.svg"><img src="../images/nav/foot-prev-docs-hardware-modules.svg" alt="Previous: Modules and parts" width="49%"></picture></a> <a href="wiring.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/foot-next-docs-hardware-wiring-dark.svg"><img src="../images/nav/foot-next-docs-hardware-wiring.svg" alt="Next: Signal wiring" width="49%"></picture></a> <!-- page-footer -->

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
