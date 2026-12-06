<a id="top"></a>

<a href="../../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-home-dark.svg"><img src="../../../docs/images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-use-dark.svg"><img src="../../../docs/images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-build-on-dark.svg"><img src="../../../docs/images/nav/top-build-on.svg" alt="Build" height="34"></picture></a> <a href="../../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-fw-dark.svg"><img src="../../../docs/images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-project-dark.svg"><img src="../../../docs/images/nav/top-project.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🧩 ESP32-C6 adapter (glued sled)

Glued-in sled that holds the Waveshare ESP32-C6-DEV-KIT-N8 by its mounting holes in the printed housing (roadmap [V7](../../../docs/project/roadmap.md#v2-migration)). It replaces the old antenna-end frame and keeps the removable USB clamp with both RS-232 boards. Built in the Fusion master `Housing body - prototype v2`, version 2 (S265, S266) from the Waveshare board model (S264). Rules: [housing § 5](../../../docs/hardware/housing.md#layout).

> [!NOTE]
> **Status:** CAD done; the fit print waits for the board (roadmap [V7](../../../docs/project/roadmap.md#v2-migration), S265).

<a href="#files"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/menu-cad-housing-c6-adapter-README-1-dark.svg"><img src="../../../docs/images/nav/menu-cad-housing-c6-adapter-README-1.svg" alt="1 · Files" height="30"></picture></a> <a href="#dimensions"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/menu-cad-housing-c6-adapter-README-2-dark.svg"><img src="../../../docs/images/nav/menu-cad-housing-c6-adapter-README-2.svg" alt="2 · Dimensions" height="30"></picture></a> <a href="#print-and-install"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/menu-cad-housing-c6-adapter-README-3-dark.svg"><img src="../../../docs/images/nav/menu-cad-housing-c6-adapter-README-3.svg" alt="3 · Print and install" height="30"></picture></a> <!-- page-menu -->

<a id="files"></a>

## 1. 📁 Files

| File | Use |
| --- | --- |
| `c6-adapter.f3d` | Fusion archive of the component `C6 adapter (glued sled)`; open with *File › Open › Open from my computer*. The live master is the full assembly |
| `c6-adapter.3mf` | Print mesh, floor face on the bed |
| `c6-adapter.step` | Solid model in the housing layout frame |

---

<a id="dimensions"></a>

## 2. 📏 Dimensions

| Feature | Size (mm), layout frame |
| --- | --- |
| Board seat | PCB underside at Y 4.5, same height as the old ESP32; PCB X 27.35–82.35, Z −23.2..2.2 |
| Standoffs | Three: Ø3.6 at the USB end (29.12, −21.43), Ø4.0 at the antenna end (80.58, −21.43) and (80.58, 0.38); M2 pilot holes Ø1.6 × 4.0 deep |
| Fourth hole | Unused: the cable-tie eye of the USB block sits below it; the PCB rests on the old USB ledge there |
| Plate | 1.6 thick on the floor; a spine at Z −16.5..−4.5 between X 35 and 69 leaves the floor free for the wires crossing under the board |
| USB end | Arm and two prongs around the USB ledge (0.2 clearance) locate the sled against the old end stops |
| Antenna end | Rear bar on the floor at X 78.6–82.5; a bridge deck over the cut-down frame pad with 0.2 glue gap |
| Volume | 1112 mm³ |

---

<a id="print-and-install"></a>

## 3. 🖨️ Print and install

### 3.1 Print

- Bambu P1S, 0.4 nozzle, Generic PETG, 0.20 mm layers, no supports. Slicer: 22 layers, 1.32 g, about 5 min.
- The only bridge is the deck underside at 3.0 mm above the bed, about 9 mm across the leg gap. Check it on the fit print.

### 3.2 Install

1. Cut the old antenna-end frame of the base flush with its 2.6 mm pad. New base prints from [housing body v2](../housing-body-v2/README.md) already have it cut.
2. Screw the C6 board onto the sled with three M2 × 6 screws (button head Ø3.5 preferred) into the pilot holes.
3. Seat the sled: prongs around the USB ledge, PCB end against the end stops, deck on the pad. Check the fit dry.
4. Glue the sled to the floor and the pad.
5. Fit the reprinted [RS-232 clamp](../housing-body-v2/rs232-clamp.3mf) with its USB-C pocket, using the existing M2.5 screw. The USB-C socket is not reachable with the clamp fitted.

Check before gluing: hole positions and the J1 side on the delivered board, header tail length, and hood clearance ([open items](../../../docs/project/open-items.md#housing)).

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../../README.md)</kbd>
